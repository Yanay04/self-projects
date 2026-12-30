/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE (200809L) /* Enable Posix Functions */

#include <stdlib.h> /* exit, atoi */
#include <stdio.h> /* perror, puts, snprintf */
#include <string.h> /* strcmp */
#include <unistd.h> /* fork, execlp, sleep */
#include <sys/types.h> /* pid_t */
#include <sys/wait.h> /* waitpid */
#include <signal.h> /* sig_atomic_t , struct sigaction */
#include <pthread.h> /* pthread_create */

#include "watch_dog.h" /* watch dog API */
#include "scheduler.h" /* scheduler API */
#include "logger.h" /* Logger API */

#define SUCCESS (0)
#define FAIL (1) 

#define TRUE (1)
#define FALSE (0)

#define WD_PATH ("./bin/WD")
#define WD_LOG_PATH ("./watchdog.log")
#define TASK_INTERVAL (1)
#define MAX_REVIVE_RETRIES (10)

#define FAILCHECK(call, msg) \
    do { \
        if (-1 == (call)) \
        { \
            perror(msg); \
            return (FAIL); \
        } \
    } while (0)

typedef enum 
{
    INIT_STATE = 0,
    MONITOR_STATE,
    REVIVE_STATE,
    STOP_STATE,
    ERROR_STATE,

    NUM_OF_STATES
}wd_state_t;

typedef enum 
{
    EVENT_INIT_SUCCESS = 0,
    EVENT_INIT_FAILURE,
    EVENT_PEER_DEAD,
    EVENT_REVIVE_SUCCESS,
    EVENT_REVIVE_FAILURE,
    EVENT_STOP,

    NUM_OF_EVENTS
}wd_event_t;

typedef struct wd_context
{
    wd_state_t current_state;
    wd_event_t current_event;

    pid_t partner_pid;

    scheduler_t *scheduler;

    size_t heartbeat_timeout;
    size_t handshake_timeout;
    size_t missed_heartbeats;
    size_t revive_retries;
    size_t revive_timeout;
    size_t task_interval;

    int argc;
    char** argv;
    char* log_file_path;

    int is_init_done;
    int is_first_handshake;
    int am_i_parent;

} wd_context_t;

/* =========== Globals ================ */ 

static wd_context_t g_wd_context;
static volatile sig_atomic_t g_received_heartbeat = FALSE;
static volatile sig_atomic_t g_stop_requested = FALSE;
static volatile sig_atomic_t g_monitor_thread_created = FALSE;
static pthread_mutex_t g_init_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_init_cond = PTHREAD_COND_INITIALIZER;
static pthread_t g_monitor_tid;
static struct sigaction g_old_sigusr1_action;
static logger_t* g_logger = NULL;

/* =============== Logger =============*/

static void LogEvent(log_level_t level, const char* message);

/* ============= Handlers ================= */

static int StopHandler(void* param);
static int ErrorHandler(void* param);
static void SignalHandler(int signal);

/* =============== General Helpers ================ */

static char** DeepCopyArgv(int argc, char* argv[]);
static void FreeArgv(char** argv, int count);
static int WDIsRunning(int argc,char* argv[]);
static int AddStateTasks(wd_context_t* wd_context);
static int ForkAndExecWD(wd_context_t* wd_context, pid_t* out_pid);
static int CreateMonitorThread(wd_context_t* wd_context);
static void* ThreadFunc(void* param);
static void ThreadWDCleanUp(wd_context_t* wd_context);
static int RestoreSignals(void);
static void SignalInitDone(wd_context_t* wd_context);

/* ========== Init Functions =========== */

static int InitWD(wd_context_t* wd_context);
static int InitWDContext(int argc, char* argv[], size_t timeout, size_t max_missed_heartbeats, size_t task_interval, const char* log_file_path);
static int InitSignals(void);
static int InitScheduler(wd_context_t* wd_context);

/* ========== Transition Functions ========== */

static wd_state_t TransitionInitState(wd_context_t* wd_context);
static wd_state_t TransitionMonitorState(wd_context_t* wd_context);
static wd_state_t TransitionReviveState(wd_context_t* wd_context);
static void Transition(wd_context_t* wd_context);

