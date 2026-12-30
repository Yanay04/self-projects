/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/
#include <assert.h> /* assert */
#include <stdio.h>  /* printf */
#include <stdlib.h> /* malloc, free */

#include "avl.h" /* avl API */

#define GREEN "\033[0;32m"
#define RED "\033[0;31m"
#define RESET "\033[0m"

#define TRUE 1
#define FALSE 0

/*
 * Height convention:
 * Internal implementation: NULL = -1, leaf = 0.
 * Public AVLHeight for an empty tree is expected to return 0.
 */

static size_t g_total_tests = 0;
static size_t g_passed_tests = 0;

typedef struct traversal_test
{
    int values[20];
    size_t index;
} traversal_test_t;

/***************** Helpers *****************/

void RunTest(const char* test_name, int result);
static void PrintTestSummary(void);
static int CompareInt(const void* key1, const void* key2, void* param);

/***************** Multi Helpers *****************/

static int CollectValues(void* value, void* param);
static int IsMatchInt(const void* value, const void* param);
static int ListContainsKey(const dll_t* list, const int* key);

/***************** Tests *****************/

static void TestCreate(void);
static void TestInsert(void);
static void TestInsertExisting(void);
static void TestFind(void);
static void TestSize(void);
static void TestHeight(void);
static void TestIsEmpty(void);

static void TestLLRotation(void);
static void TestRRRotation(void);
static void TestLRRotation(void);
static void TestRLRotation(void);

static void TestRemoveLeaf(void);
static void TestRemoveOneChild(void);
static void TestRemoveTwoChildren(void);
static void TestRemoveMissing(void);

static void TestForEach(void);

/***************** Multi Test *****************/

static void TestMultiFind(void);
static void TestMultiFindNoMatch(void);
static void TestMultiRemove(void);
static void TestMultiRemoveNoMatch(void);
static void TestMultiFunctionsEmptyTree(void);

/***************** Main *****************/

int main(void)
{
    TestCreate();
    TestInsert();
    TestInsertExisting();
    TestFind();
    TestSize();
    TestHeight();
    TestIsEmpty();

    TestLLRotation();
    TestRRRotation();
    TestLRRotation();
    TestRLRotation();

    TestRemoveLeaf();
    TestRemoveOneChild();
    TestRemoveTwoChildren();
    TestRemoveMissing();

    TestForEach();

    TestMultiFind();
    TestMultiFindNoMatch();
    TestMultiRemove();
    TestMultiRemoveNoMatch();
    TestMultiFunctionsEmptyTree();

    PrintTestSummary();

    return (0);
}

/***************** Helpers *****************/

void RunTest(const char* test_name, int result)
{
    ++g_total_tests;

    if (TRUE == result)
    {
        ++g_passed_tests;

        printf("%-40s " GREEN "[PASS]" RESET "\n", test_name);
    }
    else
    {
        printf("%-40s " RED "[FAIL]" RESET "\n", test_name);
    }
}

static void PrintTestSummary(void)
{
    size_t failed_tests = g_total_tests - g_passed_tests;

    printf("\n");
    printf("============================================\n");
    printf("               TEST SUMMARY\n");
    printf("============================================\n");

    printf("Total tests : %lu\n", (unsigned long) g_total_tests);

    printf("Passed      : " GREEN "%lu" RESET "\n", (unsigned long) g_passed_tests);

    if (0 == failed_tests)
    {
        printf("Failed      : " GREEN "%lu" RESET "\n", (unsigned long) failed_tests);

        printf("\n" GREEN "ALL TESTS PASSED" RESET "\n");
    }
    else
    {
        printf("Failed      : " RED "%lu" RESET "\n", (unsigned long) failed_tests);

        printf("\n" RED "SOME TESTS FAILED" RESET "\n");
    }

    printf("============================================\n");
}

