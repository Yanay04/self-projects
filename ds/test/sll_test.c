/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Test File for singly linked list.
 *
 *****************************/

#include "sll.h"   /* Header File */
#include <stdio.h> /* printf */

static void PrintTest(const char* test_name, int condition);
static int IsMatchInt(const void* data, const void* args);
static int AddInt(void* data, void* args);

static void TestCreateAndInsert(void);
static void TestFindAndForEach(void);
static void TestRemove(void);
static void TestEmptyList(void);
static void TestOneElementRemove(void);
static void TestFindNotFound(void);
static void TestForEachEmptyRange(void);
static void TestAppend(void);
static void TestAppendEmptySource(void);

int main(void)
{
    TestCreateAndInsert();
    TestFindAndForEach();
    TestRemove();
    TestEmptyList();
    TestOneElementRemove();
    TestFindNotFound();
    TestForEachEmptyRange();
    TestAppend();
    TestAppendEmptySource();

    return (0);
}

static void PrintTest(const char* test_name, int condition)
{
    if (condition)
    {
        printf("\033[1;32m[PASS]\033[0m %s\n", test_name);
    }
    else
    {
        printf("\033[1;31m[FAIL]\033[0m %s\n", test_name);
    }
}

static int IsMatchInt(const void* data, const void* args)
{
    return (*(int*) data == *(int*) args);
}

static int AddInt(void* data, void* args)
{
    *(int*) data += *(int*) args;

    return (0);
}

static void TestCreateAndInsert(void)
{
    sll_t* sll = SLLCreate();
    int a = 10;
    int b = 20;
    int c = 30;

    SLLInsertBefore(SLLEnd(sll), &a, sll);
    SLLInsertBefore(SLLEnd(sll), &b, sll);
    SLLInsertBefore(SLLEnd(sll), &c, sll);

    PrintTest("Create list", NULL != sll);
    PrintTest("Size after 3 inserts", 3 == SLLSize(sll));
    PrintTest("First value is 10", 10 == *(int*) SLLGetValue(SLLBegin(sll)));
    PrintTest("List is not empty", 0 == SLLIsEmpty(sll));

    SLLDestroy(sll);
}

static void TestFindAndForEach(void)
{
    sll_t* sll = SLLCreate();
    sll_iterator_t result = NULL;
    int a = 10;
    int b = 20;
    int c = 30;
    int target = 20;
    int add = 5;

    SLLInsertBefore(SLLEnd(sll), &a, sll);
    SLLInsertBefore(SLLEnd(sll), &b, sll);
    SLLInsertBefore(SLLEnd(sll), &c, sll);

    result = SLLFind(SLLBegin(sll), SLLEnd(sll), IsMatchInt, &target);
    PrintTest("Find existing value", !SLLIsSameIterator(result, SLLEnd(sll)));

    result = SLLForEach(SLLBegin(sll), SLLEnd(sll), AddInt, &add);
    PrintTest("ForEach success returns end",
              SLLIsSameIterator(result, SLLEnd(sll)));
    PrintTest("First value after ForEach is 15",
              15 == *(int*) SLLGetValue(SLLBegin(sll)));

    SLLDestroy(sll);
}

static void TestRemove(void)
{
    sll_t* sll = SLLCreate();
    sll_iterator_t iter = NULL;
    int a = 10;
    int b = 20;
    int c = 30;

    SLLInsertBefore(SLLEnd(sll), &a, sll);
    SLLInsertBefore(SLLEnd(sll), &b, sll);
    SLLInsertBefore(SLLEnd(sll), &c, sll);

    iter = SLLBegin(sll);
    SLLRemove(iter, sll);

    PrintTest("Size after remove first", 2 == SLLSize(sll));
    PrintTest("First value after remove is 20",
              20 == *(int*) SLLGetValue(SLLBegin(sll)));

    SLLDestroy(sll);
}

static void TestEmptyList(void)
{
    sll_t* sll = SLLCreate();

    PrintTest("Empty list size is 0", 0 == SLLSize(sll));
    PrintTest("Empty list is empty", 1 == SLLIsEmpty(sll));
    PrintTest("Begin equals end on empty list",
              SLLIsSameIterator(SLLBegin(sll), SLLEnd(sll)));

    SLLDestroy(sll);
}

