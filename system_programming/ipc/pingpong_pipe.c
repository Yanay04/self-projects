/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h> /* perror, puts */
#include <unistd.h> /* pipe, fork, read, write, close, sleep */
#include <sys/wait.h> /* wait, pid_t */
#include <errno.h>     /* EINTR */

#define FAIL (1)
#define WRITE (1)
#define READ (0)

int main()
{
    int pingfd[2] = {0};
    int pongfd[2] = {0};
    pid_t pid = 0;
    char buffer = 0;
    int i = 0;
    ssize_t nbytes = 0;

    if (-1 == pipe(pingfd)) 
    {
        perror("pipe ping failed");
        return (FAIL);
    }

    if (-1 == pipe(pongfd)) 
    {
        if (-1 == close(pingfd[READ])) 
        {
            perror("pingfd[READ]");
        }
        if (-1 == close(pingfd[WRITE])) 
        {
            perror("pingfd[WRITE]");
        }

        perror("pipe pong failed");
        return (FAIL);
    }

    pid = fork();
    if (-1 == pid) 
    {
        if (-1 == close(pingfd[READ])) 
        {
            perror("pingfd[READ]");
        }
        if (-1 == close(pingfd[WRITE])) 
        {
            perror("pingfd[WRITE]");
        }
        if (-1 == close(pongfd[READ])) 
        {
            perror("pongfd[READ]");
        }
        if (-1 == close(pongfd[WRITE])) 
        {
            perror("pongfd[WRITE]");
        }
        
        perror("fork failed");
        return (FAIL);
    }

    if (0 == pid) 
    {
        if (-1 == close(pingfd[WRITE]))
        {
            perror("child close pingfd[WRITE] failed");
            return (FAIL);
        }

        if (-1 == close(pongfd[READ]))
        {
            perror("child close pongfd[READ] failed");
            return (FAIL);
        }
        
        for (i = 0; i < 10; ++i) 
        {
            do
            {
                nbytes = read(pingfd[READ], &buffer, 1);
            }
            while (-1 == nbytes && EINTR == errno);

            if (-1 == nbytes)
            {
                perror("child read failed");
                return (FAIL);
            }

            if (0 == nbytes)
            {
                fputs("child read failed: the other side closed\n", stderr);
                return (FAIL);
            }

            puts("\033[1;31mPong! 🏓\033[0m");

            do
            {
                nbytes = write(pongfd[WRITE], "i", 1);
            }
            while (-1 == nbytes && EINTR == errno);

            if (-1 == nbytes)
            {
                perror("child write failed");
                return (FAIL);
            }

            sleep(1);
        }

        if (-1 == close(pingfd[READ]))
        {
            perror("child close pingfd[READ] failed");
            return (FAIL);
        }

        if (-1 == close(pongfd[WRITE]))
        {
            perror("child close pongfd[WRITE] failed");
            return (FAIL);
        }
    }

    else
    {
        if (-1 == close(pingfd[READ]))
        {
            perror("parent close pingfd[READ] failed");
            return (FAIL);
        }

        if (-1 == close(pongfd[WRITE]))
        {
            perror("parent close pongfd[WRITE] failed");
            return (FAIL);
        }

        for (i = 0; i < 10; ++i) 
        {
            puts("\033[1;32mPing! 🏓\033[0m");

            do
            {
                nbytes = write(pingfd[WRITE], "o", 1);
            }
            while (-1 == nbytes && EINTR == errno);

            if (-1 == nbytes)
            {
                perror("parent write failed");
                return (FAIL);
            }

            sleep(1);

            do
            {
                nbytes = read(pongfd[READ], &buffer, 1);
            }
            while (-1 == nbytes && EINTR == errno);

            if (-1 == nbytes)
            {
                perror("parent read failed");
                return (FAIL);
            }

            if (0 == nbytes)
            {
                fputs("parent read failed: the other side closed\n", stderr);
                return (FAIL);
            }
        }

        if (-1 == close(pingfd[WRITE]))
        {
            perror("parent close pingfd[WRITE] failed");
            return (FAIL);
        }

        if (-1 == close(pongfd[READ]))
        {
            perror("parent close pongfd[READ] failed");
            return (FAIL);
        }

        if (-1 == wait(NULL))
        {
            perror("wait failed");
            return (FAIL);
        }
    }

    return (0);
}