/* =========== Tasks ===============*/

static int SendHeartBeat(void* param);
static int CheckHeartBeat(void* param);
static int CheckStop(void *param);
static int ReviveWD(void* param);
static int EnsureTerminateTask(void* param);
static int SendHandshakeTask(void* param);
static int ReceiveHandShake(void* param);

/* ========== API Functions ============ */

wd_status_t WDStart(int argc, char* argv[], size_t timeout, size_t max_missed_heartbeats, size_t task_interval, const char* log_file_path)
{   
    if (0 == timeout || 0 == max_missed_heartbeats || 0 == task_interval || NULL == log_file_path)
    {
        return (WD_FAILURE);
    }

    if (SUCCESS != InitSignals()) 
    {
        return (WD_FAILURE);
    }

    if (SUCCESS != InitWDContext(argc, argv, timeout, max_missed_heartbeats, task_interval, log_file_path))
    {
        if (SUCCESS != RestoreSignals())
        {
            return (WD_FAILURE);
        }

        return (WD_FAILURE);
    }

    g_logger = LoggerCreate(g_wd_context.log_file_path);

    if (TRUE == WDIsRunning(argc, argv)) 
    {
        g_wd_context.partner_pid = atoi(argv[2]);
    }
    else 
    {
        if (SUCCESS != InitWD(&g_wd_context)) 
        {
            if (SUCCESS != RestoreSignals()) 
            {
                return (WD_FAILURE);
            }
            ThreadWDCleanUp(&g_wd_context);
            return (WD_FAILURE);
        }
    }

    if (SUCCESS != CreateMonitorThread(&g_wd_context)) 
    {
        if (SUCCESS != RestoreSignals()) 
        {
            return (WD_FAILURE);
        }
        if (FALSE == WDIsRunning(argc, argv))
        {
            EnsureTerminateTask(&g_wd_context);   
        }

        ThreadWDCleanUp(&g_wd_context);

        return (WD_FAILURE);
    }

    if (SUCCESS != pthread_mutex_lock(&g_init_mutex))
    {
        return (WD_FAILURE);
    }

    while (FALSE == g_wd_context.is_init_done && FALSE == g_stop_requested) 
    {
        if (SUCCESS != pthread_cond_wait(&g_init_cond, &g_init_mutex))
        {
            pthread_mutex_unlock(&g_init_mutex);
            return (WD_FAILURE);
        }
    }

    if (SUCCESS != pthread_mutex_unlock(&g_init_mutex))
    {
        return (WD_FAILURE);
    }

   if (TRUE == g_stop_requested)
    {
        return (WD_STOP);
    }

    if (ERROR_STATE == g_wd_context.current_state)
    {
        return (WD_TIMEOUT);
    }

    return (WD_SUCCESS);
}

wd_status_t WDStop()
{
    if (SUCCESS != pthread_mutex_lock(&g_init_mutex))
    {
        return (WD_FAILURE);
    }

    if (FALSE == g_monitor_thread_created)
    {
        pthread_mutex_unlock(&g_init_mutex);

        return (WD_FAILURE);
    }

    if (TRUE == g_stop_requested)
    {
        if (SUCCESS != pthread_mutex_unlock(&g_init_mutex))
        {
            return (WD_FAILURE);
        }

        return (WD_SUCCESS);
    }

    g_stop_requested = TRUE;

    if (SUCCESS != pthread_cond_signal(&g_init_cond))
    {
        pthread_mutex_unlock(&g_init_mutex);
        return (WD_FAILURE);
    }

    if (SUCCESS != pthread_mutex_unlock(&g_init_mutex))
    {
        return (WD_FAILURE);
    }

    if (SUCCESS != pthread_join(g_monitor_tid, NULL))
    {
        return (WD_FAILURE);
    }

    g_monitor_thread_created = FALSE;

    if (SUCCESS != RestoreSignals())
    {
        return (WD_FAILURE);
    }

    if (SUCCESS != pthread_mutex_lock(&g_init_mutex))     
    {
        return (WD_FAILURE);
    }

    g_stop_requested = FALSE;                              

    if (SUCCESS != pthread_mutex_unlock(&g_init_mutex))    
    {
        return (WD_FAILURE);
    }

    return (WD_SUCCESS);
}

