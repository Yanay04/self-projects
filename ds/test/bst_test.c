/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <stdio.h> /* printf */

#include "bst.h" /* bst_t */

static void PrintResult(const char* test_name, int condition);
static int CompareInt(const void* data1, const void* data2, void* param);
static int AddToInt(void* data, void* param);

static int TestCreateAndEmpty(void);
static int TestInsertAndOrder(void);
static int TestFind(void);
static int TestRemove(void);
static int TestForEach(void);

static int TestPrevOrder(void);
static int TestDuplicateInsert(void);
static int TestForEachStop(void);
static int StopAtForty(void* data, void* param);

int main(void)
{
    int status = 0;

    status += TestCreateAndEmpty();
    status += TestInsertAndOrder();
    status += TestFind();
    status += TestRemove();
    status += TestForEach();

    status += TestPrevOrder();
    status += TestDuplicateInsert();
    status += TestForEachStop();

    if (0 == status)
    {
        printf("\n\033[1;32mALL TESTS PASSED\033[0m\n\n");
    }
    else
    {
        printf("\n\033[1;31m%d TESTS FAILED\033[0m\n\n", status);
    }

    return (status);
}

static int TestCreateAndEmpty(void)
{
    bst_t* tree = NULL;
    int status = 0;

    tree = BSTCreate(CompareInt, NULL);

    status += (NULL == tree);
    status += (1 != BSTIsEmpty(tree));
    status += (0 != BSTSize(tree));
    status += (1 != BSTIsSameIter(BSTBegin(tree), BSTEnd(tree)));

    PrintResult("Create and empty", 0 == status);

    BSTDestroy(tree);

    return (status);
}

static int TestInsertAndOrder(void)
{
    bst_t* tree = NULL;
    bst_iterator_t iter = NULL;
    int status = 0;
    int arr[] = {50, 30, 70, 20, 40, 60, 80};

    tree = BSTCreate(CompareInt, NULL);

    BSTInsert(tree, &arr[0]);
    BSTInsert(tree, &arr[1]);
    BSTInsert(tree, &arr[2]);
    BSTInsert(tree, &arr[3]);
    BSTInsert(tree, &arr[4]);
    BSTInsert(tree, &arr[5]);
    BSTInsert(tree, &arr[6]);

    status += (0 != BSTIsEmpty(tree));
    status += (7 != BSTSize(tree));

    iter = BSTBegin(tree);
    status += (20 != *(int*) BSTGetData(iter));
    iter = BSTNext(iter);
    status += (30 != *(int*) BSTGetData(iter));
    iter = BSTNext(iter);
    status += (40 != *(int*) BSTGetData(iter));
    iter = BSTNext(iter);
    status += (50 != *(int*) BSTGetData(iter));
    iter = BSTNext(iter);
    status += (60 != *(int*) BSTGetData(iter));
    iter = BSTNext(iter);
    status += (70 != *(int*) BSTGetData(iter));
    iter = BSTNext(iter);
    status += (80 != *(int*) BSTGetData(iter));
    iter = BSTNext(iter);
    status += (1 != BSTIsSameIter(iter, BSTEnd(tree)));

    PrintResult("Insert and in-order traversal", 0 == status);

    BSTDestroy(tree);

    return (status);
}

static int TestFind(void)
{
    bst_t* tree = NULL;
    int status = 0;
    int arr[] = {50, 30, 70, 20, 40, 60, 80};
    int x = 40;
    int y = 99;

    tree = BSTCreate(CompareInt, NULL);

    BSTInsert(tree, &arr[0]);
    BSTInsert(tree, &arr[1]);
    BSTInsert(tree, &arr[2]);
    BSTInsert(tree, &arr[3]);
    BSTInsert(tree, &arr[4]);
    BSTInsert(tree, &arr[5]);
    BSTInsert(tree, &arr[6]);

    status += (x != *(int*) BSTGetData(BSTFind(tree, &x)));
    status += (1 != BSTIsSameIter(BSTFind(tree, &y), BSTEnd(tree)));

    PrintResult("Find", 0 == status);

    BSTDestroy(tree);

    return (status);
}