static int CompareInt(const void* key1, const void* key2, void* param)
{
    (void) param;

    if (*(int*) key1 < *(int*) key2)
    {
        return (-1);
    }

    if (*(int*) key1 > *(int*) key2)
    {
        return (1);
    }

    return (0);
}

static int CollectValues(void* value, void* param)
{
    traversal_test_t* result = param;

    result->values[result->index] = *(int*) value;
    ++result->index;

    return (SUCCESS);
}

static int IsMatchInt(const void* value, const void* param)
{
    return (*(const int*) value == *(const int*) param);
}

static int ListContainsKey(const dll_t* list, const int* key)
{
    dll_iterator_t runner = NULL;
    dll_iterator_t end = NULL;

    runner = DLLBegin(list);
    end = DLLEnd(list);

    while (FALSE == DLLIsSameIter(runner, end))
    {
        if (*(int*) DLLGetData(runner) == *key)
        {
            return (TRUE);
        }

        runner = DLLNext(runner);
    }

    return (FALSE);
}

/***********************************************
 * Test Functions
 ***********************************************/

static void TestCreate(void)
{
    avl_t* avl = NULL;
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    success &= (NULL != avl);
    success &= (TRUE == AVLIsEmpty(avl));
    success &= (0 == AVLSize(avl));
    success &= (0 == AVLHeight(avl));

    RunTest("TestCreate", success);

    AVLDestroy(avl);
}

static void TestInsert(void)
{
    avl_t* avl = NULL;
    int keys[] = {20, 10, 30};
    int values[] = {200, 100, 300};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    success &= (NULL != avl);
    success &= (SUCCESS == AVLInsert(avl, &keys[0], &values[0]));
    success &= (SUCCESS == AVLInsert(avl, &keys[1], &values[1]));
    success &= (SUCCESS == AVLInsert(avl, &keys[2], &values[2]));
    success &= (3 == AVLSize(avl));
    success &= (FALSE == AVLIsEmpty(avl));
    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (&values[2] == AVLFind(avl, &keys[2]));

    RunTest("TestInsert", success);

    AVLDestroy(avl);
}

static void TestInsertExisting(void)
{
    avl_t* avl = NULL;
    int key = 10;
    int value1 = 100;
    int value2 = 200;
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    success &= (SUCCESS == AVLInsert(avl, &key, &value1));
    success &= (EXIST == AVLInsert(avl, &key, &value2));
    success &= (1 == AVLSize(avl));
    success &= (&value1 == AVLFind(avl, &key));

    RunTest("TestInsertExisting", success);

    AVLDestroy(avl);
}

static void TestFind(void)
{
    avl_t* avl = NULL;
    int keys[] = {20, 10, 30};
    int values[] = {200, 100, 300};
    int missing_key = 50;
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    AVLInsert(avl, &keys[0], &values[0]);
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);

    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (&values[2] == AVLFind(avl, &keys[2]));
    success &= (NULL == AVLFind(avl, &missing_key));

    RunTest("TestFind", success);

    AVLDestroy(avl);
}

static void TestSize(void)
{
    avl_t* avl = NULL;
    int keys[] = {20, 10, 30, 5, 15};
    int values[] = {200, 100, 300, 50, 150};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);
    success &= (0 == AVLSize(avl));
    AVLInsert(avl, &keys[0], &values[0]);
    success &= (1 == AVLSize(avl));
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);
    success &= (3 == AVLSize(avl));
    AVLInsert(avl, &keys[3], &values[3]);
    AVLInsert(avl, &keys[4], &values[4]);
    success &= (5 == AVLSize(avl));

    RunTest("TestSize", success);

    AVLDestroy(avl);
}

static void TestHeight(void)
{
    avl_t* avl = NULL;
    int keys[] = {20, 10, 30, 5};
    int values[] = {200, 100, 300, 50};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);
    success &= (0 == AVLHeight(avl));
    AVLInsert(avl, &keys[0], &values[0]);
    success &= (0 == AVLHeight(avl));
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);
    success &= (1 == AVLHeight(avl));
    AVLInsert(avl, &keys[3], &values[3]);
    success &= (2 == AVLHeight(avl));
    RunTest("TestHeight", success);

    AVLDestroy(avl);
}