static void CleanUp(void* param)
{
    (void)param;
}

static char** DeepCopyArgv(int argc, char* argv[])
{
    char** copy = NULL;
    int i = 0;

    copy = (char**)malloc((argc + 1) * sizeof(char*));   
    if (NULL == copy)
    {
        return (NULL);
    }

    for (i = 0; i < argc; ++i)
    {
        copy[i] = strdup(argv[i]);      

        if (NULL == copy[i])
        {
            FreeArgv(copy, i);           
            return (NULL);
        }
    }

    copy[argc] = NULL;                   

    return (copy);
}

static void FreeArgv(char** argv, int count)
{
    int i = 0;

    if (NULL == argv)
    {
        return;
    }

    for (i = 0; i < count; ++i)
    {
        free(argv[i]);
        argv[i] = NULL;
    }

    free(argv);
    argv = NULL;
}

static void ThreadWDCleanUp(wd_context_t* wd_context)
{
    FreeArgv(wd_context->argv, wd_context->argc);
    wd_context->argv = NULL;

    free(wd_context->log_file_path);
    wd_context->log_file_path = NULL;

    LoggerDestroy(g_logger);
    g_logger = NULL;
}

static int ForkAndExecWD(wd_context_t* wd_context, pid_t* out_pid)
{
    pid_t pid;
    char** wd_argv = NULL;
    char timeout_str[16] = {0};
    char heartbeat_timeout_str[16] = {0};
    char task_interval_str[16] = {0};
    size_t total_argv_count = 0;
    int i = 0;

    total_argv_count = wd_context->argc + 6;

    wd_argv = (char**)malloc(total_argv_count * sizeof(char*));
    if (NULL == wd_argv)
    {
        return (FAIL);
    }

    snprintf(timeout_str, sizeof(timeout_str),"%lu", wd_context->handshake_timeout);
    snprintf(heartbeat_timeout_str, sizeof(heartbeat_timeout_str),"%lu", wd_context->heartbeat_timeout);
    snprintf(task_interval_str, sizeof(task_interval_str),"%lu", wd_context->task_interval);

    wd_argv[0] = WD_PATH;
    wd_argv[1] = timeout_str;
    wd_argv[2] = heartbeat_timeout_str;
    wd_argv[3] = task_interval_str;
    wd_argv[4] = wd_context->log_file_path;

   for (i = 0; i < wd_context->argc; i++)
   {
        wd_argv[5 + i] = wd_context->argv[i];
   }

   wd_argv[5 + wd_context->argc] = NULL;

    pid = fork();

    if (-1 == pid)
    {
        free(wd_argv);
        wd_argv = NULL;

        return (FAIL);
    }

    if (0 == pid)
    {
        execv(WD_PATH, wd_argv);
        _exit(FAIL);
    }

    free(wd_argv);
    wd_argv = NULL;
    
    *out_pid = pid;

    return (SUCCESS);
}

static int InitWDContext(int argc, char* argv[], size_t handshake_timeout, size_t max_missed_heartbeats, size_t task_interval, const char* log_file_path)
{
    char** clean_argv;
    size_t clean_argc = 0;
    size_t i = 0;

    g_wd_context.current_state = INIT_STATE;
    g_wd_context.current_event = EVENT_INIT_SUCCESS;
    g_wd_context.partner_pid = 0;
    g_wd_context.scheduler = NULL;
    g_wd_context.heartbeat_timeout = max_missed_heartbeats;
    g_wd_context.missed_heartbeats = 0;
    g_wd_context.handshake_timeout = handshake_timeout;
    g_wd_context.task_interval = task_interval;
    g_wd_context.revive_retries = 0;
    g_wd_context.is_init_done = FALSE;
    g_wd_context.is_first_handshake = TRUE;
    g_wd_context.am_i_parent = FALSE;

    g_wd_context.log_file_path = strdup(log_file_path);
    if (NULL == g_wd_context.log_file_path)
    {
        return (FAIL);
    }

    if (TRUE == WDIsRunning(argc, argv))
    {
        clean_argc = argc - 2;

        clean_argv = (char**)malloc(clean_argc * sizeof(char*));
        if (NULL == clean_argv) 
        {
            return (FAIL);
        }

        clean_argv[0] = argv[0];
        for (i = 1; i < clean_argc; i++) 
        {
            clean_argv[i] = argv[i + 2];
        }

        g_wd_context.argc = clean_argc;
        g_wd_context.argv = DeepCopyArgv(clean_argc, clean_argv);

        free(clean_argv);
        clean_argv = NULL;
    }
    else 
    {
        g_wd_context.argc = argc;
        g_wd_context.argv = DeepCopyArgv(argc, argv);
    }

    if (NULL == g_wd_context.argv) 
    {
        return (FAIL);
    }

    return (SUCCESS);
}

