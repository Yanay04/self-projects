/*****************************
 * Written by: Yanay Shem Tov
 *****************************/
#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h> /* perror */
#include <unistd.h> /* fork */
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

/* ========== Declatarions ========== */
static void SignalHandler(int signal);

static volatile sig_atomic_t received_flag = 0;

int main(void)
{
    pid_t pid = 0;
    pid_t parent_pid = 0;
    struct sigaction sa;
    sigset_t block_mask;
    sigset_t empty_mask;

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

    pid = fork();
    if (-1 == pid) 
    {
        perror("fork");
        return (FAIL);
    }

    if(0 == pid)
    {
        parent_pid = getppid();

        while (TRUE) 
        {
            sigsuspend(&empty_mask);
            received_flag = 0;
            puts("Pong! 🏓");
            sleep(1);

            if (-1 == kill(parent_pid, SIGUSR1))
            {
                perror("kill to parent");
                return (FAIL);
            }
        }
    }      
    else 
    {
        while (TRUE) 
        {
            puts("Ping! 🏓");
            sleep(1);

            if (-1 == kill(pid, SIGUSR2)) 
            {
                perror("kill to child");
                return (FAIL);
            }
            sigsuspend(&empty_mask);
            received_flag = 0;
        }
    }

    return (SUCCESS);
}

static void SignalHandler(int signal)
{
    (void)signal;

    received_flag = 1;
}