/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h> /* perror, puts */
#include <sys/types.h> /* mode_t, for mkfifo */
#include <sys/stat.h> /* mkfifo */
#include <unistd.h> /* read, write, close, unlink, sleep */
#include <fcntl.h> /* open, O_WRONLY, O_RDONLY */
#include <errno.h> /* errno, EEXIST */

#define PING_PIPE "/tmp/ping_fifo"
#define PONG_PIPE "/tmp/pong_fifo"

#define FAIL (1)

int main()
{
    int pingfd = 0;
    int pongfd = 0;
    char token = 'x';
    int i = 0;
    ssize_t nbytes = 0;

    if (-1 == mkfifo(PING_PIPE, 0666))
    {
        if (EEXIST != errno) 
        {
            perror("mkfifo ping failed");
            return (FAIL);
        }
    }

    if (-1 == mkfifo(PONG_PIPE, 0666))
    {
        if (EEXIST != errno) 
        {
            if (-1 == unlink(PING_PIPE)) 
            {
                perror("unlink");
            }

            perror("mkfifo pong failed");
            return (FAIL);
        }
    }

    pingfd = open(PING_PIPE, O_WRONLY);
    if (-1 == pingfd) 
    {
        if (-1 == unlink(PING_PIPE)) 
        {
            perror("unlink");
        }
        if (-1 == unlink(PONG_PIPE)) 
        {
            perror("unlink");
        }
        perror("open ping failed");
        return (FAIL);
    }

    pongfd = open(PONG_PIPE, O_RDONLY);
    if (-1 == pongfd) 
    {
        if (-1 == unlink(PING_PIPE)) 
        {
            perror("unlink");
        }
        if (-1 == unlink(PONG_PIPE)) 
        {
            perror("unlink");
        }
        if (-1 == close(pingfd)) 
        {
            perror("close pingfd");
        }
        
        perror("open pong failed");
        return (FAIL);
    }

    for (i = 0; i < 10; ++i) 
    {
        puts("\033[1;32mPing! 🏓\033[0m");

        do
        {
            nbytes = write(pingfd, &token, 1);
        }
        while (-1 == nbytes && EINTR == errno);

        if (-1 == nbytes)
        {
            perror("write failed");
            return (FAIL);
        }

        sleep(1);

        do
        {
            nbytes = read(pongfd, &token, 1);
        }
        while (-1 == nbytes && EINTR == errno);

        if (-1 == nbytes)
        {
            perror("read failed");
            return (FAIL);
        }

        if (0 == nbytes)
        {
            fputs("read failed: the other side closed\n", stderr);
            return (FAIL);
        }
    }

    if (-1 == close(pingfd))
    {
        perror("close ping failed");
        return (FAIL);
    }

    if (-1 == close(pongfd))
    {
        perror("close pong failed");
        return (FAIL);
    }

    if (-1 == unlink(PING_PIPE))
    {
        perror("unlink ping failed");
        return (FAIL);
    }

    if (-1 == unlink(PONG_PIPE))
    {
        perror("unlink pong failed");
        return (FAIL);
    }

    return (0);
}    