static int InitWD(wd_context_t* wd_context)
{
    pid_t pid;

    if (SUCCESS != ForkAndExecWD(wd_context, &pid))
    {
        perror("fork");
        return(FAIL);
    }

    wd_context->partner_pid = pid;
    wd_context->am_i_parent = TRUE;

    return (SUCCESS);
}

static int InitSignals(void)
{
    struct sigaction sa;

    FAILCHECK(sigaction(SIGUSR1, NULL, &g_old_sigusr1_action), "sigaction");

    sa.sa_handler = SignalHandler;
    sa.sa_flags = 0;

    FAILCHECK(sigemptyset(&sa.sa_mask), "sigemptyset");
    FAILCHECK(sigaction(SIGUSR1, &sa, NULL), "sigaction");

    return (SUCCESS);
}

static int RestoreSignals(void)
{
    FAILCHECK(sigaction(SIGUSR1, &g_old_sigusr1_action, NULL), "sigaction in restore failed");

    return (SUCCESS);
}

static wd_state_t TransitionInitState(wd_context_t* wd_context)
{
    wd_state_t next_state;

    switch (wd_context->current_event)
    {
        case EVENT_INIT_SUCCESS:
            next_state = MONITOR_STATE; 
            break;

        case EVENT_INIT_FAILURE:
            next_state =  (TRUE == wd_context->is_first_handshake) ? ERROR_STATE : REVIVE_STATE;  
            break;

        case EVENT_STOP:       
            next_state = STOP_STATE;   
            break;

        default:                 
            next_state = wd_context->current_state; 
            break;
    }

    return (next_state);
}

static wd_state_t TransitionMonitorState(wd_context_t* wd_context)
{
    wd_state_t next_state;

    switch (wd_context->current_event)
    {
        case EVENT_PEER_DEAD:
            next_state = REVIVE_STATE; 
            break;

        case EVENT_STOP:      
            next_state = STOP_STATE;  
            break;

        default:               
            next_state = wd_context->current_state;
            break;
    }

    return (next_state);
}

static wd_state_t TransitionReviveState(wd_context_t* wd_context)
{
    wd_state_t next_state;

    switch (wd_context->current_event)
    {
        case EVENT_REVIVE_SUCCESS:
            next_state = INIT_STATE;
            break;

        case EVENT_REVIVE_FAILURE:
            next_state = ERROR_STATE; 
            break;

        case EVENT_STOP:
            next_state = STOP_STATE;  
            break;
        
        default:                    
            next_state = wd_context->current_state; 
            break;
    }

    return (next_state);
}

static void Transition(wd_context_t* wd_context)
{
    wd_state_t next_state;
    wd_state_t prev_state;

    prev_state = wd_context->current_state; 

    switch (wd_context->current_state)
    {
        case INIT_STATE:
            next_state = TransitionInitState(wd_context);
            break;

        case MONITOR_STATE:
            next_state = TransitionMonitorState(wd_context);
            break;

        case REVIVE_STATE:
            next_state = TransitionReviveState(wd_context);
            break;

        default:   
            next_state = wd_context->current_state;
            break;
    }

    wd_context->current_state = next_state;
    SchedulerStop(wd_context->scheduler);

    if (INIT_STATE == prev_state && INIT_STATE != next_state)
    {
        SignalInitDone(wd_context);
    }
}

