/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <stdlib.h> /* memory allocation */
#include <assert.h> /* assertion checking */ 
#include <string.h> /* memcpy */
#include <stdio.h> /* sprintf */

#include "dhcp.h" /* dhcp API */

#define CHILD_NUM (2)
#define DHCP_IP_SIZE (4) 
#define LEFT_CHILD (0)
#define RIGHT_CHILD (1)
#define FALSE (0)
#define TRUE (1)

typedef struct trie_node trie_node_t;

struct trie_node
{
    trie_node_t* child[CHILD_NUM];
    int is_full;
};

struct dhcp
{
    trie_node_t* root;
    unsigned char net_id[DHCP_IP_SIZE];
    unsigned int bits_in_subnet_mask;
};

/* ========== Helpers Declarations ============== */
static trie_node_t* CreateNode(void);
static void DestroyTrie(trie_node_t* trie);

static dhcp_status_t AllocateRec(trie_node_t* node, const unsigned char ip[DHCP_IP_SIZE],unsigned char dest_ip[DHCP_IP_SIZE],size_t bit_index , size_t height);
static dhcp_status_t FreeIPRec(trie_node_t* node, const unsigned char ip[], size_t height, size_t max_height);
static size_t CountFreeRec(const trie_node_t* node, size_t height, size_t max_height);

static void UpdateIsFull(trie_node_t* node);

static int GetBit(const unsigned char ip[], size_t bit_index);
static void SetBit(unsigned char ip[], size_t bit_index, int value);

static dhcp_status_t ReserveAddresses(dhcp_t* dhcp);
static int IsSameNetwork(const dhcp_t* dhcp, const unsigned char ip[DHCP_IP_SIZE]);
static int IsReservedIP(const dhcp_t* dhcp, const unsigned char ip[DHCP_IP_SIZE]);
static void NormalizeNetID(unsigned char net_id[DHCP_IP_SIZE], unsigned int bits_in_subnet_mask);

/* ============= API Functions ================ */
dhcp_t* DHCPCreate(unsigned int bits_in_subnet_mask, const unsigned char net_id[DHCP_IP_SIZE])
{
    dhcp_t* dhcp = NULL;

    assert(0 < bits_in_subnet_mask && 32 > bits_in_subnet_mask);
    assert(NULL != net_id);

    dhcp = (dhcp_t*)malloc(sizeof(*dhcp));
    if (NULL == dhcp) 
    {
        return (NULL);
    }

    dhcp->root = CreateNode();
    if (NULL == dhcp->root)
    {
        free(dhcp);
        dhcp = NULL;

        return (NULL);
    }

    memcpy(dhcp->net_id, net_id, DHCP_IP_SIZE);
    dhcp->bits_in_subnet_mask = bits_in_subnet_mask;

    NormalizeNetID(dhcp->net_id, bits_in_subnet_mask);

    if (DHCP_SUCCESS != ReserveAddresses(dhcp)) 
    {
        DestroyTrie(dhcp->root);
        free(dhcp);
        dhcp = NULL;

        return (NULL);
    }

    return (dhcp);
}

void DHCPDestroy(dhcp_t* dhcp)
{
    if (NULL == dhcp) 
    {
        return;
    }

    DestroyTrie(dhcp->root);
    free(dhcp);
    dhcp = NULL;
}

dhcp_status_t DHCPAllocateIP(dhcp_t* dhcp, const unsigned char ip[DHCP_IP_SIZE], unsigned char dest_ip[DHCP_IP_SIZE])
{
    size_t host_bits = 0;

    assert(NULL != dhcp);
    assert(NULL != dest_ip);

    if (NULL != ip && FALSE == IsSameNetwork(dhcp, ip))
    {
        return (DHCP_FAILURE);
    }

    host_bits = (DHCP_IP_SIZE * 8) - dhcp->bits_in_subnet_mask;

    memcpy(dest_ip, dhcp->net_id, DHCP_IP_SIZE);

    return (AllocateRec(dhcp->root,  ip, dest_ip, dhcp->bits_in_subnet_mask, host_bits));
}

dhcp_status_t DHCPFreeIP(dhcp_t* dhcp, const unsigned char ip[DHCP_IP_SIZE])
{
    size_t host_bits = 0;

    assert(NULL != dhcp);
    assert(NULL != ip);

    if (FALSE == IsSameNetwork(dhcp, ip))
    {
        return (DHCP_FAILURE);
    }

    if (TRUE == IsReservedIP(dhcp, ip))
    {
        return (DHCP_FAILURE);
    }

    host_bits = (DHCP_IP_SIZE * 8) - dhcp->bits_in_subnet_mask;

    return (FreeIPRec(dhcp->root, ip, dhcp->bits_in_subnet_mask,
                       dhcp->bits_in_subnet_mask + host_bits));
}

