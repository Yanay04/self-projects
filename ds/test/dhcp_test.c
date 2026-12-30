/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/
#include <stdio.h>  /* printf */
#include <string.h> /* memcmp */

#include "dhcp.h" /* DHCP API */

#define SUCCESS (0)
#define FAILURE (1)

#define TRUE (1)
#define FALSE (0)

#define DHCP_IP_SIZE (4) 

#define GREEN "\033[0;32m"
#define RED "\033[0;31m"
#define RESET "\033[0m"

#define PREFIX_LENGTH (24)
#define EXPECTED_INITIAL_FREE (253)

/***************** Test Functions *****************/

static int TestCreateAndCount(void);
static int TestAllocateRequestedIP(void);
static int TestAllocateNextGreaterIP(void);
static int TestAllocateWithoutPreference(void);
static int TestReservedIPs(void);
static int TestInvalidNetwork(void);
static int TestFreeIP(void);
static int TestAllocateAllIPs(void);
static int TestAllocate16BitSubnet(void);
static int TestAllocate8BitSubnet(void);
static int TestDoubleFree(void);
static int TestIpToString(void);
static int TestUnnormalizedNetworkAddress(void);

static int IsSameIP(const unsigned char ip1[DHCP_IP_SIZE], const unsigned char ip2[DHCP_IP_SIZE]);

static void PrintTestResult(const char* test_name, int status);

/***************** Main *****************/

int main(void)
{
    int status = SUCCESS;
    int test_status = SUCCESS;

    test_status = TestCreateAndCount();
    PrintTestResult("TestCreateAndCount", test_status);
    status += test_status;

    test_status = TestAllocateRequestedIP();
    PrintTestResult("TestAllocateRequestedIP", test_status);
    status += test_status;

    test_status = TestAllocateNextGreaterIP();
    PrintTestResult("TestAllocateNextGreaterIP", test_status);
    status += test_status;

    test_status = TestAllocateWithoutPreference();
    PrintTestResult("TestAllocateWithoutPreference", test_status);
    status += test_status;

    test_status = TestReservedIPs();
    PrintTestResult("TestReservedIPs", test_status);
    status += test_status;

    test_status = TestInvalidNetwork();
    PrintTestResult("TestInvalidNetwork", test_status);
    status += test_status;

    test_status = TestFreeIP();
    PrintTestResult("TestFreeIP", test_status);
    status += test_status;

    test_status = TestAllocateAllIPs();
    PrintTestResult("TestAllocateAllIPs", test_status);
    status += test_status;

    test_status = TestAllocate16BitSubnet();
    PrintTestResult("TestAllocate16BitSubnet", test_status);
    status += test_status;

    test_status = TestAllocate8BitSubnet();
    PrintTestResult("TestAllocate8BitSubnet", test_status);
    status += test_status;

    test_status = TestDoubleFree();
    PrintTestResult("TestDoubleFree", test_status);
    status += test_status;

    test_status = TestIpToString();
    PrintTestResult("TestIptoString", test_status);
    status += test_status;

    test_status = TestUnnormalizedNetworkAddress();
    PrintTestResult("TestNormalization", test_status);
    status += test_status;

    printf("\n");

    if (SUCCESS == status)
    {
        printf(GREEN "All DHCP tests passed successfully\n" RESET);
    }
    else
    {
        printf(RED "%d DHCP test(s) failed\n" RESET, status);
    }

    return (status);
}

/***************** Test Functions *****************/

