/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdio.h>  /* printf */
#include <stdlib.h> /* malloc, free */

#include "fsa.h" /* FSA API */

static void PrintResult(const char* test_name, int condition);

static int TestInitAndCount(void);
static int TestAlloc(void);
static int TestFree(void);
static int TestAllocUntilFull(void);

static int TestFreeAndReuseSameBlock(void);
static int TestSmallBlockSize(void);
static int TestUnalignedLargeBlockSize(void);

int main(void) 
{
    int status = 0;

    status += TestInitAndCount();
    status += TestAlloc();
    status += TestFree();
    status += TestAllocUntilFull();

    status += TestFreeAndReuseSameBlock();
    status += TestSmallBlockSize();
    status += TestUnalignedLargeBlockSize();

    if (0 == status)
    {
        printf("\n\033[1;32mALL TESTS PASSED\033[0m\n\n");
    }
    else
    {
        printf("\n\033[1;31m%d TESTS Failed\033[0m\n\n", status);
    }

    return (status);
}

static void PrintResult(const char* test_name, int condition)
{
    if (1 == condition)
    {
        printf("\033[1;32m[PASS]\033[0m %s\n", test_name);
    }
    else
    {
        printf("\033[1;31m[FAIL]\033[0m %s\n", test_name);
    }
}

static int TestInitAndCount(void)
{
    fsa_t* fsa = NULL;
    void* pool = NULL;
    size_t pool_size = 0;
    int result = 0;

    pool_size = FSAGetSuggestSize(16, 5);
    pool = malloc(pool_size);

    if (NULL == pool)
    {
        PrintResult("TestInitAndCount", 0);

        return (1);
    }

    fsa = FSAInit(pool, 16, 5);

    result = (5 == FSANumFreeBlocks(fsa));

    PrintResult("TestInitAndCount", result);

    free(pool);
    pool = NULL;
    fsa = NULL;

    return (!result);
}

static int TestAlloc(void)
{
    fsa_t* fsa = NULL;
    void* pool = NULL;
    void* block = NULL;
    size_t pool_size = 0;
    int result = 0;

    pool_size = FSAGetSuggestSize(16, 5);
    pool = malloc(pool_size);

    if (NULL == pool)
    {
        PrintResult("TestAlloc", 0);

        return (1);
    }

    fsa = FSAInit(pool, 16, 5);

    block = FSAAlloc(fsa);

    result = (NULL != block);

    PrintResult("TestAlloc", result);

    free(pool);
    pool = NULL;
    fsa = NULL;
    block = NULL;

    return (!result);
}

static int TestFree(void)
{
    fsa_t* fsa = NULL;
    void* pool = NULL;
    void* block = NULL;
    size_t pool_size = 0;
    int result = 0;

    pool_size = FSAGetSuggestSize(16, 5);
    pool = malloc(pool_size);

    if (NULL == pool)
    {
        PrintResult("TestFree", 0);

        return (1);
    }

    fsa = FSAInit(pool, 16, 5);

    block = FSAAlloc(fsa);
    FSAFree(fsa, block);

    result = (5 == FSANumFreeBlocks(fsa));

    PrintResult("TestFree", result);

    free(pool);
    pool = NULL;
    fsa = NULL;
    block = NULL;

    return (!result);
}

static int TestAllocUntilFull(void)
{
    fsa_t* fsa = NULL;
    void* pool = NULL;
    void* block1 = NULL;
    void* block2 = NULL;
    void* block3 = NULL;
    void* block4 = NULL;
    size_t pool_size = 0;
    int result = 0;

    pool_size = FSAGetSuggestSize(16, 3);
    pool = malloc(pool_size);

    if (NULL == pool)
    {
        PrintResult("TestAllocUntilFull", 0);

        return (1);
    }

    fsa = FSAInit(pool, 16, 3);

    block1 = FSAAlloc(fsa);
    block2 = FSAAlloc(fsa);
    block3 = FSAAlloc(fsa);
    block4 = FSAAlloc(fsa);

    result = (NULL != block1) && (NULL != block2) && (NULL != block3) && (NULL == block4);

    PrintResult("TestAllocUntilFull", result);

    free(pool);
    pool = NULL;
    fsa = NULL;

    block1 = NULL;
    block2 = NULL;
    block3 = NULL;
    block4 = NULL;

    return (!result);
}

static int TestFreeAndReuseSameBlock(void)
{
    fsa_t* fsa = NULL;
    void* pool = NULL;
    void* block1 = NULL;
    void* block2 = NULL;
    void* block3 = NULL;
    size_t pool_size = 0;
    int result = 0;

    pool_size = FSAGetSuggestSize(16, 3);
    pool = malloc(pool_size);

    if (NULL == pool)
    {
        PrintResult("TestFreeAndReuseSameBlock", 0);

        return (1);
    }

    fsa = FSAInit(pool, 16, 3);

    block1 = FSAAlloc(fsa);
    block2 = FSAAlloc(fsa);

    FSAFree(fsa, block2);

    block3 = FSAAlloc(fsa);

    result = (block2 == block3) && (1 == FSANumFreeBlocks(fsa));

    PrintResult("TestFreeAndReuseSameBlock", result);

    FSAFree(fsa, block1);

    free(pool);
    pool = NULL;
    fsa = NULL;
    block1 = NULL;
    block2 = NULL;
    block3 = NULL;

    return (!result);
}

static int TestSmallBlockSize(void)
{
    fsa_t* fsa = NULL;
    void* pool = NULL;
    void* block1 = NULL;
    void* block2 = NULL;
    void* block3 = NULL;
    size_t pool_size = 0;
    int result = 0;

    pool_size = FSAGetSuggestSize(1, 2);
    pool = malloc(pool_size);

    if (NULL == pool)
    {
        PrintResult("TestSmallBlockSize", 0);

        return (1);
    }

    fsa = FSAInit(pool, 1, 2);

    block1 = FSAAlloc(fsa);
    block2 = FSAAlloc(fsa);
    block3 = FSAAlloc(fsa);

    result =
        (NULL != block1) && (NULL != block2) && (NULL == block3) && (0 == FSANumFreeBlocks(fsa));

    PrintResult("TestSmallBlockSize", result);

    free(pool);
    pool = NULL;
    fsa = NULL;
    block1 = NULL;
    block2 = NULL;
    block3 = NULL;

    return (!result);
}

static int TestUnalignedLargeBlockSize(void)
{
    fsa_t* fsa = NULL;
    void* pool = NULL;
    void* block1 = NULL;
    void* block2 = NULL;
    void* block3 = NULL;
    void* block4 = NULL;
    size_t pool_size = 0;
    int result = 0;

    pool_size = FSAGetSuggestSize(13, 3);
    pool = malloc(pool_size);

    if (NULL == pool)
    {
        PrintResult("TestUnalignedLargeBlockSize", 0);

        return (1);
    }

    fsa = FSAInit(pool, 13, 3);

    block1 = FSAAlloc(fsa);
    block2 = FSAAlloc(fsa);
    block3 = FSAAlloc(fsa);
    block4 = FSAAlloc(fsa);

    result = (NULL != block1) && (NULL != block2) && (NULL != block3) && (NULL == block4) &&
             (0 == FSANumFreeBlocks(fsa));

    PrintResult("TestUnalignedLargeBlockSize", result);

    free(pool);
    pool = NULL;
    fsa = NULL;
    block1 = NULL;
    block2 = NULL;
    block3 = NULL;
    block4 = NULL;

    return (!result);
}
