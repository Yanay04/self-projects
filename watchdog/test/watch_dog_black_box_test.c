/***********************************************
 * Watchdog black-box test fixture.
 * Uses only the public Watchdog API and does not
 * inspect the internal restart protocol.
 ***********************************************/

#define _POSIX_C_SOURCE (200809L)

#include <errno.h>   /* errno, EINTR */
#include <fcntl.h>   /* open, file flags */
#include <pthread.h> /* pthread_create, pthread_join */
#include <signal.h>  /* sigaction, sig_atomic_t */
#include <stdio.h>   /* printf, snprintf */
#include <stdlib.h>  /* getenv */
#include <string.h>  /* strcmp */
#include <time.h>    /* clock_gettime, nanosleep */
#include <unistd.h>  /* close, getpid, write */

#include "watch_dog.h" /* WDStart, WDStop */

#define SUCCESS (0)
#define FAILURE (1)
#define TRUE (1)
#define FALSE (0)

#define HANDSHAKE_TIMEOUT (3)
#define MAX_MISSED_HEARTBEATS (3)
#define INTERVAL_SECONDS (1)
#ifndef WD_TEST_LOG_PATH
#define WD_TEST_LOG_PATH ("./bin/debug/watch_dog.log")
#endif

#define LOG_FILE_PATH (WD_TEST_LOG_PATH)
#define PID_BUFFER_SIZE (32)

#define TEST_MODE_ENV ("WD_TEST_MODE")
#define RESULT_PATH_ENV ("WD_TEST_RESULT_PATH")
#define MEASURE_MODE ("measure")
#define PROTECT_MODE ("protect")
#define INVALID_MODE ("invalid")
#define REPEAT_MODE ("repeat")
#define SIGNAL_RESTORE_MODE ("signal_restore")
#define START_STOP_MODE ("start_stop")

static volatile sig_atomic_t g_should_stop = FALSE;
static volatile sig_atomic_t g_usr1_received = FALSE;

typedef struct start_args
{
    int argc;
    char** argv;
    wd_status_t status;
} start_args_t;

static int RunMeasure(int argc, char* argv[]);
static int RunProtectedFixture(int argc, char* argv[]);
static int RunInvalidArguments(int argc, char* argv[]);
static int RunRepeatedLifecycle(int argc, char* argv[]);
static int RunSignalRestore(int argc, char* argv[]);
static int RunStartStop(int argc, char* argv[]);
static int RecordPid(const char* path);
static void StopSignalHandler(int signal);
static void UserSignalHandler(int signal);
static int InitStopSignal(void);
static double DiffMilliseconds(const struct timespec* start, const struct timespec* end);
static void* StartThread(void* param);

int main(int argc, char* argv[])
{
    const char* mode = getenv(TEST_MODE_ENV);

    if (NULL == mode)
    {
        fprintf(stderr, "%s must be set to measure or protect\n", TEST_MODE_ENV);

        return (FAILURE);
    }

    if (0 == strcmp(mode, MEASURE_MODE))
    {
        return (RunMeasure(argc, argv));
    }

    if (0 == strcmp(mode, PROTECT_MODE))
    {
        return (RunProtectedFixture(argc, argv));
    }

    if (0 == strcmp(mode, INVALID_MODE))
    {
        return (RunInvalidArguments(argc, argv));
    }

    if (0 == strcmp(mode, REPEAT_MODE))
    {
        return (RunRepeatedLifecycle(argc, argv));
    }

    if (0 == strcmp(mode, SIGNAL_RESTORE_MODE))
    {
        return (RunSignalRestore(argc, argv));
    }

    if (0 == strcmp(mode, START_STOP_MODE))
    {
        return (RunStartStop(argc, argv));
    }

    fprintf(stderr, "Invalid %s value: %s\n", TEST_MODE_ENV, mode);

    return (FAILURE);
}

static int RunMeasure(int argc, char* argv[])
{
    struct timespec start_time;
    struct timespec end_time;
    double start_ms = 0.0;
    double stop_ms = 0.0;

    if (-1 == clock_gettime(CLOCK_MONOTONIC, &start_time))
    {
        return (FAILURE);
    }

    if (WD_SUCCESS !=
        WDStart(argc, argv, HANDSHAKE_TIMEOUT, MAX_MISSED_HEARTBEATS, INTERVAL_SECONDS,
                LOG_FILE_PATH))
    {
        return (FAILURE);
    }

    if (-1 == clock_gettime(CLOCK_MONOTONIC, &end_time))
    {
        WDStop();

        return (FAILURE);
    }

    start_ms = DiffMilliseconds(&start_time, &end_time);

    if (-1 == clock_gettime(CLOCK_MONOTONIC, &start_time))
    {
        WDStop();

        return (FAILURE);
    }

    if (WD_SUCCESS != WDStop())
    {
        return (FAILURE);
    }

    if (-1 == clock_gettime(CLOCK_MONOTONIC, &end_time))
    {
        return (FAILURE);
    }

    stop_ms = DiffMilliseconds(&start_time, &end_time);
    printf("WDSTART_MS=%.3f\n", start_ms);
    printf("WDSTOP_MS=%.3f\n", stop_ms);

    return (SUCCESS);
}

static int RunProtectedFixture(int argc, char* argv[])
{
    const char* result_path = getenv(RESULT_PATH_ENV);
    struct timespec sleep_time;

    if (NULL == result_path || SUCCESS != InitStopSignal())
    {
        return (FAILURE);
    }

    if (WD_SUCCESS !=
        WDStart(argc, argv, HANDSHAKE_TIMEOUT, MAX_MISSED_HEARTBEATS, INTERVAL_SECONDS,
                LOG_FILE_PATH))
    {
        return (FAILURE);
    }

    if (SUCCESS != RecordPid(result_path))
    {
        WDStop();

        return (FAILURE);
    }

    sleep_time.tv_sec = 0;
    sleep_time.tv_nsec = 100000000L;
    while (FALSE == g_should_stop)
    {
        nanosleep(&sleep_time, NULL);
    }

    return (WD_SUCCESS == WDStop() ? SUCCESS : FAILURE);
}