static int AddTaskChecked(wd_context_t* wd_context, int (*action)(void* param), size_t interval)
{
    unique_id_t uid = SchedulerAddTask(wd_context->scheduler, interval, action, CleanUp, wd_context, NULL);

    return (FALSE == UIDIsSame(uid, global_UID_Bad));
}

static int AddStateTasks(wd_context_t* wd_context)
{
    switch (wd_context->current_state)
    {
        case INIT_STATE:
            return (AddTaskChecked(wd_context, SendHandshakeTask, wd_context->task_interval) &&
                    AddTaskChecked(wd_context, ReceiveHandShake, wd_context->task_interval) &&
                    AddTaskChecked(wd_context, CheckStop, TASK_INTERVAL));

        case MONITOR_STATE:
            return (AddTaskChecked(wd_context, SendHeartBeat, wd_context->task_interval) &&
                    AddTaskChecked(wd_context, CheckHeartBeat, wd_context->task_interval) &&
                    AddTaskChecked(wd_context, CheckStop, TASK_INTERVAL));

        case REVIVE_STATE:
            return (AddTaskChecked(wd_context, ReviveWD, TASK_INTERVAL) &&
                    AddTaskChecked(wd_context, CheckStop, TASK_INTERVAL));

        default:
            return (FALSE);
    }
}

static int InitScheduler(wd_context_t* wd_context)
{
    wd_context->scheduler = SchedulerCreate();
    if (NULL == wd_context->scheduler)
    {
        return (FAIL);
    }

    if (FALSE == AddStateTasks(wd_context))
    {
        SchedulerDestroy(wd_context->scheduler);
        wd_context->scheduler = NULL;

        return (FAIL);
    }

    return (SUCCESS);
}

static int ReviveWD(void* param)
{
    wd_context_t* wd_context = (wd_context_t*)param;
    pid_t pid;

    if (EVENT_PEER_DEAD == wd_context->current_event)
    {
        wd_context->revive_retries = 0;   
    }
    else 
    {
        wd_context->revive_retries++;
    }

    if (MAX_REVIVE_RETRIES <= wd_context->revive_retries)
    {
        EnsureTerminateTask(wd_context);
        LogEvent(LOG_ERROR, "Attempts got to maximum, Giving up");
        wd_context->current_event = EVENT_REVIVE_FAILURE;
        Transition(wd_context);

        return (ACTION_NOT_REPEAT);
    }

    if (SUCCESS != ForkAndExecWD(wd_context, &pid))
    {
        LogEvent(LOG_WARN, "fork/exec failed during revive attempt");
        wd_context->revive_retries++;

        return (ACTION_REPEAT);
    }

    EnsureTerminateTask(wd_context);
    LogEvent(LOG_INFO, "Watchdog revived successfully!");

    wd_context->partner_pid = pid;
    wd_context->revive_retries = 0;
    wd_context->current_event = EVENT_REVIVE_SUCCESS;
    wd_context->is_first_handshake = FALSE;
    wd_context->am_i_parent = TRUE;
    Transition(wd_context);

    return (ACTION_NOT_REPEAT);
}

static int WDIsRunning(int argc,char* argv[])
{
    if (3 > argc || 0 != strcmp(argv[1], "WD_RESTART"))
    {
        return (FALSE);
    }

    return (TRUE);
}

static int SendHandshakeTask(void* param)
{
    wd_context_t* wd_context =  (wd_context_t*)param;

    kill(wd_context->partner_pid, SIGUSR1);

    return (ACTION_REPEAT);
}

static int ReceiveHandShake(void* param)
{    
    wd_context_t* wd_context =  (wd_context_t*)param;

    if (TRUE == g_received_heartbeat) 
    {
        g_received_heartbeat = FALSE;
        wd_context->missed_heartbeats = 0;
        LogEvent(LOG_INFO, "Handshake succeeded");
        wd_context->current_event = EVENT_INIT_SUCCESS;
        Transition(wd_context);

        return (ACTION_NOT_REPEAT);
    }
    
    wd_context->missed_heartbeats++;

    if (wd_context->handshake_timeout <= wd_context->missed_heartbeats) 
    {
        LogEvent(LOG_WARN, "Handshake failed");
        wd_context->current_event = EVENT_INIT_FAILURE;
        Transition(wd_context);
        
        return (ACTION_NOT_REPEAT);
    }

    return (ACTION_REPEAT);
}

