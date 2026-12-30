/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h>     /* atoi(), rand(), srand() */
#include <string.h>     /* strlen(), strcmp() */
#include <stdio.h>      /* printf() */
#include <unistd.h>     /* sleep() */
#include <time.h>       /* time() */
#include <sys/socket.h> /* SOCK_DGRAM */

#include "net_utils.h"  /* NetFillAddr(), NetCreateSocket(), CloseSocket() */
#include "udp.h"        /* UDPSendMessage(), UDPRecvMessage() */

#define SUCCESS (0)
#define FAIL (1)

#define BUFF_SIZE (128)

#define MIN_DELAY (3)
#define MAX_DELAY (10)
#define MIN_PINGS (3)
#define MAX_PINGS (10)

static int RunPings(int fd, const struct sockaddr_in *server, int pings);
static int RandomInRange(int min, int max);

int main(int argc, char *argv[])
{
    struct sockaddr_in server = {0};
    uint16_t port = -1;
    int fd = -1;
    int pings = 0;
    int status = SUCCESS;

    if (3 != argc)
    {
        return (FAIL);
    }

    port = atoi(argv[2]);

    srand(time(NULL));

    if (SUCCESS != NetFillAddr(&server, argv[1], port))
    {
        return (FAIL);
    }

    fd = NetCreateSocket(SOCK_DGRAM);
    if (-1 == fd)
    {
        return (FAIL);
    }

    printf("sending to %s:%d\n", argv[1], port);

    pings = RandomInRange(MIN_PINGS, MAX_PINGS);
    printf("will send %d pings\n", pings);

    status = RunPings(fd, &server, pings);

    if (SUCCESS != CloseSocket(fd))
    {
        status = FAIL;
    }

    return (status);
}

/* ============= Helpers ============= */
static int RunPings(int fd, const struct sockaddr_in *server, int pings)
{
    int i = 0;
    int delay = 0;
    ssize_t bytes_read = -1;
    char buf[BUFF_SIZE] = {0};
    struct sockaddr_in from;

    for (i = 0; i < pings; ++i)
    {
        if (-1 == UDPSendMessage(fd, "ping", strlen("ping"), server))
        {
            printf("failed to send ping %d/%d\n", i + 1, pings);
            return (FAIL);
        }

        printf("sent ping %d/%d\n", i + 1, pings);

        bytes_read = UDPRecvMessage(fd, buf, BUFF_SIZE - 1, &from);
        if (-1 == bytes_read)
        {
            printf("failed to receive pong\n");
            return (FAIL);
        }
        if (from.sin_addr.s_addr != server->sin_addr.s_addr ||
            from.sin_port != server->sin_port)
        {
        printf("ignored a datagram from another source\n");
        }

        buf[bytes_read] = '\0';

        if (0 != strcmp(buf, "pong"))
        {
            printf("unexpected reply: '%s'\n", buf);
            return (FAIL);
        }

        printf("received pong\n");

        if (i < pings - 1)
        {
            delay = RandomInRange(MIN_DELAY, MAX_DELAY);
            printf("waiting %d seconds\n", delay);
            sleep(delay);
        }
    }

    return (SUCCESS);
}

static int RandomInRange(int min, int max)
{
    return (min + rand() % (max - min + 1));
}