static int RunInvalidArguments(int argc, char* argv[])
{
    if (WD_FAILURE != WDStart(argc, argv, 0, MAX_MISSED_HEARTBEATS, INTERVAL_SECONDS,
                              LOG_FILE_PATH) ||
        WD_FAILURE != WDStart(argc, argv, HANDSHAKE_TIMEOUT, 0, INTERVAL_SECONDS,
                              LOG_FILE_PATH) ||
        WD_FAILURE != WDStart(argc, argv, HANDSHAKE_TIMEOUT, MAX_MISSED_HEARTBEATS, 0,
                              LOG_FILE_PATH) ||
        WD_FAILURE != WDStart(argc, argv, HANDSHAKE_TIMEOUT, MAX_MISSED_HEARTBEATS,
                              INTERVAL_SECONDS, NULL) ||
        WD_FAILURE != WDStop())
    {
        return (FAILURE);
    }

    return (SUCCESS);
}

static int RunRepeatedLifecycle(int argc, char* argv[])
{
    size_t cycle = 0;

    for (cycle = 0; cycle < 2; ++cycle)
    {
        if (WD_SUCCESS !=
                WDStart(argc, argv, HANDSHAKE_TIMEOUT, MAX_MISSED_HEARTBEATS,
                        INTERVAL_SECONDS, LOG_FILE_PATH) ||
            WD_SUCCESS != WDStop())
        {
            return (FAILURE);
        }
    }

    return (SUCCESS);
}

static int RunSignalRestore(int argc, char* argv[])
{
    struct sigaction action;

    action.sa_handler = UserSignalHandler;
    action.sa_flags = 0;
    if (-1 == sigemptyset(&action.sa_mask) || -1 == sigaction(SIGUSR1, &action, NULL))
    {
        return (FAILURE);
    }

    if (WD_SUCCESS !=
            WDStart(argc, argv, HANDSHAKE_TIMEOUT, MAX_MISSED_HEARTBEATS, INTERVAL_SECONDS,
                    LOG_FILE_PATH) ||
        WD_SUCCESS != WDStop() || -1 == raise(SIGUSR1))
    {
        return (FAILURE);
    }

    return (TRUE == g_usr1_received ? SUCCESS : FAILURE);
}

static int RunStartStop(int argc, char* argv[])
{
    pthread_t thread;
    start_args_t args;
    struct timespec delay;
    wd_status_t stop_status = WD_FAILURE;

    args.argc = argc;
    args.argv = argv;
    args.status = WD_FAILURE;

    if (0 != pthread_create(&thread, NULL, StartThread, &args))
    {
        return (FAILURE);
    }

    delay.tv_sec = 0;
    delay.tv_nsec = 100000000L;
    nanosleep(&delay, NULL);

    stop_status = WDStop();
    if (0 != pthread_join(thread, NULL))
    {
        return (FAILURE);
    }

    if (WD_SUCCESS != stop_status ||
        (WD_SUCCESS != args.status && WD_STOP != args.status))
    {
        fprintf(stderr, "WDStart status: %d, WDStop status: %d\n", (int) args.status,
                (int) stop_status);
    }

    return (WD_SUCCESS == stop_status &&
                    (WD_SUCCESS == args.status || WD_STOP == args.status)
                ? SUCCESS
                : FAILURE);
}

static int RecordPid(const char* path)
{
    char pid_buffer[PID_BUFFER_SIZE] = {0};
    int file_descriptor = -1;
    int length = 0;
    ssize_t written = 0;

    file_descriptor = open(path, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (-1 == file_descriptor)
    {
        return (FAILURE);
    }

    length = snprintf(pid_buffer, sizeof(pid_buffer), "%ld\n", (long) getpid());
    if (0 > length || sizeof(pid_buffer) <= (size_t) length)
    {
        close(file_descriptor);

        return (FAILURE);
    }

    written = write(file_descriptor, pid_buffer, (size_t) length);
    if ((ssize_t) length != written || -1 == close(file_descriptor))
    {
        return (FAILURE);
    }

    return (SUCCESS);
}

static void StopSignalHandler(int signal)
{
    (void) signal;
    g_should_stop = TRUE;
}

static void UserSignalHandler(int signal)
{
    (void) signal;
    g_usr1_received = TRUE;
}

static int InitStopSignal(void)
{
    struct sigaction action;

    action.sa_handler = StopSignalHandler;
    action.sa_flags = 0;
    if (-1 == sigemptyset(&action.sa_mask) || -1 == sigaction(SIGTERM, &action, NULL))
    {
        return (FAILURE);
    }

    return (SUCCESS);
}

static double DiffMilliseconds(const struct timespec* start, const struct timespec* end)
{
    double seconds = (double) (end->tv_sec - start->tv_sec) * 1000.0;
    double nanoseconds = (double) (end->tv_nsec - start->tv_nsec) / 1000000.0;

    return (seconds + nanoseconds);
}

static void* StartThread(void* param)
{
    start_args_t* args = (start_args_t*) param;

    args->status =
        WDStart(args->argc, args->argv, HANDSHAKE_TIMEOUT, MAX_MISSED_HEARTBEATS,
                INTERVAL_SECONDS, LOG_FILE_PATH);

    return (NULL);
}