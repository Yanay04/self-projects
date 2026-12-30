/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <pthread.h> /* pthread_mutex_t */
#include <stdlib.h> /* malloc */
#include <fcntl.h> /* open , O_WRONLY , O_CREAT, flock, F_WRLCK, F_SETLKW, SEEK_SET */
#include <unistd.h> /* close */
#include <stdio.h> /* snprintf */
#include <time.h> /* time_t, ctime_r */
#include <errno.h> /* errno , EINTR */

#include "logger.h" /* logger API */

#define SUCCESS (0)
#define FAIL (1)

static const char* g_level_names[NUM_OF_LOG_LEVELS] = { "INFO", "WARN", "ERROR" };

struct logger
{
    int file_descriptor;
    pthread_mutex_t mutex;
};

/* ============== Helpers ==============*/

static logger_status_t LockLogFile(int file_descriptor);
static logger_status_t UnlockLogFile(int file_descriptor);
static ssize_t WriteOnce(int file_descriptor, const char* buffer, size_t length);
static logger_status_t WriteAll(int file_descriptor, const char* buffer, size_t length);

/* ================ API Implementation ================== */

logger_t* LoggerCreate(const char* file_path)
{
    logger_t* logger = NULL;

    if (NULL == file_path) 
    {
        return (NULL);
    }

    logger = (logger_t*)malloc(sizeof(*logger));
    if (NULL == logger) 
    {
        return (NULL);
    }

    logger->file_descriptor = open(file_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (-1 == logger->file_descriptor) 
    {
        free(logger);
        logger = NULL;

        return (NULL);
    }

    if (SUCCESS != pthread_mutex_init(&logger->mutex, NULL)) 
    {
        close(logger->file_descriptor);
        free(logger);
        logger = NULL;

        return (NULL);
    }

    return (logger);
}

logger_status_t LoggerWrite(logger_t* logger, log_level_t level, const char* message)
{
    time_t now;
    char timestamp_buff[26];
    size_t line_len = 0;
    const char* level_name;
    char line_buff[512] = {0};
    int write_status;

    if (NULL == logger || NULL == message) 
    {
        return (LOGGER_FAIL);
    }
    if (level >= NUM_OF_LOG_LEVELS)
    { 
        return (LOGGER_FAIL);
    }

    now = time(NULL);
    if ((time_t) - 1 == now) 
    {
        return (LOGGER_FAIL);
    }

    if (NULL == ctime_r(&now, timestamp_buff))
    {
        return (LOGGER_FAIL);
    }
    timestamp_buff[24] = '\0';

    level_name = g_level_names[level];

    line_len = snprintf(line_buff, sizeof(line_buff), "[%s] [%s] %s\n", timestamp_buff, level_name, message);

    if (SUCCESS != pthread_mutex_lock(&logger->mutex)) 
    {
        return (LOGGER_FAIL);
    }

    if (LOGGER_SUCCESS != LockLogFile(logger->file_descriptor))
    {
        pthread_mutex_unlock(&logger->mutex);
        return (LOGGER_FAIL);
    }

    write_status = WriteAll(logger->file_descriptor, line_buff, line_len);


    if (LOGGER_SUCCESS != UnlockLogFile(logger->file_descriptor))
    {
        pthread_mutex_unlock(&logger->mutex);
        return (LOGGER_FAIL);
    }

    if (SUCCESS != pthread_mutex_unlock(&logger->mutex)) 
    {
        return (LOGGER_FAIL);
    }

    if (LOGGER_SUCCESS != write_status) 
    {
        return (LOGGER_FAIL);
    }

    return (LOGGER_SUCCESS);
}

void LoggerDestroy(logger_t* logger)
{
    if (NULL == logger) 
    {
        return;
    }

    pthread_mutex_destroy(&logger->mutex);
    close(logger->file_descriptor);
    free(logger);
    logger = NULL;
}

static logger_status_t LockLogFile(int file_descriptor)
{
    struct flock lock = {0};

    lock.l_type = F_WRLCK;
    lock.l_whence = SEEK_SET;
    lock.l_start = 0;
    lock.l_len = 0;

    while (-1 == fcntl(file_descriptor, F_SETLKW, &lock))
    {
        if (EINTR != errno)
        {
            return (LOGGER_FAIL);
        }
    }

    return (LOGGER_SUCCESS);
}

static logger_status_t UnlockLogFile(int file_descriptor)
{
    struct flock lock = {0};

    lock.l_type = F_UNLCK;
    lock.l_whence = SEEK_SET;
    lock.l_start = 0;
    lock.l_len = 0;

    while (-1 == fcntl(file_descriptor, F_SETLK, &lock))
    {
        if (EINTR != errno)
        {
            return (LOGGER_FAIL);
        }
    }

    return (LOGGER_SUCCESS);
}

static ssize_t WriteOnce(int file_descriptor, const char* buffer, size_t length)
{
    ssize_t write_result = 0;
    do 
    {
        write_result = write(file_descriptor, buffer, length);

    } while (-1 == write_result && EINTR == errno);

    return (write_result);
}

static logger_status_t WriteAll(int file_descriptor, const char* buffer, size_t length)
{
    ssize_t write_result = 0;
    size_t total_written = 0;

    while (total_written < length) 
    {
        write_result = WriteOnce(file_descriptor, &buffer[total_written], length - total_written);
        if (-1 == write_result || 0 == write_result) 
        {
            return (LOGGER_FAIL);
        }

        total_written = total_written + write_result;
    }

    return (LOGGER_SUCCESS);
}