size_t DHCPCountFree(const dhcp_t* dhcp)
{
    size_t host_bits = 0;

    assert(NULL != dhcp);
    assert(NULL != dhcp->root);

    host_bits = (DHCP_IP_SIZE * 8) - dhcp->bits_in_subnet_mask;

    return (CountFreeRec(dhcp->root, 0 , host_bits));
}

void DHCPIpToString(const unsigned char ip[DHCP_IP_SIZE], char* string)
{
    assert(NULL != ip);
    assert(NULL != string);

    sprintf(string, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
}

/* ============== Helpers ================*/
static trie_node_t* CreateNode(void)
{
    trie_node_t* node = (trie_node_t*)malloc(sizeof(*node));
    if (NULL == node) 
    {
        return (NULL);
    }

    node->child[LEFT_CHILD] = NULL;
    node->child[RIGHT_CHILD] = NULL;
    node->is_full = FALSE;

    return (node);
}

static void DestroyTrie(trie_node_t* trie)
{
    if (NULL == trie) 
    {
        return;
    }

    DestroyTrie(trie->child[LEFT_CHILD]);
    DestroyTrie(trie->child[RIGHT_CHILD]);

    free(trie);
    trie = NULL;
}

static dhcp_status_t AllocateRec(trie_node_t* node, const unsigned char ip[DHCP_IP_SIZE], unsigned char dest_ip[DHCP_IP_SIZE], size_t bit_index, size_t bits_left)
{
    int bit = 0;
    dhcp_status_t result = DHCP_FAILURE;

        if (TRUE == node->is_full)
    {
        return (DHCP_FAILURE);
    }

    if (0 == bits_left)
    {
        if (FALSE == node->is_full)
        {
            node->is_full = TRUE;
            return (DHCP_SUCCESS);
        }

        return (DHCP_FAILURE);
    }

    bit = (NULL != ip) ? GetBit(ip, bit_index) : LEFT_CHILD;

    if (NULL == node->child[bit])
    {
        node->child[bit] = CreateNode();
        if (NULL == node->child[bit])
        {
            return (DHCP_FAILURE);
        }
    }

    SetBit(dest_ip, bit_index, bit);

    result = AllocateRec(node->child[bit], ip, dest_ip, bit_index + 1, bits_left - 1);

    if (DHCP_SUCCESS == result)
    {
        UpdateIsFull(node);
        return (DHCP_SUCCESS);
    }

    if (0 == bit)
    {
        if (NULL == node->child[RIGHT_CHILD])
        {
            node->child[RIGHT_CHILD] = CreateNode();
            if (NULL == node->child[RIGHT_CHILD])
            {
                return (DHCP_FAILURE);
            }
        }

        SetBit(dest_ip, bit_index, 1);
        result = AllocateRec(node->child[RIGHT_CHILD], ip, dest_ip, bit_index + 1, bits_left - 1);

        if (DHCP_SUCCESS == result)
        {
            UpdateIsFull(node);
            return (DHCP_SUCCESS);
        }
    }

    return (result);
}

static dhcp_status_t FreeIPRec(trie_node_t* node, const unsigned char ip[], size_t height, size_t max_height)
{
    int bit = 0;
    dhcp_status_t result = DHCP_FAILURE;

     if (NULL == node)
    {
        return (DHCP_DOUBLE_FREE);
    }

    if (height == max_height)
    {
        if (FALSE == node->is_full)
        {
            return (DHCP_DOUBLE_FREE);  
        }
        node->is_full = FALSE;

        return (DHCP_SUCCESS);
    }

    bit = GetBit(ip, height);

    result = FreeIPRec(node->child[bit], ip, height + 1, max_height);

    if (DHCP_SUCCESS != result)
    {
        return (result);   
    }

    UpdateIsFull(node);

    return (DHCP_SUCCESS);
}

static void UpdateIsFull(trie_node_t* node)
{
    assert(NULL != node);

    if (NULL != node->child[LEFT_CHILD]  && TRUE == node->child[LEFT_CHILD]->is_full &&
        NULL != node->child[RIGHT_CHILD] && TRUE == node->child[RIGHT_CHILD]->is_full)
    {
        node->is_full = TRUE;
    }
    else 
    {
        node->is_full = FALSE;
    }
}

static size_t CountFreeRec(const trie_node_t* node, size_t height, size_t max_height)
{
     if (NULL == node)
    {
        return ((size_t)1 << (max_height - height));
    }

    if (TRUE == node->is_full)
    {
        return (0);
    }

    if (height == max_height)
    {
        return (1);
    }

    return (CountFreeRec(node->child[LEFT_CHILD], height + 1, max_height) +  CountFreeRec(node->child[RIGHT_CHILD], height + 1, max_height));
}

static int GetBit(const unsigned char ip[], size_t bit_index)
{
    unsigned char mask = 0;
    size_t byte_index = 0;
    size_t index_in_byte = 0;

    byte_index = bit_index / 8;
    index_in_byte = bit_index % 8;
    mask = (unsigned char)1 << (7 - index_in_byte);

    return ((ip[byte_index] & mask) != 0);
}

static void SetBit(unsigned char ip[], size_t bit_index, int value)
{
    unsigned char mask = 0;
    size_t byte_index = 0;
    size_t index_in_byte = 0;

    assert(NULL != ip);
    assert(bit_index < (DHCP_IP_SIZE * 8));

    byte_index = bit_index / 8;
    index_in_byte = bit_index % 8;
    mask = (unsigned char)1 << (7 - index_in_byte);

    if (0 != value) 
    {
        ip[byte_index] |= mask;
    }
    else 
    {
        ip[byte_index] &= ~mask;
    }
}

static int IsSameNetwork(const dhcp_t* dhcp, const unsigned char ip[DHCP_IP_SIZE])
{
    size_t i = 0;

    for (i = 0; i < dhcp->bits_in_subnet_mask; ++i)
    {
        if (GetBit(ip, i) != GetBit(dhcp->net_id, i))
        {
            return (FALSE);
        }
    }

    return (TRUE);
}

static void CreateNetworkAddress(const dhcp_t* dhcp, unsigned char ip[])
{
    memcpy(ip, dhcp->net_id, DHCP_IP_SIZE);
}

static void CreateBroadcastAddress(const dhcp_t* dhcp, unsigned char ip[])
{
    size_t i = 0;
    size_t host_bits = 0;

    assert(NULL != ip);

    host_bits = (DHCP_IP_SIZE * 8) - dhcp->bits_in_subnet_mask;

    memcpy(ip, dhcp->net_id, DHCP_IP_SIZE);

    for (i = 0; i < host_bits; i++) 
    {
        SetBit(ip, dhcp->bits_in_subnet_mask + i, 1);
    }
}

static void CreateGatewayAddress(const dhcp_t* dhcp, unsigned char ip[])
{
    size_t i = 0;
    size_t host_bits = (DHCP_IP_SIZE * 8) - dhcp->bits_in_subnet_mask;

    memcpy(ip, dhcp->net_id, DHCP_IP_SIZE);

    for (i = 0; i < host_bits; i++)
    {
        SetBit(ip, dhcp->bits_in_subnet_mask + i, 1); 
    }

    SetBit(ip, (DHCP_IP_SIZE * 8) - 1, 0);
}

static dhcp_status_t ReserveAddresses(dhcp_t* dhcp)
{
    unsigned char network_ip[DHCP_IP_SIZE] = {0};
    unsigned char broadcast_ip[DHCP_IP_SIZE] = {0};
    unsigned char gateway_ip[DHCP_IP_SIZE] = {0};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};

    CreateNetworkAddress(dhcp, network_ip);
    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, network_ip, dest_ip))
    {
        return (DHCP_FAILURE);
    }

    CreateBroadcastAddress(dhcp, broadcast_ip);

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, broadcast_ip, dest_ip)) 
    {
        return (DHCP_FAILURE);
    }

    CreateGatewayAddress(dhcp, gateway_ip);
    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, gateway_ip, dest_ip))
    {
        return (DHCP_FAILURE);
    }

    return (DHCP_SUCCESS);
}

static int IsReservedIP(const dhcp_t* dhcp, const unsigned char ip[DHCP_IP_SIZE])
{
    unsigned char broadcast_ip[DHCP_IP_SIZE] = {0};
    unsigned char gateway_ip[DHCP_IP_SIZE] = {0};

    CreateBroadcastAddress(dhcp, broadcast_ip);
    CreateGatewayAddress(dhcp, gateway_ip);

    if (0 == memcmp(ip, dhcp->net_id, DHCP_IP_SIZE) ||
        0 == memcmp(ip, gateway_ip, DHCP_IP_SIZE)   ||
        0 == memcmp(ip, broadcast_ip, DHCP_IP_SIZE))
    {
        return (TRUE);
    }

    return (FALSE);
}

static void NormalizeNetID(unsigned char net_id[DHCP_IP_SIZE], unsigned int bits_in_subnet_mask)
{
    size_t i = 0;
    size_t host_bits = (DHCP_IP_SIZE * 8) - bits_in_subnet_mask;

    for (i = 0; i < host_bits; i++)
    {
        SetBit(net_id, bits_in_subnet_mask + i, 0);
    }
}
