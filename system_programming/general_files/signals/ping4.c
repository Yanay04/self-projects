/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h> /* perror, puts */
#include <unistd.h> /* getpid */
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
static volatile pid_t pong_pid = 0;

static void SignalHandler(int signal, siginfo_t *info, void *context);

int main(void)
{
    pid_t ping_pid = 0;
    struct sigaction sa;
    sigset_t block_mask;
    sigset_t empty_mask;
    
    ping_pid = getpid();
    fprintf(stdout,"my PID is: %d\n", ping_pid);

    sa.sa_sigaction = SignalHandler;
    sa.sa_flags = SA_SIGINFO;

    FAILCHECK(sigemptyset(&block_mask), "sigemptyset blockmask");
    FAILCHECK(sigemptyset(&empty_mask), "sigemptyset emptymask");
    FAILCHECK(sigaddset(&block_mask, SIGUSR1), "sigaddset blockmask");
    FAILCHECK(sigaddset(&block_mask, SIGUSR2), "sigaddset blockmask");
    FAILCHECK(sigprocmask(SIG_BLOCK, &block_mask, NULL), "sigprocmask blockmask");
    FAILCHECK(sigemptyset(&sa.sa_mask), "sigemptyset sigaction");
    FAILCHECK(sigaction(SIGUSR1, &sa, NULL), "sigaction SIGUSR1");
    FAILCHECK(sigaction(SIGUSR2, &sa, NULL), "sigaction SIGUSR2");

    while (TRUE) 
    {
        sigsuspend(&empty_mask);
        received_flag = 0;
        puts("\033[1;32mPing! 🏓\033[0m");

        if (-1 == kill(pong_pid, SIGUSR2))
        {
            perror("kill to pong");
            return (FAIL);
        }                                              
    }

    return (SUCCESS);
}

static void SignalHandler(int signal, siginfo_t *info, void *context)
{
    (void)signal;
    (void)context;

    pong_pid = info->si_pid;   
    received_flag = 1;
}