static void TestIsEmpty(void)
{
    avl_t* avl = NULL;
    int key = 10;
    int value = 100;
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);
    success &= (TRUE == AVLIsEmpty(avl));
    AVLInsert(avl, &key, &value);
    success &= (FALSE == AVLIsEmpty(avl));
    AVLRemove(avl, &key);
    success &= (TRUE == AVLIsEmpty(avl));
    RunTest("TestIsEmpty", success);

    AVLDestroy(avl);
}

static void TestLLRotation(void)
{
    avl_t* avl = NULL;
    int keys[] = {30, 20, 10};
    int values[] = {300, 200, 100};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    AVLInsert(avl, &keys[0], &values[0]);
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);

    success &= (1 == AVLHeight(avl));
    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (&values[2] == AVLFind(avl, &keys[2]));
    success &= (3 == AVLSize(avl));

    RunTest("TestLLRotation", success);

    AVLDestroy(avl);
}

static void TestRRRotation(void)
{
    avl_t* avl = NULL;
    int keys[] = {10, 20, 30};
    int values[] = {100, 200, 300};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    AVLInsert(avl, &keys[0], &values[0]);
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);

    success &= (1 == AVLHeight(avl));
    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (&values[2] == AVLFind(avl, &keys[2]));
    success &= (3 == AVLSize(avl));

    RunTest("TestRRRotation", success);

    AVLDestroy(avl);
}

static void TestLRRotation(void)
{
    avl_t* avl = NULL;
    int keys[] = {30, 10, 20};
    int values[] = {300, 100, 200};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    AVLInsert(avl, &keys[0], &values[0]);
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);

    success &= (1 == AVLHeight(avl));
    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (&values[2] == AVLFind(avl, &keys[2]));
    success &= (3 == AVLSize(avl));

    RunTest("TestLRRotation", success);

    AVLDestroy(avl);
}

static void TestRLRotation(void)
{
    avl_t* avl = NULL;
    int keys[] = {10, 30, 20};
    int values[] = {100, 300, 200};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    AVLInsert(avl, &keys[0], &values[0]);
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);

    success &= (1 == AVLHeight(avl));
    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (&values[2] == AVLFind(avl, &keys[2]));
    success &= (3 == AVLSize(avl));

    RunTest("TestRLRotation", success);

    AVLDestroy(avl);
}

static void TestRemoveLeaf(void)
{
    avl_t* avl = NULL;
    int keys[] = {20, 10, 30};
    int values[] = {200, 100, 300};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    AVLInsert(avl, &keys[0], &values[0]);
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);

    AVLRemove(avl, &keys[1]);

    success &= (NULL == AVLFind(avl, &keys[1]));
    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[2] == AVLFind(avl, &keys[2]));
    success &= (2 == AVLSize(avl));
    success &= (1 == AVLHeight(avl));

    RunTest("TestRemoveLeaf", success);

    AVLDestroy(avl);
}

static void TestRemoveOneChild(void)
{
    avl_t* avl = NULL;
    int keys[] = {20, 10, 30, 25};
    int values[] = {200, 100, 300, 250};
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    AVLInsert(avl, &keys[0], &values[0]);
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);
    AVLInsert(avl, &keys[3], &values[3]);

    AVLRemove(avl, &keys[2]);

    success &= (NULL == AVLFind(avl, &keys[2]));
    success &= (&values[3] == AVLFind(avl, &keys[3]));
    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (3 == AVLSize(avl));
    success &= (1 == AVLHeight(avl));

    RunTest("TestRemoveOneChild", success);

    AVLDestroy(avl);
}