static void TestOneElementRemove(void)
{
    sll_t* sll = SLLCreate();
    int x = 10;

    SLLInsertBefore(SLLEnd(sll), &x, sll);
    SLLRemove(SLLBegin(sll), sll);

    PrintTest("Remove only element size is 0", 0 == SLLSize(sll));
    PrintTest("Remove only element list is empty", 1 == SLLIsEmpty(sll));
    PrintTest("Remove only element begin equals end",
              SLLIsSameIterator(SLLBegin(sll), SLLEnd(sll)));

    SLLDestroy(sll);
}

static void TestFindNotFound(void)
{
    sll_t* sll = SLLCreate();
    sll_iterator_t result = NULL;
    int a = 10;
    int b = 20;
    int target = 999;

    SLLInsertBefore(SLLEnd(sll), &a, sll);
    SLLInsertBefore(SLLEnd(sll), &b, sll);

    result = SLLFind(SLLBegin(sll), SLLEnd(sll), IsMatchInt, &target);

    PrintTest("Find not found returns end",
              SLLIsSameIterator(result, SLLEnd(sll)));

    SLLDestroy(sll);
}

static void TestForEachEmptyRange(void)
{
    sll_t* sll = SLLCreate();
    sll_iterator_t result = NULL;
    int add = 5;

    result = SLLForEach(SLLEnd(sll), SLLEnd(sll), AddInt, &add);

    PrintTest("ForEach empty range returns end",
              SLLIsSameIterator(result, SLLEnd(sll)));

    SLLDestroy(sll);
}

static void TestAppend(void)
{
    sll_t* dest = SLLCreate();
    sll_t* src = SLLCreate();

    int a = 10;
    int b = 20;
    int c = 30;
    int d = 40;

    sll_iterator_t iter = NULL;

    SLLInsertBefore(SLLEnd(dest), &a, dest);
    SLLInsertBefore(SLLEnd(dest), &b, dest);

    SLLInsertBefore(SLLEnd(src), &c, src);
    SLLInsertBefore(SLLEnd(src), &d, src);

    SLLAppend(dest, src);

    PrintTest("Append size of destination", 4 == SLLSize(dest));

    PrintTest("Append source became empty", 1 == SLLIsEmpty(src));

    iter = SLLBegin(dest);

    PrintTest("Append first value", 10 == *(int*) SLLGetValue(iter));

    iter = SLLNext(iter);

    PrintTest("Append second value", 20 == *(int*) SLLGetValue(iter));

    iter = SLLNext(iter);

    PrintTest("Append third value", 30 == *(int*) SLLGetValue(iter));

    iter = SLLNext(iter);

    PrintTest("Append fourth value", 40 == *(int*) SLLGetValue(iter));

    PrintTest("Append source begin equals end",
              SLLIsSameIterator(SLLBegin(src), SLLEnd(src)));

    SLLDestroy(dest);
    SLLDestroy(src);
}

static void TestAppendEmptySource(void)
{
    sll_t* dest = SLLCreate();
    sll_t* src = SLLCreate();

    int a = 10;
    int b = 20;

    sll_iterator_t iter = NULL;

    SLLInsertBefore(SLLEnd(dest), &a, dest);
    SLLInsertBefore(SLLEnd(dest), &b, dest);

    SLLAppend(dest, src);

    PrintTest("Append empty source keeps destination size", 2 == SLLSize(dest));

    PrintTest("Append empty source remains empty", 1 == SLLIsEmpty(src));

    iter = SLLBegin(dest);

    PrintTest("Append empty source first value is 10",
              10 == *(int*) SLLGetValue(iter));

    iter = SLLNext(iter);

    PrintTest("Append empty source second value is 20",
              20 == *(int*) SLLGetValue(iter));

    PrintTest("Append empty source begin equals end",
              SLLIsSameIterator(SLLBegin(src), SLLEnd(src)));

    SLLDestroy(dest);
    SLLDestroy(src);
}
