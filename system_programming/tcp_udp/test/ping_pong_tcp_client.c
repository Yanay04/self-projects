/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h>     /* atoi(), rand(), srand() */
#include <string.h>     /* strlen(), strcmp() */
#include <stdio.h>      /* printf() */
#include <unistd.h>     /* sleep() */
#include <time.h>       /* time() */

#include "net_utils.h"  /* CloseSocket() */
#include "tcp.h"        /* TCPConnect(), TCPSendMessage(), TCPRecvMessage() */

#define SUCCESS (0)
#define FAIL (1)

#define BUFF_SIZE (128)

#define MIN_DELAY (3)
#define MAX_DELAY (10)
#define MIN_PINGS (3)
#define MAX_PINGS (10)

static int RunPings(int fd, int pings);
static int RandomInRange(int min, int max);

int main(int argc, char* argv[])
{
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

    fd = TCPConnect(argv[1], port);
    if (-1 == fd)
    {
        printf("failed to connect to %s:%d\n", argv[1], port);
        return (FAIL);
    }

    printf("connected to %s:%d\n", argv[1], port);

    pings = RandomInRange(MIN_PINGS, MAX_PINGS);
    printf("will send %d pings\n", pings);

    status = RunPings(fd, pings);

    if (SUCCESS != CloseSocket(fd))
    {
        status = FAIL;
    }
    printf("disconnected\n");

    return (status);
}

/* ============= Helpers ============= */
static int RunPings(int fd, int pings)
{
    int i = 0;
    ssize_t bytes_read;
    int delay;
    char buf[BUFF_SIZE];

    for(i = 0; i < pings; ++i)
    {
        if (-1 == TCPSendMessage(fd, "ping", strlen("ping")))
        {
            printf("failed to send ping %d/%d\n", i + 1, pings);
            return (FAIL);
        }

        printf("sent ping %d/%d\n", i + 1, pings);

        bytes_read = TCPRecvMessage(fd, buf, strlen("pong"));
        if (-1 == bytes_read)
        {
            printf("failed to receive pong\n");
            return (FAIL);
        }

        if (strlen("pong") != (size_t)bytes_read)
        {
            printf("server closed the connection\n");
            return (FAIL);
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
