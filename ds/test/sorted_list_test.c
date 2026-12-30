/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdio.h> /* printf */

#include "sorted_list.h" /* sorted list API */

#define SUCCESS 0
#define FAIL 1

/******************helper*************************/
static void PrintResult(const char* test_name, int condition);

/************API required function****************/
static int CompareInt(const void* data1, const void* data2, void* param);
static int IsMatchInt(const void* data, const void* args);
static int AddValue(void* data, void* args);

/************API unit tests functions*************/
static int TestCreateDestroy(void);
static int TestInsertAndDuplicates(void);
static int TestRemove(void);
static int TestIsEqual(void);
static int TestGetData(void);
static int TestPopFront(void);
static int TestPopBack(void);
static int TestNext(void);
static int TestPrev(void);
static int TestBegin(void);
static int TestEnd(void);
static int TestForEach(void);
static int TestFindIF(void);
static int TestFind(void);
static int TestMerge(void);
static int TestMergeEmptyDest(void);

int main(void)
{
    int failed = 0;

    failed += TestCreateDestroy();
    failed += TestInsertAndDuplicates();
    failed += TestRemove();
    failed += TestIsEqual();
    failed += TestGetData();
    failed += TestPopFront();
    failed += TestPopBack();
    failed += TestNext();
    failed += TestPrev();
    failed += TestBegin();
    failed += TestEnd();
    failed += TestForEach();
    failed += TestFindIF();
    failed += TestFind();
    failed += TestMerge();
    failed += TestMergeEmptyDest();

    if (0 == failed)
    {
        printf("\n\033[1;32mALL TESTS PASSED\033[0m\n\n");
    }
    else
    {
        printf("\n\033[1;31m%d TESTS FAILED\033[0m\n\n", failed);
    }

    return (failed);
}

/******************helper*************************/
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

/************API required function****************/
static int CompareInt(const void* data1, const void* data2, void* param)
{
    (void) param;

    return (*(int*) data1 - *(int*) data2);
}

static int IsMatchInt(const void* data, const void* args)
{
    return (*(int*) data == *(int*) args);
}

static int AddValue(void* data, void* args)
{
    *(int*) data += *(int*) args;

    return (SUCCESS);
}

/************API unit tests functions*************/
static int TestCreateDestroy(void)
{
    sortedlist_t* list = NULL;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on create destroy test", 0);

        return (FAIL);
    }

    if ((1 == SortedListIsEmpty(list)) && (0 == SortedListSize(list)))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("Create, Destroy and IsEmpty test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("Create, Destroy and IsEmpty test", 0);

    return (FAIL);
}

static int TestInsertAndDuplicates(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter;
    int i = 1;
    int j = 2;
    int n = 2;
    int x = 10;
    int y = 5;
    int expected[] = {1, 2, 2, 5, 10};
    int k = 0;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on insert test", 0);

        return (1);
    }

    SortedListInsert(list, &i);
    SortedListInsert(list, &j);
    SortedListInsert(list, &x);
    SortedListInsert(list, &y);
    SortedListInsert(list, &n);

    if (5 != SortedListSize(list))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("Insert test", 0);

        return (FAIL);
    }

    iter = SortedListBegin(list);

    for (k = 0; k < 5; ++k)
    {
        if (expected[k] != *(int*) SortedListGetData(iter))
        {
            SortedListDestroy(list);
            list = NULL;
            PrintResult("Insert test", 0);

            return (FAIL);
        }

        iter = SortedListNext(iter);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("Insert test", 1);

    return (SUCCESS);
}

static int TestRemove(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    sortedlist_iterator_t iter2;
    int i = 1;
    int j = 2;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on remove test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);
    iter2 = SortedListInsert(list, &j);

    SortedListRemove(iter2);
    if (1 != SortedListSize(list))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("Remove test", 0);

        return (FAIL);
    }
    SortedListRemove(iter1);

    if (0 != SortedListSize(list))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("Remove test", 0);

        return (FAIL);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("Remove test", 1);

    return (SUCCESS);
}

static int TestIsEqual(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    sortedlist_iterator_t iter2;
    int i = 1;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on IsEqual test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);
    iter2 = iter1;

    if (1 == SortedListIterIsEqual(iter1, iter2))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("IsEqual test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("IsEqual test", 0);

    return (FAIL);
}

static int TestGetData(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    int i = 1;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on GetData test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);

    if (*(int*) SortedListGetData(iter1) == i)
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("GetData test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("GetData test", 0);

    return (FAIL);
}

static int TestPopFront(void)
{
    sortedlist_t* list = NULL;
    int i = 1;
    int j = 2;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on PopFront test", 0);

        return (FAIL);
    }

    SortedListInsert(list, &i);
    SortedListInsert(list, &j);

    if (1 == *(int*) SortedListPopFront(list) && (1 == SortedListSize(list)))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("PopFront test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("PopFront test", 0);

    return (FAIL);
}

static int TestPopBack(void)
{
    sortedlist_t* list = NULL;
    int i = 1;
    int j = 2;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on PopBack test", 0);

        return (FAIL);
    }

    SortedListInsert(list, &i);
    SortedListInsert(list, &j);

    if (2 == *(int*) SortedListPopBack(list) && (1 == SortedListSize(list)))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("PopBack test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("PopBack test", 0);

    return (FAIL);
}

static int TestNext(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    sortedlist_iterator_t iter2;
    sortedlist_iterator_t iter3;
    int i = 1;
    int j = 2;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on Next test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);
    iter2 = SortedListInsert(list, &j);

    iter3 = SortedListNext(iter1);

    if (1 == SortedListIterIsEqual(iter2, iter3))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("Next test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("Next test", 0);

    return (FAIL);
}

