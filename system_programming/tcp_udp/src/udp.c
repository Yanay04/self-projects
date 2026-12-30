/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdio.h>      /* perror(), NULL */
#include <sys/socket.h> /* sendto(), recvfrom(), socklen_t, struct sockaddr */
#include <errno.h>      /* errno, EAGAIN */

#include "udp.h"        /* UDP API */

ssize_t UDPSendMessage(int fd, const void* buf, size_t len, const struct sockaddr_in* dest)
{
    ssize_t msg_len_in_bytes = 0;

    msg_len_in_bytes = sendto(fd, buf, len, 0, (const struct sockaddr*)dest, sizeof(*dest));
    if (-1 == msg_len_in_bytes)
    {
        if (EAGAIN != errno && EWOULDBLOCK != errno)
        {
            perror("sendto");
        }

        return (-1);
    }

    return (msg_len_in_bytes);
}

ssize_t UDPRecvMessage(int fd, void* buf, size_t len, struct sockaddr_in* from)
{
    ssize_t msg_recv_in_bytes = 0;
    socklen_t size_in_bytes = sizeof(*from);

    if (NULL == from)
    {
        msg_recv_in_bytes = recvfrom(fd, buf, len, 0, NULL, NULL);
    }
    else
    {
        msg_recv_in_bytes = recvfrom(fd, buf, len, 0, (struct sockaddr*)from, &size_in_bytes);
    }

    if (-1 == msg_recv_in_bytes)
    {
        if (EAGAIN != errno && EWOULDBLOCK != errno)
        {
            perror("recvfrom");
        }

        return (-1);
    }

    return (msg_recv_in_bytes);
}
