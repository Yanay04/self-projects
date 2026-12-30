/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h>     /* atoi() */
#include <stdio.h>      /* perror() */
#include <string.h>     /* strlen() */
#include <unistd.h>     /* close(), sleep() */
#include <sys/socket.h> /* setsockopt(), SOCK_DGRAM, SOL_SOCKET, SO_BROADCAST */

#include "net_utils.h"  /* NetCreateSocket(), NetFillAddr() */
#include "udp.h"        /* UDPSendMessage() */

#define FAIL (1)
#define SUCCESS (0)

#define MSG_MAX (16)
static int EnableBroadcast(int fd)
{
    int on = 1;
    fd = setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
    if (-1 == fd)
    {
        perror("setsockopt");
        return (FAIL);
    }

    return (SUCCESS);
}

int main(int argc, char* argv[])
{
    uint16_t port;
    int fd;
    const char *ip;
    struct sockaddr_in dest;
    int i = 0;

    if (3 != argc)
    {
        return (FAIL);
    }

    ip = argv[1];
    port = atoi(argv[2]);

    fd = NetCreateSocket(SOCK_DGRAM);
    if (-1 == fd)
    {
        return (FAIL);
    }

    if (SUCCESS != EnableBroadcast(fd))
    {
        return (FAIL);
    }

    if (SUCCESS != NetFillAddr(&dest, ip, port))
    {
        return (FAIL);
    }

    for (i = 0; i < 10; ++i)
    {
        if (-1 == UDPSendMessage(fd, "Hello broadcast", strlen("Hello broadcast"), &dest))
        {
            return (FAIL);
        }

        sleep(1);
    }

    if (-1 == close(fd))
    {
        perror("close");
        return (FAIL);
    }

    return (SUCCESS);
}
