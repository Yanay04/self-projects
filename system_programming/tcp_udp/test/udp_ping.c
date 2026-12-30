/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h>     /* atoi() */
#include <string.h>     /* strlen() */
#include <stdio.h>      /* printf(), NULL */
#include <unistd.h>     /* close(), sleep() */
#include <sys/socket.h> /* SOCK_DGRAM */

#include "net_utils.h"  /* NetCreateSocket(), NetFillAddr() */
#include "udp.h"        /* UDPSendMessage(), UDPRecvMessage() */

#define FAIL (1)
#define SUCCESS (0)

#define PING_PORT (5000)
#define PONG_PORT (5050)

#define MAX_MSG (10)

int main(int argc, char* argv[])
{
    int i = 0;
    const char* ip;
    struct sockaddr_in dest;
    char buf[MAX_MSG];
    int fd;
    ssize_t len_in_bytes = 0;
    uint16_t port = 0;

    if (3 != argc)
    {
        return (FAIL);
    }

    ip = argv[1];
    port = atoi(argv[2]);

    if (SUCCESS != NetFillAddr(&dest, ip, port))
    {
        return (FAIL);
    }

    fd = NetCreateSocket(SOCK_DGRAM);
    if (-1 == fd)
    {
        return (FAIL);
    }

    for (i = 0; i < 10; ++i)
    {
        if (-1 == UDPSendMessage(fd, "ping", strlen("ping"), &dest))
        {
            return (FAIL);
        }
        len_in_bytes = UDPRecvMessage(fd, buf, MAX_MSG - 1, NULL);
        if (-1 == len_in_bytes)
        {
            return (FAIL);
        }
        buf[len_in_bytes] = '\0';
        printf("got message: %s\n", buf);

        sleep(1);
    }

    close(fd);

    return 0;
}
