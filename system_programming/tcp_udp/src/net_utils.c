/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _DEFAULT_SOURCE /* SO_REUSEPORT is a Linux extension, hidden under -ansi */

#include <stdio.h>      /* perror(), fprintf(), NULL */
#include <sys/socket.h> /* socket(), bind(), struct sockaddr, AF_INET */
#include <arpa/inet.h>  /* inet_pton(), htons(), htonl() */
#include <string.h>     /* memset() */
#include <unistd.h>     /* close() */
#include <fcntl.h>      /* fcntl(), F_GETFL, F_SETFL, O_NONBLOCK */

#include "net_utils.h"  /* Net Utils API */

#define FAIL (1)
#define SUCCESS (0)

int NetCreateSocket(int type)
{
    int socketFd = 0;
    socketFd = socket(AF_INET, type, 0);

    if (-1 == socketFd)
    {
        perror("socket create");
        return (-1);
    }

    return socketFd;
}

int NetFillAddr(struct sockaddr_in *address, const char *ip, uint16_t port)
{
    memset(address, 0, sizeof(*address));
    address->sin_port = htons(port);
    address->sin_family = AF_INET;

    if (NULL == ip)
    {
        address->sin_addr.s_addr = htonl(INADDR_ANY);
    }
    else if (1 != inet_pton(AF_INET, ip, &address->sin_addr))
    {
        fprintf(stderr,"invalid IP address\n");
        return (FAIL);
    }

    return (SUCCESS);
}

int NetBind(int fd, const struct sockaddr_in *address)
{
    if (-1 == bind(fd, (const struct sockaddr*) address, sizeof(*address)))
    {
        perror("bind");
        return (FAIL);
    }

    return (SUCCESS);
}

int NetOpenBoundSocket(int type, const char *ip, uint16_t port)
{
    int fd;
    struct sockaddr_in address;
    int on = 1;

    if (SUCCESS != NetFillAddr(&address, ip, port))
    {
        return (-1);
    }

    fd = NetCreateSocket(type);
    if (-1 == fd)
    {
        return (-1);
    }

    if (-1 == setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &on, sizeof(on)))
    {
        perror("set sockopt");
        close(fd);
        return (-1);
    }

    if (SUCCESS != NetBind(fd, &address))
    {
        if (-1 == close(fd))
        {
            perror("close fd");
        }

        return (-1);
    }

    return fd;
}

int CloseSocket(int socket_fd)
{
    if (-1 == close(socket_fd))
    {
        perror("close");
        return (FAIL);
    }

    return (SUCCESS);
}

int NetSetNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (-1 == flags)
    {
        perror("fcntl F_GETFL");
        return (FAIL);
    }

    if (-1 == fcntl(fd, F_SETFL, flags | O_NONBLOCK))
    {
        perror("fcntl F_SETFL");
        return (FAIL);
    }

    return (SUCCESS);
}
