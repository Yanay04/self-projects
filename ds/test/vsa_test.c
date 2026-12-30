/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stddef.h> /* size_t */
#include <stdio.h>  /* printf */

#include "vsa.h" /* vsa_t */

#define POOL_SIZE (1024)
#define SMALL_POOL_SIZE (64)

#define GREEN "\033[1;32m"
#define RED "\033[1;31m"
#define RESET "\033[0m"

static void PrintResult(const char* test_name, int condition);
static int TestInitAndLargest(void);
static int TestBasicAllocFree(void);
static int TestAllocTooMuch(void);
static int TestZeroAlloc(void);
static int TestMultipleAllocations(void);
static int TestReuseAfterFree(void);
static int TestFragmentationAndDefragmentation(void);
static int TestFreeNull(void);
static int TestSmallPool(void);

int main(void)
{
    int failed = 0;

    failed += TestInitAndLargest();
    failed += TestBasicAllocFree();
    failed += TestAllocTooMuch();
    failed += TestZeroAlloc();
    failed += TestMultipleAllocations();
    failed += TestReuseAfterFree();
    failed += TestFragmentationAndDefragmentation();
    failed += TestFreeNull();
    failed += TestSmallPool();

    if (0 == failed)
    {
        printf("\n%sALL TESTS PASSED%s\n\n", GREEN, RESET);
    }
    else
    {
        printf("\n%s%d TESTS FAILED%s\n\n", RED, failed, RESET);
    }

    return (failed);
}

static void PrintResult(const char* test_name, int condition)
{
    if (condition)
    {
        printf("%s[PASS]%s %s\n", GREEN, RESET, test_name);
    }
    else
    {
        printf("%s[FAIL]%s %s\n", RED, RESET, test_name);
    }
}

static int TestInitAndLargest(void)
{
    char pool[POOL_SIZE];
    vsa_t* vsa = NULL;
    size_t largest = 0;
    int failed = 0;

    vsa = VSAInit(pool, POOL_SIZE);
    largest = VSAGetLargestChunk(vsa);

    PrintResult("Init returns valid VSA", NULL != vsa);
    failed += (NULL == vsa);

    PrintResult("Largest chunk after init is bigger than 0", 0 < largest);
    failed += (0 == largest);

    PrintResult("Largest chunk after init is smaller than pool size", POOL_SIZE > largest);
    failed += (POOL_SIZE <= largest);

    return (failed);
}

static int TestBasicAllocFree(void)
{
    char pool[POOL_SIZE];
    vsa_t* vsa = NULL;
    void* block = NULL;
    size_t before = 0;
    size_t after_alloc = 0;
    size_t after_free = 0;
    int failed = 0;

    vsa = VSAInit(pool, POOL_SIZE);

    before = VSAGetLargestChunk(vsa);
    block = VSAAlloc(vsa, 32);
    after_alloc = VSAGetLargestChunk(vsa);

    PrintResult("Basic alloc returns valid pointer", NULL != block);
    failed += (NULL == block);

    PrintResult("Largest chunk decreases after alloc", before > after_alloc);
    failed += (before <= after_alloc);

    VSAFree(block);
    after_free = VSAGetLargestChunk(vsa);

    PrintResult("Largest chunk returns after free", before == after_free);
    failed += (before != after_free);

    return (failed);
}

static int TestAllocTooMuch(void)
{
    char pool[POOL_SIZE];
    vsa_t* vsa = NULL;
    void* block = NULL;
    int failed = 0;

    vsa = VSAInit(pool, POOL_SIZE);
    block = VSAAlloc(vsa, POOL_SIZE * 2);

    PrintResult("Alloc too much returns NULL", NULL == block);
    failed += (NULL != block);

    return (failed);
}

static int TestZeroAlloc(void)
{
    char pool[POOL_SIZE];
    vsa_t* vsa = NULL;
    void* block = NULL;
    int failed = 0;

    vsa = VSAInit(pool, POOL_SIZE);
    block = VSAAlloc(vsa, 0);

    PrintResult("Alloc zero returns NULL", NULL == block);
    failed += (NULL != block);

    return (failed);
}

static int TestMultipleAllocations(void)
{
    char pool[POOL_SIZE];
    vsa_t* vsa = NULL;
    void* block1 = NULL;
    void* block2 = NULL;
    void* block3 = NULL;
    int failed = 0;

    vsa = VSAInit(pool, POOL_SIZE);

    block1 = VSAAlloc(vsa, 16);
    block2 = VSAAlloc(vsa, 24);
    block3 = VSAAlloc(vsa, 40);

    PrintResult("Multiple alloc block1 valid", NULL != block1);
    failed += (NULL == block1);

    PrintResult("Multiple alloc block2 valid", NULL != block2);
    failed += (NULL == block2);

    PrintResult("Multiple alloc block3 valid", NULL != block3);
    failed += (NULL == block3);

    PrintResult("Multiple alloc different addresses",
                (block1 != block2) && (block2 != block3) && (block1 != block3));
    failed += !((block1 != block2) && (block2 != block3) && (block1 != block3));

    return (failed);
}

static int TestReuseAfterFree(void)
{
    char pool[POOL_SIZE];
    vsa_t* vsa = NULL;
    void* block1 = NULL;
    void* block2 = NULL;
    int failed = 0;

    vsa = VSAInit(pool, POOL_SIZE);

    block1 = VSAAlloc(vsa, 64);
    VSAFree(block1);

    block2 = VSAAlloc(vsa, 64);

    PrintResult("Allocator reuses freed block", block1 == block2);
    failed += (block1 != block2);

    return (failed);
}

static int TestFragmentationAndDefragmentation(void)
{
    char pool[POOL_SIZE];
    vsa_t* vsa = NULL;
    void* block1 = NULL;
    void* block2 = NULL;
    void* block3 = NULL;
    void* big_block = NULL;
    size_t before_big = 0;
    int failed = 0;

    vsa = VSAInit(pool, POOL_SIZE);

    block1 = VSAAlloc(vsa, 100);
    block2 = VSAAlloc(vsa, 100);
    block3 = VSAAlloc(vsa, 100);

    VSAFree(block1);
    VSAFree(block2);

    before_big = VSAGetLargestChunk(vsa);
    big_block = VSAAlloc(vsa, 180);

    PrintResult("Defragment joins adjacent free blocks", NULL != big_block);
    failed += (NULL == big_block);

    PrintResult("Largest chunk before big alloc was enough after defrag", 180 <= before_big);
    failed += (180 > before_big);

    VSAFree(block3);
    VSAFree(big_block);

    PrintResult("Largest chunk after freeing all is restored", 900 <= VSAGetLargestChunk(vsa));
    failed += (900 > VSAGetLargestChunk(vsa));

    return (failed);
}

static int TestFreeNull(void)
{
    int failed = 0;

    VSAFree(NULL);

    PrintResult("Free NULL does not crash", 1);

    return (failed);
}

static int TestSmallPool(void)
{
    char pool[SMALL_POOL_SIZE];
    char tiny_pool[1];
    vsa_t* vsa1 = NULL;
    vsa_t* vsa2 = NULL;
    int failed = 0;

    vsa1 = VSAInit(pool, SMALL_POOL_SIZE);
    vsa2 = VSAInit(tiny_pool, sizeof(tiny_pool));

    PrintResult("Small valid pool init does not crash", NULL != vsa1);
    failed += (NULL == vsa1);

    PrintResult("Too small pool returns NULL", NULL == vsa2);
    failed += (NULL != vsa2);

    return (failed);
}