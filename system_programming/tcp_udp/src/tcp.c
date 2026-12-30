/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdio.h>      /* perror(), NULL */
#include <unistd.h>     /* close() */
#include <sys/socket.h> /* listen(), accept(), connect(), send(), recv(), socklen_t, struct sockaddr, SOCK_STREAM, MSG_NOSIGNAL */
#include <errno.h>      /* errno, EAGAIN, EWOULDBLOCK */

#include "net_utils.h"  /* NetCreateSocket(), NetFillAddr(), NetOpenBoundSocket() */
#include "tcp.h"        /* TCP API */

#define SUCCESS (0)

#define BACKLOG (5) /* pending connections queue */

int TCPListen(uint16_t port)
{
    int listenFd;

    listenFd = NetOpenBoundSocket(SOCK_STREAM, NULL, port);
    if (-1 == listenFd)
    {
        return (-1);
    }

    if (-1 == listen(listenFd, BACKLOG))
    {
        perror("listen");
        close(listenFd);
        return (-1);
    }

    return (listenFd);
}

int TCPAccept(int listenFd, struct sockaddr_in *client)
{
    struct sockaddr_in peer_addr;
    socklen_t peerLen = sizeof(peer_addr);

    int clientFd = accept(listenFd, (struct sockaddr *)&peer_addr, &peerLen);
    if (-1 == clientFd)
    {
        if (EAGAIN != errno && EWOULDBLOCK != errno)
        {
            perror("accept");
        }

        return (-1);
    }

    if (NULL != client)
    {
        *client = peer_addr;
    }

    return (clientFd);
}

int TCPConnect(const char* ip, uint16_t port)
{
    struct sockaddr_in server_address;
    int fd;

    if (SUCCESS != NetFillAddr(&server_address, ip, port))
    {
        return (-1);
    }

    fd = NetCreateSocket(SOCK_STREAM);

    if (-1 == fd)
    {
        return (-1);
    }

    if (-1 == connect(fd, (const struct sockaddr*)&server_address, sizeof(server_address)))
    {
        perror("connect");
        if (-1 == close(fd))
        {
            perror("close");
        }

        return (-1);
    }

    return fd;
}

ssize_t TCPSendMessage(int fd, const void* buf, size_t len)
{
    size_t total_sent = 0;
    ssize_t len_in_bytes = 0;
    const char *data = (const char *)buf;

    while (total_sent < len)
    {
        len_in_bytes = send(fd, data + total_sent, len - total_sent, MSG_NOSIGNAL);
        if (-1 == len_in_bytes)
        {
            if (EAGAIN != errno && EWOULDBLOCK != errno)
            {
                perror("send");
            }

            return (-1);
        }

        total_sent += len_in_bytes;
    }

    return (ssize_t)total_sent;
}

ssize_t TCPRecvMessage(int fd, void* buf, size_t len)
{
    size_t total_recv = 0;
    ssize_t len_in_bytes = 0;
    char *data = (char *)buf;

    while (total_recv < len)
    {
        len_in_bytes = recv(fd, data + total_recv, len - total_recv, 0);
        if (-1 == len_in_bytes)
        {
            if (EAGAIN != errno && EWOULDBLOCK != errno)
            {
                perror("recv");
            }

            return (-1);
        }

        if (0 == len_in_bytes)  /* peer closed the connection */
        {
            break;
        }

        total_recv += len_in_bytes;
    }

    return (ssize_t)total_recv;
}
