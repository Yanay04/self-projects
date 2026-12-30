/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: TCP API built on net_utils: listen, accept and connect, plus
 * send and receive helpers that transfer exactly the requested number of bytes.
 *****************************/

#ifndef __TCP_H__
#define __TCP_H__

#include <stdint.h>     /* uint16_t */
#include <sys/types.h>  /* ssize_t, size_t */
#include <netinet/in.h> /* struct sockaddr_in */

/*
   Description: Creates a TCP socket bound to every interface on the given
                port and puts it in listening state (backlog of 5).
   Return: The listening fd on success, -1 on failure.
   Complexity:  O(1) | O(1)
   Args: port - in host byte order.
   Special cases: The caller must close() the returned fd.
*/
int TCPListen(uint16_t port);

/*
   Description: Waits for a client to connect and accepts the connection.
   Return: A new fd connected to the client, or -1 on failure.
   Complexity:  O(1) | O(1)
   Args: listenFd - a listening fd returned by TCPListen.
         client   - output parameter for the client's address, or NULL.
   Special cases: Blocks until a client connects.
                  The caller must close() the returned fd.
                  listenFd stays open and can accept more clients.
                  On a non-blocking fd it returns -1 with errno EAGAIN
                  (or EWOULDBLOCK) when nothing can be done now, and prints
                  nothing in that case.
*/
int TCPAccept(int listenFd, struct sockaddr_in *client);

/*
   Description: Creates a TCP socket and connects it to the given server.
   Return: A connected fd on success, -1 on failure (no fd is leaked).
   Complexity:  O(1) | O(1)
   Args: ip   - server's dotted IPv4 address, must not be NULL.
         port - server's port, in host byte order.
   Special cases: Fails with "Connection refused" if no server is listening.
                  The caller must close() the returned fd.
*/
int TCPConnect(const char* ip, uint16_t port);

/*
   Description: Sends exactly len bytes from buf over a connected socket.
   Return: len on success (all the bytes were sent), -1 on failure.
   Complexity:  O(n) | O(1)
                N - number of bytes to send (len).
   Args: fd  - a connected fd.
         buf - the data to send.
         len - number of bytes to send.
   Special cases: Blocks until all the bytes are sent.
                  On failure, part of the bytes may already have been sent.
                  Sending to a closed connection returns -1 (no SIGPIPE).
                  On a non-blocking fd it returns -1 with errno EAGAIN
                  (or EWOULDBLOCK) when nothing can be done now, and prints
                  nothing in that case.
*/
ssize_t TCPSendMessage(int fd, const void* buf, size_t len);

/*
   Description: Receives exactly len bytes into buf from a connected socket.
   Return: len on success, fewer than len (possibly 0) if the peer closed
           the connection before len bytes arrived, -1 on failure.
   Complexity:  O(n) | O(1)
                N - number of bytes received (at most len).
   Args: fd  - a connected fd.
         buf - the destination buffer.
         len - the exact number of bytes to receive; buf must hold len bytes.
   Special cases: Blocks until len bytes arrive or the peer closes.
                  The caller must know the message length in advance,
                  otherwise the call waits for bytes that never arrive.
                  The data is not NULL-terminated.
                  On a non-blocking fd it returns -1 with errno EAGAIN
                  (or EWOULDBLOCK) when nothing can be done now, and prints
                  nothing in that case.
*/
ssize_t TCPRecvMessage(int fd, void* buf, size_t len);

#endif /* __TCP_H__ */
