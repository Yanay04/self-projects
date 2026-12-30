/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h> /* perror, puts */
#include <unistd.h> /* read, write, close, sleep */
#include <fcntl.h> /* open, O_RDONLY, O_WRONLY */
#include <errno.h> /* EINTR */

#define PING_PIPE "/tmp/ping_fifo"
#define PONG_PIPE "/tmp/pong_fifo"

#define FAIL (1)

#define FAIL (1)

int main()
{
    char token = 0;
    int pongfd = 0;
    int pingfd = 0;
    int i = 0;
    ssize_t nbytes = 0;

    pingfd = open(PING_PIPE, O_RDONLY);
    if (-1 == pingfd) 
    {
        perror("open ping failed");
        return (FAIL);
    }

    pongfd = open(PONG_PIPE, O_WRONLY);
    if (-1 == pongfd) 
    {
        if (-1 == close(pingfd)) 
        {
            perror("pingfd close");
        }
        
        perror("open pong failed");
        return (FAIL);
    }

    for (i = 0; i < 10; ++i) 
    {
        do
        {
            nbytes = read(pingfd, &token, 1);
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

        puts("\033[1;31mPong! 🏓\033[0m");
        sleep(1);

        do
        {
            nbytes = write(pongfd, &token, 1);
        }
        while (-1 == nbytes && EINTR == errno);

        if (-1 == nbytes)
        {
            perror("write failed");
            return (FAIL);
        }
    }

    if (-1 == close(pongfd))
    {
        perror("close pong failed");
        return (FAIL);
    }

    if (-1 == close(pingfd))
    {
        perror("close ping failed");
        return (FAIL);
    }

    return (0);
}   