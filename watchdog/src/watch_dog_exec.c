/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h>     /* perror, fprintf, snprintf */
#include <stdlib.h>    /* malloc, free, atoi */
#include <unistd.h>    /* fork, execv, getppid */
#include <signal.h>    /* sig_atomic_t, struct sigaction, kill */
#include <string.h>    /* strcmp */
#include <sys/types.h> /* pid_t */
#include <sys/wait.h>  /* waitpid */
#include <time.h>      /* nanosleep */
#include <errno.h> /* errno, EINTR */

#include "logger.h" /* Logger API */

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)
#define FALSE (0)

#define MAX_REVIVE_RETRIES (10)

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
    pid_t partner_pid; 

    wd_state_t current_state;
    wd_event_t current_event;

    size_t revive_retries;
    size_t missed_heartbeats;

    size_t handshake_timeout;
    size_t heartbeat_timeout;
    size_t task_interval;

    int argc;
    char **argv;

    int is_first_handshake;
    int am_i_parent;

} wd_context_t;

/* =========== Globals ================*/

static wd_context_t g_wd_context;
static volatile sig_atomic_t g_received_heartbeat = FALSE;
static volatile sig_atomic_t g_stop_requested = FALSE;
static logger_t* g_logger = NULL;

/* =============== Logger =============*/

static void LogEvent(log_level_t level, const char* message);

/* ============= Signal Handling =================*/

static int InitSignals(void);
static void SignalHandlerUsr1(int signal);
static void SignalHandlerUsr2(int signal);

/* =============== Helpers ================ */

static int InitWDContext(int argc, char* argv[]);
static int CreateProcess(wd_context_t* wd_context,pid_t* out_pid);
static void RunStateAction(wd_context_t* wd_context);

/* ============== Tasks ===============*/

static int CheckHandShake(wd_context_t* wd_context);
static int SendHeartBeat(wd_context_t* wd_context);
static int CheckHeartBeat(wd_context_t* wd_context);
static int CheckStop(wd_context_t* wd_context);
static int ReviveUser(wd_context_t* wd_context);
static int EnsureTerminateTask(wd_context_t* wd_context);

/* ============ Transition Functions ===============*/

static wd_state_t TransitionInitState(wd_context_t* wd_context);
static wd_state_t TransitionMonitorState(wd_context_t* wd_context);
static wd_state_t TransitionReviveState(wd_context_t* wd_context);
static void Transition(wd_context_t* wd_context);

int main(int argc, char *argv[])
{
    if (SUCCESS != InitSignals())
    {
        return (FAIL);
    }

    if (SUCCESS != InitWDContext(argc, argv))
    {
        return (FAIL);
    }

    g_logger = LoggerCreate(argv[4]);

    while (FALSE == g_stop_requested)
    {
        struct timespec sleep_time;
        struct timespec remaining;

        sleep_time.tv_sec = (time_t)g_wd_context.task_interval;
        sleep_time.tv_nsec = 0;

        while (-1 == nanosleep(&sleep_time, &remaining) && EINTR == errno)
        {
            sleep_time = remaining;
        }

        if (SUCCESS != CheckStop(&g_wd_context))
        {
            break;
        }

        RunStateAction(&g_wd_context);
    }

    LogEvent(LOG_INFO, "Watchdog stopped normally");
    LoggerDestroy(g_logger);
    g_logger = NULL;

    return (SUCCESS);
}

static void RunStateAction(wd_context_t* wd_context)
{
    switch (wd_context->current_state)
    {
        case INIT_STATE:
            SendHeartBeat(wd_context);
            CheckHandShake(wd_context);
            break;

        case MONITOR_STATE:
            SendHeartBeat(wd_context);
            CheckHeartBeat(wd_context);
            break;

        case REVIVE_STATE:
            ReviveUser(wd_context);
            break;

        case ERROR_STATE:
            LogEvent(LOG_ERROR, "Unrecoverable error, terminating");
            LoggerDestroy(g_logger);
            g_logger = NULL;
            _exit(FAIL);

        default:
            break;
    }
}

static int InitSignals(void)
{
    struct sigaction sa1;
    struct sigaction sa2;

    sa1.sa_flags = 0;
    sa1.sa_handler = SignalHandlerUsr1;

    sigemptyset(&sa1.sa_mask);
    if (-1 == sigaction(SIGUSR1, &sa1, NULL)) 
    {
        return (FAIL);
    }

    sa2.sa_flags = 0;
    sa2.sa_handler = SignalHandlerUsr2;

    sigemptyset(&sa2.sa_mask);
    if (-1 == sigaction(SIGUSR2, &sa2, NULL)) 
    {
        return (FAIL);
    }

    return (SUCCESS);
}
static int InitWDContext(int argc, char *argv[])
{
    g_wd_context.partner_pid = getppid();
    g_wd_context.missed_heartbeats = 0;
    g_wd_context.current_state = INIT_STATE;
    g_wd_context.handshake_timeout = (size_t)atoi(argv[1]);
    g_wd_context.heartbeat_timeout = (size_t)atoi(argv[2]);
    g_wd_context.task_interval = (size_t)atoi(argv[3]);
    if (0 == g_wd_context.task_interval)
    {
        return (FAIL);
    }

    g_wd_context.argc = argc;
    g_wd_context.argv = argv;
    g_wd_context.is_first_handshake = TRUE;
    g_wd_context.am_i_parent = FALSE;

    return (SUCCESS);
}