static void TestRemoveTwoChildren(void)
{
    avl_t* avl = NULL;
    int keys[] = {50, 30, 70, 20, 40, 60, 80};
    int values[] = {500, 300, 700, 200, 400, 600, 800};
    int success = TRUE;
    size_t i = 0;

    avl = AVLCreate(CompareInt, NULL);

    for (i = 0; i < 7; ++i)
    {
        AVLInsert(avl, &keys[i], &values[i]);
    }

    AVLRemove(avl, &keys[0]);

    success &= (NULL == AVLFind(avl, &keys[0]));
    success &= (6 == AVLSize(avl));

    for (i = 1; i < 7; ++i)
    {
        success &= (&values[i] == AVLFind(avl, &keys[i]));
    }

    RunTest("TestRemoveTwoChildren", success);

    AVLDestroy(avl);
}

static void TestRemoveMissing(void)
{
    avl_t* avl = NULL;
    int keys[] = {20, 10, 30};
    int values[] = {200, 100, 300};
    int missing_key = 100;
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    AVLInsert(avl, &keys[0], &values[0]);
    AVLInsert(avl, &keys[1], &values[1]);
    AVLInsert(avl, &keys[2], &values[2]);

    AVLRemove(avl, &missing_key);

    success &= (3 == AVLSize(avl));
    success &= (&values[0] == AVLFind(avl, &keys[0]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (&values[2] == AVLFind(avl, &keys[2]));

    RunTest("TestRemoveMissing", success);

    AVLDestroy(avl);
}

static void TestForEach(void)
{
    avl_t* avl = NULL;
    traversal_test_t result = {{0}, 0};

    int keys[] = {4, 2, 6, 1, 3, 5, 7};
    int values[] = {4, 2, 6, 1, 3, 5, 7};

    int expected_pre[] = {4, 2, 1, 3, 6, 5, 7};
    int expected_in[] = {1, 2, 3, 4, 5, 6, 7};
    int expected_post[] = {1, 3, 2, 5, 7, 6, 4};

    size_t i = 0;
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);

    for (i = 0; i < 7; ++i)
    {
        AVLInsert(avl, &keys[i], &values[i]);
    }

    result.index = 0;
    success &= (SUCCESS == AVLForEach(avl, CollectValues, &result, PRE_ORDER));
    success &= (7 == result.index);
    for (i = 0; i < 7; ++i)
    {
        success &= (expected_pre[i] == result.values[i]);
    }

    result.index = 0;
    success &= (SUCCESS == AVLForEach(avl, CollectValues, &result, IN_ORDER));
    success &= (7 == result.index);
    for (i = 0; i < 7; ++i)
    {
        success &= (expected_in[i] == result.values[i]);
    }

    result.index = 0;
    success &= (SUCCESS == AVLForEach(avl, CollectValues, &result, POST_ORDER));
    success &= (7 == result.index);
    for (i = 0; i < 7; ++i)
    {
        success &= (expected_post[i] == result.values[i]);
    }

    RunTest("TestForEach", success);

    AVLDestroy(avl);
}

/***************** Multi Test *****************/

static void TestMultiFind(void)
{
    avl_t* avl = NULL;
    dll_t* dest_list = NULL;

    int keys[] = {10, 20, 30, 40, 50, 60, 70};
    int values[] = {100, 200, 100, 300, 100, 200, 100};
    int target = 100;

    int success = TRUE;
    size_t i = 0;

    avl = AVLCreate(CompareInt, NULL);
    dest_list = DLLCreate();

    for (i = 0; i < 7; ++i)
    {
        AVLInsert(avl, &keys[i], &values[i]);
    }

    success &= (SUCCESS == AVLMultiFind(avl, IsMatchInt, &target, dest_list));
    success &= (4 == DLLSize(dest_list));
    success &= (TRUE == ListContainsKey(dest_list, &keys[0]));
    success &= (TRUE == ListContainsKey(dest_list, &keys[2]));
    success &= (TRUE == ListContainsKey(dest_list, &keys[4]));
    success &= (TRUE == ListContainsKey(dest_list, &keys[6]));
    success &= (FALSE == ListContainsKey(dest_list, &keys[1]));
    success &= (FALSE == ListContainsKey(dest_list, &keys[3]));
    success &= (FALSE == ListContainsKey(dest_list, &keys[5]));
    success &= (7 == AVLSize(avl));

    RunTest("TestMultiFind", success);

    DLLDestroy(dest_list);
    AVLDestroy(avl);
}

static void TestMultiFindNoMatch(void)
{
    avl_t* avl = NULL;
    dll_t* dest_list = NULL;

    int keys[] = {10, 20, 30, 40};
    int values[] = {100, 200, 300, 400};
    int target = 999;

    int success = TRUE;
    size_t i = 0;

    avl = AVLCreate(CompareInt, NULL);
    dest_list = DLLCreate();

    for (i = 0; i < 4; ++i)
    {
        AVLInsert(avl, &keys[i], &values[i]);
    }

    success &= (SUCCESS == AVLMultiFind(avl, IsMatchInt, &target, dest_list));
    success &= (TRUE == DLLIsEmpty(dest_list));
    success &= (4 == AVLSize(avl));

    RunTest("TestMultiFindNoMatch", success);

    DLLDestroy(dest_list);
    AVLDestroy(avl);
}

static void TestMultiRemove(void)
{
    avl_t* avl = NULL;

    int keys[] = {10, 20, 30, 40, 50, 60, 70};
    int values[] = {100, 200, 100, 300, 100, 200, 100};
    int target = 100;

    int success = TRUE;
    size_t i = 0;

    avl = AVLCreate(CompareInt, NULL);

    for (i = 0; i < 7; ++i)
    {
        AVLInsert(avl, &keys[i], &values[i]);
    }

    success &= (SUCCESS == AVLMultiRemove(avl, IsMatchInt, &target));
    success &= (3 == AVLSize(avl));
    success &= (NULL == AVLFind(avl, &keys[0]));
    success &= (NULL == AVLFind(avl, &keys[2]));
    success &= (NULL == AVLFind(avl, &keys[4]));
    success &= (NULL == AVLFind(avl, &keys[6]));
    success &= (&values[1] == AVLFind(avl, &keys[1]));
    success &= (&values[3] == AVLFind(avl, &keys[3]));
    success &= (&values[5] == AVLFind(avl, &keys[5]));

    RunTest("TestMultiRemove", success);

    AVLDestroy(avl);
}

static void TestMultiRemoveNoMatch(void)
{
    avl_t* avl = NULL;

    int keys[] = {10, 20, 30, 40};
    int values[] = {100, 200, 300, 400};
    int target = 999;

    int success = TRUE;
    size_t i = 0;

    avl = AVLCreate(CompareInt, NULL);

    for (i = 0; i < 4; ++i)
    {
        AVLInsert(avl, &keys[i], &values[i]);
    }

    success &= (SUCCESS == AVLMultiRemove(avl, IsMatchInt, &target));
    success &= (4 == AVLSize(avl));

    for (i = 0; i < 4; ++i)
    {
        success &= (&values[i] == AVLFind(avl, &keys[i]));
    }

    RunTest("TestMultiRemoveNoMatch", success);

    AVLDestroy(avl);
}

static void TestMultiFunctionsEmptyTree(void)
{
    avl_t* avl = NULL;
    dll_t* dest_list = NULL;
    int target = 100;
    int success = TRUE;

    avl = AVLCreate(CompareInt, NULL);
    dest_list = DLLCreate();

    success &= (SUCCESS == AVLMultiFind(avl, IsMatchInt, &target, dest_list));
    success &= (TRUE == DLLIsEmpty(dest_list));
    success &= (SUCCESS == AVLMultiRemove(avl, IsMatchInt, &target));
    success &= (TRUE == AVLIsEmpty(avl));
    success &= (0 == AVLSize(avl));

    RunTest("TestMultiFunctionsEmptyTree", success);

    DLLDestroy(dest_list);
    AVLDestroy(avl);
}