static int TestCreateAndCount(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (EXPECTED_INITIAL_FREE != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestAllocateRequestedIP(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char requested_ip[DHCP_IP_SIZE] = {192, 168, 1, 10};
    unsigned char expected_ip[DHCP_IP_SIZE] = {192, 168, 1, 10};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, requested_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (TRUE != IsSameIP(dest_ip, expected_ip))
    {
        status = FAILURE;
    }

    if (EXPECTED_INITIAL_FREE - 1 != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestAllocateNextGreaterIP(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char requested_ip[DHCP_IP_SIZE] = {192, 168, 1, 10};
    unsigned char expected_ip[DHCP_IP_SIZE] = {192, 168, 1, 11};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, requested_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, requested_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (TRUE != IsSameIP(dest_ip, expected_ip))
    {
        status = FAILURE;
    }

    if (EXPECTED_INITIAL_FREE - 2 != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestAllocateWithoutPreference(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char expected_ip[DHCP_IP_SIZE] = {192, 168, 1, 1};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, NULL, dest_ip))
    {
        status = FAILURE;
    }

    if (TRUE != IsSameIP(dest_ip, expected_ip))
    {
        status = FAILURE;
    }

    if (EXPECTED_INITIAL_FREE - 1 != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestReservedIPs(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char network_ip[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char server_ip[DHCP_IP_SIZE] = {192, 168, 1, 254};
    unsigned char broadcast_ip[DHCP_IP_SIZE] = {192, 168, 1, 255};
    unsigned char expected_ip[DHCP_IP_SIZE] = {192, 168, 1, 1};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, network_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (TRUE != IsSameIP(dest_ip, expected_ip))
    {
        status = FAILURE;
    }

    if (DHCP_FAILURE != DHCPAllocateIP(dhcp, broadcast_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (DHCP_FAILURE != DHCPFreeIP(dhcp, network_ip))
    {
        status = FAILURE;
    }

    if (DHCP_FAILURE != DHCPFreeIP(dhcp, server_ip))
    {
        status = FAILURE;
    }

    if (DHCP_FAILURE != DHCPFreeIP(dhcp, broadcast_ip))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestInvalidNetwork(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char invalid_ip[DHCP_IP_SIZE] = {192, 168, 2, 10};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_FAILURE != DHCPAllocateIP(dhcp, invalid_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (DHCP_FAILURE != DHCPFreeIP(dhcp, invalid_ip))
    {
        status = FAILURE;
    }

    if (EXPECTED_INITIAL_FREE != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestFreeIP(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char requested_ip[DHCP_IP_SIZE] = {192, 168, 1, 50};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, requested_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (EXPECTED_INITIAL_FREE - 1 != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    if (DHCP_SUCCESS != DHCPFreeIP(dhcp, dest_ip))
    {
        status = FAILURE;
    }

    if (EXPECTED_INITIAL_FREE != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    if (DHCP_DOUBLE_FREE != DHCPFreeIP(dhcp, dest_ip))
    {
        status = FAILURE;
    }

    if (EXPECTED_INITIAL_FREE != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestAllocateAllIPs(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    size_t i = 0;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    for (i = 0; i < EXPECTED_INITIAL_FREE; ++i)
    {
        if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, NULL, dest_ip))
        {
            status = FAILURE;
            break;
        }
    }

    if (0 != DHCPCountFree(dhcp))
    {
        status = FAILURE;
    }

    if (DHCP_FAILURE != DHCPAllocateIP(dhcp, NULL, dest_ip))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestAllocate16BitSubnet(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 0, 0};

    unsigned char requested_ip[DHCP_IP_SIZE] = {192, 168, 100, 200};
    unsigned char expected_ip[DHCP_IP_SIZE] = {192, 168, 100, 200};

    unsigned char dest_ip[DHCP_IP_SIZE] = {0};

    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(16, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, requested_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (0 != memcmp(dest_ip, expected_ip, DHCP_IP_SIZE))
    {
        status = FAILURE;
    }

    if (DHCP_SUCCESS != DHCPFreeIP(dhcp, requested_ip))
    {
        status = FAILURE;
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, requested_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (0 != memcmp(dest_ip, expected_ip, DHCP_IP_SIZE))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);

    return (status);
}

static int TestAllocate8BitSubnet(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {10, 0, 0, 0};
    unsigned char requested_ip[DHCP_IP_SIZE] = {10, 100, 200, 250};
    unsigned char expected_ip[DHCP_IP_SIZE] = {10, 100, 200, 250};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(8, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, requested_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (!IsSameIP(dest_ip, expected_ip))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestDoubleFree(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {192, 168, 1, 0};
    unsigned char requested_ip[DHCP_IP_SIZE] = {192, 168, 1, 50};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(PREFIX_LENGTH, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, requested_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (DHCP_SUCCESS != DHCPFreeIP(dhcp, dest_ip))
    {
        status = FAILURE;
    }

    if (DHCP_DOUBLE_FREE != DHCPFreeIP(dhcp, dest_ip))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

static int TestIpToString(void)
{
    unsigned char ip[DHCP_IP_SIZE] = {192, 168, 1, 50};
    char string[16] = {0};
    int status = SUCCESS;

    DHCPIpToString(ip, string);

    printf("IP String: %s\n", string);

    if (0 != strcmp(string, "192.168.1.50"))
    {
        status = FAILURE;
    }

    return (status);
}

static int TestUnnormalizedNetworkAddress(void)
{
    unsigned char net_id[DHCP_IP_SIZE] = {10, 0, 0, 5};
    unsigned char normalized_ip[DHCP_IP_SIZE] = {10, 0, 0, 0};
    unsigned char dest_ip[DHCP_IP_SIZE] = {0};
    dhcp_t* dhcp = NULL;
    int status = SUCCESS;

    dhcp = DHCPCreate(28, net_id);
    if (NULL == dhcp)
    {
        return (FAILURE);
    }

    if (DHCP_SUCCESS != DHCPAllocateIP(dhcp, normalized_ip, dest_ip))
    {
        status = FAILURE;
    }

    if (TRUE == IsSameIP(dest_ip, normalized_ip))
    {
        status = FAILURE;
    }

    DHCPDestroy(dhcp);
    dhcp = NULL;

    return (status);
}

/***************** Test Helpers *****************/

static int IsSameIP(const unsigned char ip1[DHCP_IP_SIZE], const unsigned char ip2[DHCP_IP_SIZE])
{
    return (0 == memcmp(ip1, ip2, DHCP_IP_SIZE));
}

static void PrintTestResult(const char* test_name, int status)
{
    if (SUCCESS == status)
    {
        printf(GREEN "[PASS] " RESET "%s\n", test_name);
    }
    else
    {
        printf(RED "[FAIL] " RESET "%s\n", test_name);
    }
}