static int TestPrev(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    sortedlist_iterator_t iter2;
    sortedlist_iterator_t iter3;
    int i = 1;
    int j = 2;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on Prev test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);
    iter2 = SortedListInsert(list, &j);
    iter3 = SortedListPrev(iter2);

    if (1 == SortedListIterIsEqual(iter1, iter3))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("Prev test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("Prev test", 0);

    return (FAIL);
}

static int TestBegin(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    sortedlist_iterator_t iter2;
    int i = 1;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on Begin test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);
    iter2 = SortedListBegin(list);

    if (1 == SortedListIterIsEqual(iter1, iter2))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("Begin test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("Begin test", 0);

    return (FAIL);
}

static int TestEnd(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter2;
    sortedlist_iterator_t iter3;
    int i = 1;
    int j = 2;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on End test", 0);

        return (1);
    }

    SortedListInsert(list, &i);
    iter2 = SortedListInsert(list, &j);
    iter3 = SortedListEnd(list);
    if (1 == SortedListIterIsEqual(SortedListNext(iter2), iter3))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("End test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("End test", 0);

    return (FAIL);
}

static int TestForEach(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    sortedlist_iterator_t iter2;
    sortedlist_iterator_t iter3;
    int i = 1;
    int j = 2;
    int x = 10;
    int y = 5;
    void* args = &y;
    int status;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on ForEach test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);
    iter2 = SortedListInsert(list, &j);
    iter3 = SortedListInsert(list, &x);

    status = SortedListForEach(iter1, iter3, AddValue, args);

    if ((0 == status) && (6 == *(int*) SortedListGetData(iter1)) &&
        (7 == *(int*) SortedListGetData(iter2)) && (10 == *(int*) SortedListGetData(iter3)))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("ForEach test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("ForEach test", 0);

    return (FAIL);
}

static int TestFindIF(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    sortedlist_iterator_t iter3;
    sortedlist_iterator_t iter4;
    int i = 1;
    int j = 2;
    int x = 10;
    int y = 2;
    void* args = &y;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on Find test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);
    SortedListInsert(list, &j);
    iter3 = SortedListInsert(list, &x);

    iter4 = SortedListFindIf(iter1, iter3, IsMatchInt, args);

    if ((0 == SortedListIterIsEqual(iter3, iter4)) && (2 == *(int*) SortedListGetData(iter4)))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("Find test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("Find test", 0);

    return (FAIL);
}

static int TestFind(void)
{
    sortedlist_t* list = NULL;
    sortedlist_iterator_t iter1;
    sortedlist_iterator_t iter3;
    sortedlist_iterator_t iter4;
    int i = 1;
    int j = 2;
    int x = 10;
    int y = 1;
    void* args = &y;

    list = SortedListCreate(CompareInt, NULL);

    if (NULL == list)
    {
        PrintResult("Create fail on FindIF test", 0);

        return (FAIL);
    }

    iter1 = SortedListInsert(list, &i);
    SortedListInsert(list, &j);
    iter3 = SortedListInsert(list, &x);

    iter4 = SortedListFind(list, iter1, iter3, args);

    if ((0 == SortedListIterIsEqual(iter3, iter4)) && (1 == *(int*) SortedListGetData(iter4)))
    {
        SortedListDestroy(list);
        list = NULL;
        PrintResult("FindIF test", 1);

        return (SUCCESS);
    }

    SortedListDestroy(list);
    list = NULL;
    PrintResult("FindIF test", 0);

    return (FAIL);
}

static int TestMerge(void)
{
    sortedlist_t* dest = SortedListCreate(CompareInt, NULL);
    sortedlist_t* src = SortedListCreate(CompareInt, NULL);
    sortedlist_iterator_t iter;

    int a = 1;
    int b = 4;
    int c = 7;

    int d = 2;
    int e = 3;
    int f = 6;

    int expected[] = {1, 2, 3, 4, 6, 7};
    int i = 0;
    int result = 1;

    SortedListInsert(dest, &a);
    SortedListInsert(dest, &b);
    SortedListInsert(dest, &c);

    SortedListInsert(src, &d);
    SortedListInsert(src, &e);
    SortedListInsert(src, &f);

    SortedListMerge(dest, src);

    iter = SortedListBegin(dest);

    for (i = 0; i < 6; ++i)
    {
        result = result && (expected[i] == *(int*) SortedListGetData(iter));
        iter = SortedListNext(iter);
    }

    result = result && (1 == SortedListIterIsEqual(iter, SortedListEnd(dest)));
    result = result && (1 == SortedListIsEmpty(src));
    result = result && (6 == SortedListSize(dest));

    SortedListDestroy(dest);
    SortedListDestroy(src);

    PrintResult("TestMerge", result);

    return (0 == result);
}

static int TestMergeEmptyDest(void)
{
    sortedlist_t* dest = SortedListCreate(CompareInt, NULL);
    sortedlist_t* src = SortedListCreate(CompareInt, NULL);

    int a = 1;
    int b = 2;
    int c = 3;
    int result = 1;

    SortedListInsert(src, &a);
    SortedListInsert(src, &b);
    SortedListInsert(src, &c);

    SortedListMerge(dest, src);

    result = result && (3 == SortedListSize(dest));
    result = result && (1 == SortedListIsEmpty(src));
    result = result && (1 == *(int*) SortedListGetData(SortedListBegin(dest)));

    SortedListDestroy(dest);
    SortedListDestroy(src);

    PrintResult("TestMergeEmptyDest", result);

    return (0 == result);
}