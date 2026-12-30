/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h> /* atoi() */
#include <string.h> /* strlen() */
#include <stdio.h>  /* printf(), perror() */
#include <unistd.h> /* close() */
#include <pthread.h> /* pthread_create(), pthread_join() */
#include <stdint.h>  /* intptr_t */

#include "tcp.h"    /* TCPListen(), TCPAccept(), TCPSendMessage(), TCPRecvMessage() */

#define FAIL (1)
#define SUCCESS (0)

#define MSG_MAX (10)
#define ROUNDS (10)

static int ServeClient(int clientFd)
{
    char buf[MSG_MAX];
    ssize_t len_in_bytes = 0;
    int i = 0;

    for (i = 0; i < ROUNDS; ++i)
    {
        len_in_bytes = TCPRecvMessage(clientFd, buf, strlen("ping"));
        if (-1 == len_in_bytes)
        {
            return (FAIL);
        }

        if (0 == len_in_bytes)  /* client closed early */
        {
            return (SUCCESS);
        }

        buf[len_in_bytes] = '\0';
        printf("got message: %s\n", buf);

        if (-1 == TCPSendMessage(clientFd, "pong", strlen("pong")))
        {
            return (FAIL);
        }
    }

    return (SUCCESS);
}

static void *ClientThread(void *arg)
{
    int clientFd = 0;
    int status = 0;

    clientFd = (int)(intptr_t)arg;

    status = ServeClient(clientFd);
    if (SUCCESS != status)
    {
        fprintf(stderr, "ServeClient failed, closing client %d\n", clientFd);
    }

    if (-1 == close(clientFd))
    {
        perror("close");
    }

    return ((void *)(intptr_t)status);
}

int main(int argc, char* argv[])
{
    int listenFd;
    int clientFd;
    struct sockaddr_in clientAddress;
    uint16_t port;
    int i = 0;
    int created = 0;
    pthread_t threads[10];  /* one slot per client */

    if (2 != argc)
    {
        return (FAIL);
    }

    port = atoi(argv[1]);
    listenFd = TCPListen(port);
    if (-1 == listenFd)
    {
        return (FAIL);
    }

    for (i = 0; i < 10; ++i)
    {
        clientFd = TCPAccept(listenFd, &clientAddress);
        if (-1 == clientFd)
        {
            continue;
        }

        if (0 != pthread_create(&threads[created], NULL, ClientThread,
                                (void *)(intptr_t)clientFd))
        {
            fprintf(stderr, "pthread_create failed\n");
            if (-1 == close(clientFd))
            {
                perror("close");
            }

            continue;
        }

        ++created;
    }

    for (i = 0; i < created; ++i)
    {
        void *result = NULL;

        if (0 != pthread_join(threads[i], &result))
        {
            fprintf(stderr, "pthread_join failed for thread %d\n", i);
        }
        else if (SUCCESS != (int)(intptr_t)result)
        {
            fprintf(stderr, "client thread %d ended with an error\n", i);
        }
    }

    if (-1 == close(listenFd))
    {
        perror("close");
        return (FAIL);
    }

    return (SUCCESS);
}
