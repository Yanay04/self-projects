/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: UDP API for connectionless messaging: send one datagram to an
 * address and receive one datagram together with the address of its sender.
 *****************************/

#ifndef __UDP_H__
#define __UDP_H__

#include <sys/types.h>  /* ssize_t, size_t */
#include <netinet/in.h> /* struct sockaddr_in */

/*
   Description: Sends one datagram of len bytes from buf to the address dest.
   Return: The number of bytes sent, or -1 on failure.
   Complexity:  O(n) | O(1)
                N - number of bytes to send (len).
   Args: fd   - a UDP socket created by NetCreateSocket.
         buf  - the data to send.
         len  - number of bytes to send.
         dest - the destination address, must not be NULL.
   Special cases: UDP is connectionless: the send succeeds even if nobody
                  is listening, and delivery is not guaranteed.
                  Sending to a broadcast address fails (-1) unless
                  SO_BROADCAST is enabled on the socket.
                  A datagram larger than the UDP maximum fails (-1).
                  On a non-blocking fd it returns -1 with errno EAGAIN
                  (or EWOULDBLOCK) when nothing can be done now, and prints
                  nothing in that case.
*/
ssize_t UDPSendMessage(int fd, const void *buf, size_t len, const struct sockaddr_in* dest);

/*
   Description: Receives one datagram into buf, and optionally returns the
                address of the sender.
   Return: The number of bytes received, or -1 on failure.
           0 is a valid result (an empty datagram), not a closed connection.
   Complexity:  O(n) | O(1)
                N - number of bytes received (at most len).
   Args: fd   - a UDP socket bound to a port (see NetOpenBoundSocket),
                or a socket that already sent a message.
         buf  - the destination buffer.
         len  - the size of buf.
         from - output parameter for the sender's address, or NULL.
   Special cases: Blocks until a datagram arrives.
                  If the datagram is larger than len, the excess bytes are
                  discarded.
                  The data is not NULL-terminated.
                  On a non-blocking fd it returns -1 with errno EAGAIN
                  (or EWOULDBLOCK) when nothing can be done now, and prints
                  nothing in that case.
*/
ssize_t UDPRecvMessage(int fd, void *buf, size_t len, struct sockaddr_in* from);

#endif /* __UDP_H__ */