static int CreateProcess(wd_context_t* wd_context,pid_t* out_pid)
{
    pid_t pid;
    char** new_argv = NULL;
    char my_pid_str[16] = {0};
    size_t user_count = 0;
    size_t i = 0;

    pid = fork();
    if (-1 == pid) 
    {
        wd_context->revive_retries++;
        return (FAIL);
    }

    if (0 == pid) 
    {
        snprintf(my_pid_str, sizeof(my_pid_str), "%d", getppid());
        user_count = wd_context->argc - 6;

        new_argv = (char**)malloc((user_count + 4) * sizeof(char*));
        if (NULL == new_argv)
        {
            _exit(FAIL);
        }

        new_argv[0] = wd_context->argv[5];
        new_argv[1] = "WD_RESTART";
        new_argv[2] = my_pid_str;

        for (i = 0; i < user_count; i++)
        {
            new_argv[3 + i] = wd_context->argv[6 + i];
        }

        new_argv[3 + user_count] = NULL;

        execv(new_argv[0], new_argv);
        _exit(FAIL);
        
    }

    *out_pid = pid;

    return (SUCCESS);
}

static void SignalHandlerUsr1(int signal)
{
    (void)signal;

    g_received_heartbeat = TRUE;
}

static void SignalHandlerUsr2(int signal)
{
    (void)signal;

    g_stop_requested = TRUE;
}

static int CheckHandShake(wd_context_t* wd_context)
{    
    if (TRUE == g_received_heartbeat) 
    {
        g_received_heartbeat = FALSE;
        wd_context->missed_heartbeats = 0;
        wd_context->revive_retries = 0;
        LogEvent(LOG_INFO, "Handshake succeeded");
        wd_context->current_event = EVENT_INIT_SUCCESS;
        Transition(wd_context);

        return (SUCCESS);
    }

    wd_context->missed_heartbeats++;

    if (wd_context->handshake_timeout <= wd_context->missed_heartbeats)
    {
        LogEvent(LOG_WARN, "Handshake failed");
        wd_context->current_event = EVENT_INIT_FAILURE;
        Transition(wd_context);
        
        return (FAIL);
    }

    return (SUCCESS);
}

static int SendHeartBeat(wd_context_t* wd_context)
{
    kill(wd_context->partner_pid, SIGUSR1);

    return (SUCCESS);
}

static int CheckHeartBeat(wd_context_t* wd_context)
{ 
    if (TRUE == g_received_heartbeat) 
    {
        g_received_heartbeat = FALSE;
        wd_context->missed_heartbeats = 0;
        
        return (SUCCESS);        
    }

    wd_context->missed_heartbeats++;

    if (wd_context->heartbeat_timeout <= wd_context->missed_heartbeats)
    {
        EnsureTerminateTask(wd_context);
        LogEvent(LOG_ERROR, "User stopped responding, terminated");
        wd_context->current_event = EVENT_PEER_DEAD;
        Transition(wd_context);

        return (FAIL);
    }

    return (SUCCESS);
}

static int CheckStop(wd_context_t* wd_context)
{
    (void)wd_context;

    if (TRUE == g_stop_requested) 
    {
        return (FAIL);
    }

    return (SUCCESS);
}

static int EnsureTerminateTask(wd_context_t* wd_context)
{
    kill(wd_context->partner_pid, SIGKILL);

    if (TRUE == wd_context->am_i_parent)
    {
        waitpid(wd_context->partner_pid, NULL, 0);
    }

    return (SUCCESS);
}

static int ReviveUser(wd_context_t* wd_context)
{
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

        return (FAIL);
    }

    if (SUCCESS != CreateProcess(wd_context, &pid))
    {
        LogEvent(LOG_WARN, "fork/exec failed during revive attempt");
        wd_context->revive_retries++;

        return (FAIL);
    }

    EnsureTerminateTask(wd_context);
    LogEvent(LOG_INFO, "User revived successfully!");

    wd_context->partner_pid = pid;
    wd_context->missed_heartbeats = 0;
    wd_context->current_event = EVENT_REVIVE_SUCCESS;
    wd_context->is_first_handshake = FALSE;
    wd_context->am_i_parent = TRUE;

    Transition(wd_context);

    return (SUCCESS);
}

static wd_state_t TransitionInitState(wd_context_t* wd_context)
{
    switch (wd_context->current_event) 
    {
        case EVENT_INIT_FAILURE:
            return (TRUE == wd_context->is_first_handshake) ? (ERROR_STATE) : (REVIVE_STATE);

        case EVENT_INIT_SUCCESS:
            return (MONITOR_STATE);

        default:
            return (wd_context->current_state);            
    }
}

static wd_state_t TransitionMonitorState(wd_context_t* wd_context)
{
    switch (wd_context->current_event) 
    {
        case EVENT_PEER_DEAD:
            return (REVIVE_STATE);

        default:
            return (wd_context->current_state);
    }
}

static wd_state_t TransitionReviveState(wd_context_t* wd_context)
{
    switch (wd_context->current_event) 
    {
        case EVENT_REVIVE_FAILURE:
            return (ERROR_STATE);

        case EVENT_REVIVE_SUCCESS:
            return (INIT_STATE);

        default:
            return (wd_context->current_state);    
    }
}

static void Transition(wd_context_t* wd_context)
{
    wd_state_t next_state;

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
}

static void LogEvent(log_level_t level, const char* message)
{
    if (NULL != g_logger)
    {
        LoggerWrite(g_logger, level, message);
    }
}
