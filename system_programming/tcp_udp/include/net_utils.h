/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Protocol-independent helpers for AF_INET sockets: create a socket,
 * fill an address, bind, open a bound socket, set non-blocking mode and close.
 *****************************/

#ifndef __NET_UTILS_H__
#define __NET_UTILS_H__

#include <stdint.h>     /* uint16_t */
#include <netinet/in.h> /* struct sockaddr_in */

/*
   Description: Creates an AF_INET socket of the given type.
   Return: The new file descriptor on success, -1 on failure (perror is printed).
   Complexity:  O(1) | O(1)
   Args: type - SOCK_DGRAM for UDP, SOCK_STREAM for TCP.
   Special cases: The caller owns the returned fd and must close() it.
                  An unsupported type fails with -1.
*/
int NetCreateSocket(int type);

/*
   Description: Zeroes addr and fills it with AF_INET, the given IPv4 address
                and the given port (converted to network byte order).
   Return: 0 on success, 1 if ip is not a valid IPv4 address
           (a message is printed to stderr).
   Complexity:  O(1) | O(1)
   Args: addr - output parameter, must not be NULL.
         ip   - dotted IPv4 string such as "192.168.1.5", or NULL.
         port - in host byte order.
   Special cases: ip == NULL means INADDR_ANY (listen on every interface).
                  port == 0 lets the OS choose a free port at bind time.
                  "255.255.255.255" is valid (used for broadcast).
*/
int NetFillAddr(struct sockaddr_in *addr, const char *ip, uint16_t port);

/*
   Description: Binds fd to the local address addr.
   Return: 0 on success, 1 on failure (perror is printed).
   Complexity:  O(1) | O(1)
   Args: fd   - a valid socket created by NetCreateSocket.
         addr - the local address to bind to, filled by NetFillAddr.
   Special cases: Fails with "Address already in use" if another socket holds
                  the same address and port (unless both use SO_REUSEPORT).
                  fd is not closed on failure; the caller must close it.
*/
int NetBind(int fd, const struct sockaddr_in *addr);

/*
   Description: Creates a socket of the given type, enables SO_REUSEPORT and
                binds it to ip:port, in one call.
   Return: The bound file descriptor on success, -1 on failure
           (the socket is closed before returning).
   Complexity:  O(1) | O(1)
   Args: type - SOCK_DGRAM or SOCK_STREAM.
         ip   - local IPv4 string, or NULL for INADDR_ANY.
         port - local port, host byte order.
   Special cases: SO_REUSEPORT allows several sockets (also in different
                  processes of the same user) to bind the same port.
                  The caller must close() the returned fd.
                  For TCP the caller still has to call listen().
*/
int NetOpenBoundSocket(int type, const char *ip, uint16_t port);

/*
   Description: Puts a file descriptor into non-blocking mode.
   Return: 0 on success, 1 on failure (perror is printed).
   Complexity:  O(1) | O(1)
   Args: fd - any open file descriptor (socket, stdin...).
   Special cases: Other flags of the fd are preserved.
                  After this, read/recv/accept/send fail with EAGAIN
                  (or EWOULDBLOCK) instead of waiting.
*/
int NetSetNonBlocking(int fd);

/*
   Description: Closes a file descriptor (a socket, usually).
   Return: 0 on success, 1 on failure (perror is printed).
   Complexity:  O(1) | O(1)
   Args: socket_fd - an open file descriptor.
   Special cases: The fd must not be used after this call, also when it fails.
                  Closing an fd that is already closed fails (EBADF).
*/
int CloseSocket(int socket_fd);

#endif /* __NET_UTILS_H__ */
