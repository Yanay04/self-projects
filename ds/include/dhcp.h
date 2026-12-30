/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description: dhcp API
 ***********************************************/

#ifndef DS_DHCP_H
#define DS_DHCP_H

#include <stddef.h> /* size_t */

typedef enum 
{
    DHCP_SUCCESS = 0,
    DHCP_FAILURE,
    DHCP_DOUBLE_FREE,
    
    NUM_OF_STATUS
}dhcp_status_t;

typedef struct dhcp dhcp_t;

/*
   Description: Creates DHCP
   
   Return: 
   DHCP reference, NULL on allocation failure
   
   Complexity: O(1) time | O(1) space

   Args:
   bits_in_subnet_mask - number of bits in subnet mask
   
   subnet_mask - representation of subnet mask itself
   
   total ips avalible are: 2^(bits_in_subnet_mask) - 2
   2 addresses are reserved
   0's in host is network address
   1's in host is broadcast
   
*/
dhcp_t* DHCPCreate(unsigned int bits_in_subnet_mask, const unsigned char net_id[4]);

/*
   Description: Destroys the DHCP structure and frees all allocated memory.

   Complexity: O(n) time | O(h) space
   n - number of allocated tries nodes
   h - height fo the trie

   Args: 
        dhcp - reference to the DHCP structure

   Special cases:
        - If dhcp is NULL, the function does nothing.
        - The trie is destroyed recursively before freeing the DHCP object.
*/
void DHCPDestroy(dhcp_t* dhcp);

/*
   Description: Allocates an IP address.
                If the requested IP is free, it is allocated.
                Otherwise, the next available IP is allocated.

   Return: DHCP_SUCCESS on success, DHCP_FAILURE on failure

   Complexity: O(log(n)) time | O(log(n)) space

   Args: 
        dhcp     - reference to the DHCP structure
        ip       - requested IP address. Can be NULL to allocate the first available IP
        dest_ip  - output buffer that will store the allocated IP

   Special cases:
        - If ip is NULL, the function allocates the first available IP in the subnet.
        - If ip is outside the DHCP subnet, the function returns failure.
        - Reserved IPs cannot be allocated.
        - dest_ip must point to a valid 4-byte buffer.
*/
dhcp_status_t DHCPAllocateIP(dhcp_t* dhcp, const unsigned char ip[4], unsigned char dest_ip[4]);

/*
   Description: Frees a previously allocated IP address.

   Return: DHCP_SUCCESS on success, DHCP_DOUBLE_FREE if the IP is already free,
           DHCP_FAILURE if the IP is invalid or cannot be freed

   Complexity: O(log(n)) time | O(1) space

   Args: 
        dhcp - reference to the DHCP structure
        ip   - IP address to be freed

   Special cases:
        - If ip is outside the DHCP subnet, the function returns failure.
        - Reserved IPs cannot be freed.
        - Freeing an IP that was not allocated returns DHCP_DOUBLE_FREE.
*/
dhcp_status_t DHCPFreeIP(dhcp_t* dhcp, const unsigned char ip[4]);

/*
   Description: Counts how many IP addresses are currently free in the subnet.

   Return: The number of free IP addresses

   Complexity: O(n) time | O(1) space

   Args: 
        dhcp - constant reference to the DHCP structure

   Special cases:
        - Reserved IPs are not counted as free.
*/
size_t DHCPCountFree(const dhcp_t* dhcp);

/*
   Description: Converts a 4-byte IPv4 address into a dotted-decimal string.

   Complexity:  time | space
                O(1) | O(1)

   Args: 
        ip     - the IPv4 address as an array of 4 unsigned bytes
        string - output buffer that will receive the textual IP representation

   Special cases:
        - The caller must provide a buffer large enough for "255.255.255.255" plus '\0'
        - The function does not allocate memory
*/
void DHCPIpToString(const unsigned char ip[4], char* string);

#endif /* DS_DHCP_H */