static int TestRemove(void)
{
    bst_t* tree = NULL;
    int status = 0;
    int arr[] = {50, 30, 70, 20, 40, 60, 80};
    int x = 20;
    int y = 30;
    int z = 50;

    tree = BSTCreate(CompareInt, NULL);

    BSTInsert(tree, &arr[0]);
    BSTInsert(tree, &arr[1]);
    BSTInsert(tree, &arr[2]);
    BSTInsert(tree, &arr[3]);
    BSTInsert(tree, &arr[4]);
    BSTInsert(tree, &arr[5]);
    BSTInsert(tree, &arr[6]);

    BSTRemove(BSTFind(tree, &x));
    status += (6 != BSTSize(tree));
    status += (1 != BSTIsSameIter(BSTFind(tree, &x), BSTEnd(tree)));

    BSTRemove(BSTFind(tree, &y));
    status += (5 != BSTSize(tree));
    status += (1 != BSTIsSameIter(BSTFind(tree, &y), BSTEnd(tree)));

    BSTRemove(BSTFind(tree, &z));
    status += (4 != BSTSize(tree));
    status += (1 != BSTIsSameIter(BSTFind(tree, &z), BSTEnd(tree)));

    PrintResult("Remove leaf, one child, two children", 0 == status);

    BSTDestroy(tree);

    return (status);
}

static int TestForEach(void)
{
    bst_t* tree = NULL;
    int status = 0;
    int sum = 0;
    int expected = 350;
    int arr[] = {50, 30, 70, 20, 40, 60, 80};

    tree = BSTCreate(CompareInt, NULL);

    BSTInsert(tree, &arr[0]);
    BSTInsert(tree, &arr[1]);
    BSTInsert(tree, &arr[2]);
    BSTInsert(tree, &arr[3]);
    BSTInsert(tree, &arr[4]);
    BSTInsert(tree, &arr[5]);
    BSTInsert(tree, &arr[6]);

    status += (0 != BSTForEach(BSTBegin(tree), BSTEnd(tree), AddToInt, &sum));
    status += (expected != sum);

    PrintResult("ForEach", 0 == status);

    BSTDestroy(tree);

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

static int CompareInt(const void* data1, const void* data2, void* param)
{
    (void) param;

    return (*(int*) data1 - *(int*) data2);
}

static int AddToInt(void* data, void* param)
{
    *(int*) param += *(int*) data;

    return (0);
}

static int TestPrevOrder(void)
{
    bst_t* tree = NULL;
    bst_iterator_t iter = NULL;
    int status = 0;
    int i = 0;
    int arr[] = {50, 30, 70, 20, 40, 60, 80};
    int expected[] = {80, 70, 60, 50, 40, 30, 20};

    tree = BSTCreate(CompareInt, NULL);

    for (i = 0; i < 7; ++i)
    {
        BSTInsert(tree, &arr[i]);
    }

    iter = BSTPrev(BSTEnd(tree));

    for (i = 0; i < 7; ++i)
    {
        status += (expected[i] != *(int*) BSTGetData(iter));
        iter = BSTPrev(iter);
    }

    status += (1 != BSTIsSameIter(iter, BSTEnd(tree)));

    PrintResult("Prev reverse order", 0 == status);

    BSTDestroy(tree);

    return (status);
}

static int TestDuplicateInsert(void)
{
    bst_t* tree = NULL;
    bst_iterator_t iter1 = NULL;
    bst_iterator_t iter2 = NULL;
    int status = 0;
    int a = 50;
    int b = 30;
    int duplicate = 30;

    tree = BSTCreate(CompareInt, NULL);

    BSTInsert(tree, &a);
    iter1 = BSTInsert(tree, &b);
    iter2 = BSTInsert(tree, &duplicate);

    status += (2 != BSTSize(tree));
    status += (1 != BSTIsSameIter(iter1, iter2));
    status += (30 != *(int*) BSTGetData(iter2));

    PrintResult("Duplicate insert returns existing iter", 0 == status);

    BSTDestroy(tree);

    return (status);
}

static int TestForEachStop(void)
{
    bst_t* tree = NULL;
    int failed = 0;
    int status = 0;
    int stop_value = 40;
    int arr[] = {50, 30, 70, 20, 40, 60, 80};
    int i = 0;

    tree = BSTCreate(CompareInt, NULL);

    for (i = 0; i < 7; ++i)
    {
        BSTInsert(tree, &arr[i]);
    }

    status = BSTForEach(BSTBegin(tree), BSTEnd(tree), StopAtForty, &stop_value);

    failed += (7 != status);

    PrintResult("ForEach stop status", 0 == failed);

    BSTDestroy(tree);

    return (failed);
}

static int StopAtForty(void* data, void* param)
{
    if (*(int*) data == *(int*) param)
    {
        return (7);
    }

    return (0);
}