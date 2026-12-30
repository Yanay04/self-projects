/*****************************
 * Written by: Yanay Shem Tov
 * 
  * Description: Logger API
 * Thread- and process-safe append-only logger (pthread mutex +
 * fcntl file locking) for timestamped, leveled log lines shared
 * between the Watchdog and User processes.
 *****************************/

#ifndef WD_LOGGER_H_
#define WD_LOGGER_H_

typedef enum
{
    LOG_INFO = 0,
    LOG_WARN,
    LOG_ERROR,

    NUM_OF_LOG_LEVELS
} log_level_t;

typedef enum
{
    LOGGER_SUCCESS = 0,
    LOGGER_FAIL,

    NUM_OF_LOG_STATUS
} logger_status_t;

typedef struct logger logger_t;

   /* Description:
   Creates a new logger that appends timestamped, leveled lines
   to the given log file.

   Return: pointer to a new logger_t on success, NULL on failure.
   Complexity: O(1) time | O(n) space.

   Args: file_path - path of the log file to create or append to.

   Special cases: file_path must not be NULL. The file is opened
         with O_APPEND (never overwrites existing content) and
         O_CLOEXEC. A NULL return is
         not necessarily fatal to the caller -- callers may treat
         a NULL logger as "logging disabled" rather than aborting.
 */
logger_t* LoggerCreate(const char* file_path);

/*
   Description:
   Appends a single timestamped, leveled line to the log file.

   Return: LOGGER_SUCCESS on success, LOGGER_FAIL on failure.
   Complexity: O(n) time | O(1) space
         n - length of message.

   Args: logger - logger returned by LoggerCreate,
         level - LOG_INFO / LOG_WARN / LOG_ERROR,
         message - null-terminated line to log.

   Special cases: logger and message must not be NULL. Safe to
         call concurrently from multiple threads and from multiple
         processes sharing the same log file -- a pthread mutex
         (threads) and an fcntl write lock (processes) are both
         held for the duration of the write, so lines never
         interleave.
*/
logger_status_t LoggerWrite(logger_t* logger, log_level_t level, const char* message);

/*
   Description:
   Closes the log file and releases all resources owned by the
   logger.

   Complexity: O(1) time | O(1) space.

   Args: logger - logger returned by LoggerCreate, or NULL.

   Special cases: Safe to call with a NULL logger (no-op). The
         logger must not be used again after this call, and must
         not be destroyed while another thread may still be
         inside LoggerWrite on it.
*/
void LoggerDestroy(logger_t* logger);

#endif /* WD_LOGGER_H_ */