static void* ThreadFunc(void* param)
{
    wd_context_t* wd_context = (wd_context_t*)param;

    while (STOP_STATE != wd_context->current_state && ERROR_STATE != wd_context->current_state)
    {
        if (SUCCESS != InitScheduler(wd_context))
        {
            wd_context->current_state = ERROR_STATE;
            SignalInitDone(wd_context);   
            break;
        }

        SchedulerRun(wd_context->scheduler);

        SchedulerDestroy(wd_context->scheduler);
        wd_context->scheduler = NULL;
    }

    switch (wd_context->current_state)
    {
        case STOP_STATE:
            StopHandler(wd_context);
            break;

        case ERROR_STATE:
            ErrorHandler(wd_context);   
            break;

        default:
            break;
    }

    return (NULL);
}

static int EnsureTerminateTask(void* param)
{
    wd_context_t* wd_context;

    wd_context = (wd_context_t*)param;

    if (0 == kill(wd_context->partner_pid, SIGKILL) && TRUE == wd_context->am_i_parent)
    {
        waitpid(wd_context->partner_pid, NULL, 0);
    }

    return (SUCCESS);
}

static int CreateMonitorThread(wd_context_t* context)
{
    if (SUCCESS != pthread_create(&g_monitor_tid, NULL, ThreadFunc, context))
    {
        return (FAIL);
    }

    g_monitor_thread_created = TRUE;

    return (SUCCESS);
}

static int SendHeartBeat(void* param)
{
    wd_context_t* wd_context;
    wd_context = (wd_context_t*)param;

    kill(wd_context->partner_pid, SIGUSR1);

    return (ACTION_REPEAT);
}

static int CheckHeartBeat(void* param)
{
    wd_context_t* wd_context = (wd_context_t*)param;
    
    if (TRUE == g_received_heartbeat) 
    {
        g_received_heartbeat = FALSE;
        wd_context->missed_heartbeats = 0;

        return (ACTION_REPEAT);        
    }

    wd_context->missed_heartbeats++;

    if (wd_context->heartbeat_timeout <= wd_context->missed_heartbeats) 
    {
        EnsureTerminateTask(wd_context);
        LogEvent(LOG_ERROR, "Watchdog stopped responding, terminated");
        wd_context->missed_heartbeats = 0;
        wd_context->current_event = EVENT_PEER_DEAD;
        Transition(wd_context);

        return (ACTION_NOT_REPEAT);
    }

    return (ACTION_REPEAT);
}

static int CheckStop(void* param)
{
    wd_context_t* wd_context;
    
    wd_context =(wd_context_t*)param;
    
    if (TRUE == g_stop_requested) 
    {
        wd_context->current_event = EVENT_STOP;
        Transition(wd_context);

        return (ACTION_NOT_REPEAT); 
    }
    
    return (ACTION_REPEAT);
}

static void SignalInitDone(wd_context_t* wd_context)
{
    pthread_mutex_lock(&g_init_mutex);
    wd_context->is_init_done = TRUE;
    pthread_cond_broadcast(&g_init_cond);
    pthread_mutex_unlock(&g_init_mutex);
}

static void SignalHandler(int signal)
{
    (void)signal;

    g_received_heartbeat = TRUE;
}

static int StopHandler(void* param)
{
    wd_context_t* wd_context = (wd_context_t*)param;

    kill(wd_context->partner_pid, SIGCONT);
    kill(wd_context->partner_pid, SIGUSR2);
    
    LogEvent(LOG_INFO, "Watchdog stopped normally");
    ThreadWDCleanUp(wd_context);

    return (SUCCESS);
}

static int ErrorHandler(void* param)
{
    wd_context_t* wd_context = (wd_context_t*)param;

    EnsureTerminateTask(param);
    LogEvent(LOG_ERROR, "Unrecoverable error, terminating"); 
    ThreadWDCleanUp(wd_context);

    _exit(FAIL);
}

static void LogEvent(log_level_t level, const char* message)
{
    if (NULL != g_logger)
    {
        LoggerWrite(g_logger, level, message);
    }
}
