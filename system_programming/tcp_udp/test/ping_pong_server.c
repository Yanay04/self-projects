/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h>     /* atoi() */
#include <string.h>     /* strlen(), strcmp(), strcspn() */
#include <stdio.h>      /* printf(), perror() */
#include <unistd.h>     /* read(), STDIN_FILENO */
#include <errno.h>      /* errno, EAGAIN, EWOULDBLOCK, EINTR */
#include <sys/socket.h> /* SOCK_DGRAM */
#include <sys/select.h> /* select(), fd_set, FD_ZERO(), FD_SET(), FD_CLR(), FD_ISSET(), FD_SETSIZE, struct timeval */

#include "net_utils.h"  /* NetOpenBoundSocket(), NetSetNonBlocking(), CloseSocket() */
#include "tcp.h"        /* TCPListen(), TCPAccept(), TCPSendMessage(), TCPRecvMessage() */
#include "udp.h"        /* UDPSendMessage(), UDPRecvMessage() */

#define SUCCESS (0)
#define FAIL (1)

#define BUFF_SIZE (128)
#define TIMEOUT_IN_SECONDS (7)

#define SERVER_RUNNING (1)
#define SERVER_STOPPED (0)

#define MAX(a, b) (((a) > (b)) ? (a) : (b))

typedef struct
{
    int udp_fd;
    int broadcast_fd;
    int listen_fd;
    fd_set master;      /* every fd the server watches */
    int max_fd;         /* highest fd in master */
    int is_running;     /* SERVER_STOPPED after "quit" */
} server_t;

static int ServerInit(server_t* server, uint16_t port);
static int  OpenUdpSocket(uint16_t port);
static int  RunEventLoop(server_t* server);
static void HandleDatagram(int fd, const char *label);
static void HandleStdin(server_t* server);
static void HandleNewClient(server_t* server);
static void HandleClient(server_t* server, int fd);

int main(int argc, char* argv[])
{
    uint16_t port = -1;
    server_t server = {0};
    int status = FAIL;

    if (2 != argc)
    {
        return (FAIL);
    }

    port = atoi(argv[1]);

    if (SUCCESS == ServerInit(&server, port))
    {
        status = RunEventLoop(&server);
    }

    if (0 <= server.udp_fd)
    {
        if (SUCCESS != CloseSocket(server.udp_fd))
        {
            status = FAIL;
        }
    }

    if (0 <= server.broadcast_fd)
    {
        if (SUCCESS != CloseSocket(server.broadcast_fd))
        {
            status = FAIL;
        }
    }

    if (0 <= server.listen_fd)
    {
        if (SUCCESS != CloseSocket(server.listen_fd))
        {
            status = FAIL;
        }
    }

    return (status);
}

/* ============= Helpers ============= */
static int ServerInit(server_t* server, uint16_t port)
{
    server->udp_fd = OpenUdpSocket(port);
    server->broadcast_fd = OpenUdpSocket(port + 1);
    server->listen_fd = TCPListen(port);
    server->is_running = SERVER_RUNNING;
    FD_ZERO(&server->master);

    if (-1 == server->udp_fd || -1 == server->broadcast_fd || -1 == server->listen_fd
        || SUCCESS != NetSetNonBlocking(server->listen_fd))
    {
        return (FAIL);
    }

    FD_SET(server->udp_fd, &server->master);
    FD_SET(server->broadcast_fd, &server->master);
    FD_SET(server->listen_fd, &server->master);
    FD_SET(STDIN_FILENO, &server->master);

    server->max_fd = MAX(server->broadcast_fd,MAX(server->udp_fd, server->listen_fd));

    return (SUCCESS);
}

static int OpenUdpSocket(uint16_t port)
{
    int socket_fd;

    socket_fd = NetOpenBoundSocket(SOCK_DGRAM, NULL, port);
    if (-1 == socket_fd)
    {
        return (-1);
    }

    if (SUCCESS != NetSetNonBlocking(socket_fd))
    {
        CloseSocket(socket_fd);
        return (-1);
    }

    return (socket_fd);
}

