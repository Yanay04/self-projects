/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h> /* atoi() */
#include <string.h> /* strlen() */
#include <stdio.h>  /* printf(), perror() */
#include <unistd.h> /* close(), sleep() */

#include "tcp.h"    /* TCPConnect(), TCPSendMessage(), TCPRecvMessage() */

#define FAIL (1)
#define SUCCESS (0)

#define MSG_MAX (10)

int main(int argc, char* argv[])
{
    int fd;
    uint16_t port;
    char buf[MSG_MAX];
    ssize_t len_in_bytes = 0;
    int i = 0;

    if (3 != argc)
    {
        return (FAIL);
    }

    port = atoi(argv[2]);
    fd = TCPConnect(argv[1], port);
    if (-1 == fd)
    {
        return (FAIL);
    }

    for (i = 0; i < 10; ++i)
    {
        if (-1 == TCPSendMessage(fd, "ping", strlen("ping")))
        {
            break;
        }

        len_in_bytes = TCPRecvMessage(fd, buf, strlen("pong"));
        if (0 >= len_in_bytes)
        {
            break;
        }

        buf[len_in_bytes] = '\0';
        printf("got message: %s\n", buf);
        sleep(1);
    }

    if (-1 == close(fd))
    {
        perror("close");
        return (FAIL);
    }

    return (0);
}
