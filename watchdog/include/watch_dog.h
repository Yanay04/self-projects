/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Watch Dog API
 * The watchdog mechanism creates an additional
 * monitoring thread and a watchdog process.
 *
 * The User and Watchdog processes monitor each
 * other using SIGUSR1 heartbeats.
 *
 * The User process initiates a normal shutdown by
 * sending SIGCONT followed by SIGUSR2 to the
 * Watchdog process, guaranteeing delivery even if
 * the Watchdog is currently stopped.
 *
 * The watchdog preserves the original application
 * arguments so the User process can be recreated
 * with the same command-line arguments after a
 * failure.
 *
 * The initial handshake is synchronized between
 * the caller thread and the monitor thread with a
 * mutex and condition variable. Recovery
 * handshakes and ongoing monitoring use SIGUSR1
 * signals.
 *****************************/

#ifndef WD_WATCH_DOG_H_
#define WD_WATCH_DOG_H_

#include <stddef.h> /* size_t */

typedef enum 
{
    WD_SUCCESS = 0,
    WD_FAILURE,
    WD_STOP,
    WD_TIMEOUT,

    NUM_OF_STATUS
}wd_status_t;


   /* Description:
   Starts the watchdog protection mechanism.
   Creates or connects to a Watchdog process and starts
   an additional monitoring thread for the User process.
   The User and Watchdog perform the initial handshake using
   a condition variable and then monitor each other using SIGUSR1.

   Return: WD_SUCCESS on success. WD_TIMEOUT if the initial
         handshake did not complete within timeout ticks.
         WD_STOP if WDStop was called before the initial
         handshake finished. WD_FAILURE on any other internal
         failure (signal setup, allocation, thread creation).
   Complexity: Implementation dependent.

   Args: argc - original application argument count,
         argv - original application arguments,
         timeout - number of task_interval-sized ticks allowed
         for the initial handshake, and for each recovery
         handshake,
         max_missed_heartbeats - number of consecutive
         task_interval-sized ticks without a heartbeat before
         the peer is considered unavailable,
         task_interval - length, in seconds, of a single tick
         used by both of the above.
         log_file_PATH - path to txt logger file.

   Special cases: argc and argv must represent the original application
         invocation. timeout and max_missed_heartbeats must be
         greater than zero. SIGUSR1 is reserved for watchdog heartbeat
         and handshake communication while watchdog protection is active.
         If the User was recreated by an existing Watchdog, WDStart
         reconnects to that Watchdog instead of creating another one.
         WD_PATH is resolved relative to the caller's working directory
         at the time of the call, and must remain valid for the entire
         lifetime of the protected process (every future revive resolves
         it again). If the initial handshake fails (WD_TIMEOUT), the
         calling process terminates itself shortly afterward regardless
         of what the caller does with the return value, log path can not be NULL.
 */
wd_status_t WDStart(int argc, char* argv[], size_t timeout, size_t max_missed_heartbeats, size_t task_interval, const char* log_file_path);

/*
   Description:
   Stops the watchdog protection mechanism.
   Requests the monitoring thread to stop, performs a graceful
   shutdown of the Watchdog process and releases watchdog resources.

   Return: WD_SUCCESS on success, WD_FAILURE on failure.
   Complexity: Implementation dependent.

   Special cases: WDStop is blocking until the monitoring thread
         finishes its shutdown flow. The User sends SIGCONT followed
         by SIGUSR2 to the Watchdog as the normal stop request --
         SIGCONT first, so the request is delivered even if the
         Watchdog happens to be stopped (SIGSTOP) at that moment.
         Calling WDStop again after it already completed returns
         WD_SUCCESS immediately without re-running the shutdown flow.
         SIGUSR1 handling is restored to the state that existed
         before WDStart.
*/
wd_status_t WDStop(void);

#endif /* WD_WATCH_DOG_H_ */
