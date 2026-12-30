/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdlib.h> /* exit, atoi */
#include <stdio.h> /* perror, puts, snprintf */
#include <unistd.h> /* fork, execlp, sleep */
#include <sys/types.h> /* pid_t */
#include <signal.h> /* sig_atomic_t , struct sigaction*/

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)

#define FAILCHECK(call, msg) \
    do { \
        if (-1 == (call)) \
        { \
            perror(msg); \
            return (FAIL); \
        } \
    } while (0)


static volatile sig_atomic_t received_flag = 0;


static void SignalHandler(int signal);

int main(int argc, char* argv[])
{
    pid_t ping_pid = 0;
    struct sigaction sa;
    sigset_t block_mask;
    sigset_t empty_mask;

    if (2 != argc) 
    {
       fprintf(stderr, "usage: pong <ping_pid>\n");
       exit(FAIL); 
    }

    ping_pid = atoi(argv[1]);

    sa.sa_handler = SignalHandler;
    sa.sa_flags = 0;

    FAILCHECK(sigemptyset(&block_mask), "sigemptyset blockmask");
    FAILCHECK(sigemptyset(&empty_mask), "sigemptyset emptymask");
    FAILCHECK(sigaddset(&block_mask, SIGUSR1), "sigaddset blockmask");
    FAILCHECK(sigaddset(&block_mask, SIGUSR2), "sigaddset blockmask");
    FAILCHECK(sigprocmask(SIG_BLOCK, &block_mask, NULL), "sigprocmask blockmask");
    FAILCHECK(sigemptyset(&sa.sa_mask), "sigemptyset sigaction");
    FAILCHECK(sigaction(SIGUSR1, &sa, NULL), "sigaction SIGUSR1");
    FAILCHECK(sigaction(SIGUSR2, &sa, NULL), "sigaction SIGUSR2");

    if (-1 == kill(ping_pid, SIGUSR2)) 
    {
        perror("kill to parent");
        return (FAIL);
    }

    while (TRUE) 
    {
        sigsuspend(&empty_mask);
        received_flag = 0;

        puts("\033[1;31mPong! 🏓\033[0m");
        sleep(1);

            if (-1 == kill(ping_pid, SIGUSR2)) 
            {
                perror("kill to parent");
                return (FAIL);
            }
    }

    return (SUCCESS);
}

static void SignalHandler(int signal)
{
    (void)signal;

    received_flag = 1;
}