static int  RunEventLoop(server_t *server)
{
    fd_set ready;
    struct timeval timeout;
    int ready_count;
    int fd;

    while (SERVER_RUNNING == server->is_running)
    {
        ready = server->master;
        timeout.tv_sec = TIMEOUT_IN_SECONDS;
        timeout.tv_usec = 0;

        ready_count = select(server->max_fd + 1, &ready, NULL, NULL, &timeout);
        if (-1 == ready_count)
        {
            if (EINTR == errno)
            {
                continue;
            }

            perror("select");
            return (FAIL);
        }

        if (0 == ready_count)
        {
            printf("nothing happend for 7 seconds\n");
        }

        for (fd = 0; fd <= server->max_fd; ++fd)
        {
            if (0 == FD_ISSET(fd, &ready))
            {
                continue;
            }

            if (fd == server->udp_fd)
            {
                HandleDatagram(fd, "udp");
            }
            else if (fd == server->broadcast_fd)
            {
                HandleDatagram(fd, "broadcast");
            }
            else if (fd == server->listen_fd)
            {
                HandleNewClient(server);
            }
            else if (STDIN_FILENO == fd)
            {
                HandleStdin(server);
            }
            else
            {
                HandleClient(server, fd);
            }
        }
    }

    return SUCCESS;
}

static void HandleDatagram(int fd, const char *label)
{
    ssize_t bytes_read = 0;
    struct sockaddr_in from = {0};
    char buf[BUFF_SIZE];

    bytes_read = UDPRecvMessage(fd, buf, BUFF_SIZE - 1, &from);
    if (-1 == bytes_read)
    {
        return;
    }

    buf[bytes_read] = '\0';
    printf("%s: recieved '%s'\n", label, buf);

    if (0 == strcmp(buf, "ping"))
    {
        if (-1 != UDPSendMessage(fd, "pong", strlen("pong"), &from))
        {
            printf("%s: sent 'pong'\n", label);
        }
    }
}

static void HandleStdin(server_t *server)
{
    ssize_t bytes_read;
    char buf[BUFF_SIZE];

    bytes_read = read(STDIN_FILENO, buf, BUFF_SIZE - 1);
    if (-1 == bytes_read)
    {
        if (EAGAIN != errno)
        {
            perror("read");
        }
        return;
    }
    if (0 == bytes_read)
    {
        FD_CLR(STDIN_FILENO, &server->master);
        printf("stdin closed\n");
        return;
    }

    buf[bytes_read] = '\0';
    buf[strcspn(buf, "\n")] = '\0';

    if (0 == strcmp(buf, "ping"))
    {
        printf("pong\n");
    }
    else if (0 == strcmp(buf, "quit"))
    {
        printf("server closed...\n");
        server->is_running = SERVER_STOPPED;
    }
}

static void HandleNewClient(server_t *server)
{
    int client_fd = TCPAccept(server->listen_fd, NULL);
    if (-1 == client_fd)
    {
        return;
    }

    if (FD_SETSIZE <= client_fd || SUCCESS != NetSetNonBlocking(client_fd))
    {
        printf("refusing client (fd %d)\n", client_fd);
        CloseSocket(client_fd);
        return;
    }

    FD_SET(client_fd, &server->master);

    if (client_fd > server->max_fd)
    {
        server->max_fd = client_fd;
    }

    printf("TCP client connected (fd %d)\n", client_fd);
}

static void HandleClient(server_t *server, int fd)
{
    int is_dead = 0;
    ssize_t bytes_read = 0;
    char buf[BUFF_SIZE];

    bytes_read = TCPRecvMessage(fd, buf, strlen("ping"));
    if (-1 == bytes_read && (EAGAIN == errno || EWOULDBLOCK == errno))
    {
        return;
    }

    if (bytes_read != strlen("ping"))
    {
        is_dead = 1;
    }
    else
    {
        buf[bytes_read] = '\0';
        printf("TCP: received '%s' from fd %d\n", buf, fd);
        if (0 == strcmp(buf, "ping"))
        {
            if (-1 == TCPSendMessage(fd, "pong", strlen("pong")))
            {
                is_dead = 1;
            }
            else
            {
                printf("TCP: sent 'pong' to fd %d\n", fd);
            }
        }
    }

    if (1 == is_dead)
    {
        printf("TCP client fd %d disconnected\n", fd);
        FD_CLR(fd, &server->master);
        CloseSocket(fd);
    }

    return;
}
