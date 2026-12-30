/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h>     /* atoi() */
#include <stdio.h>      /* printf(), perror(), NULL */
#include <string.h>     /* strlen() */
#include <unistd.h>     /* close() */
#include <sys/socket.h> /* SOCK_DGRAM */

#include "net_utils.h"  /* NetOpenBoundSocket() */
#include "udp.h"        /* UDPSendMessage(), UDPRecvMessage() */

#define FAIL (1)
#define SUCCESS (0)

#define MAX_MSG (10)

int main(int argc, char* argv[])
{
    uint16_t port;
    int fd;
    int i = 0;
    char buf[MAX_MSG];
    struct sockaddr_in from;
    ssize_t len_in_bytes = 0;

    if (2 != argc)
    {
        return (FAIL);
    }

    port = atoi(argv[1]);

    fd = NetOpenBoundSocket(SOCK_DGRAM, NULL, port);
    if (-1 == fd)
    {
        return FAIL;
    }

    for (i = 0; i < 10; ++i)
    {
        len_in_bytes = UDPRecvMessage(fd, buf, MAX_MSG - 1, &from);
        if (-1 == len_in_bytes)
        {
            return FAIL;
        }
        buf[len_in_bytes] = '\0';
        printf("got message:%s\n", buf);

        if (-1 == UDPSendMessage(fd, "pong", strlen("pong"), &from))
        {
            return FAIL;
        }
    }

    if (-1 == close(fd))
    {
        perror("close fd");
        return (FAIL);
    }

    return SUCCESS;
}
