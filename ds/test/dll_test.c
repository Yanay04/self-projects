/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Test file for doubly linked list implementation
 * 
 *****************************/

#include <stdio.h> /* printf */

#include "dll.h" /* dll API */

static void PrintTest(const char* test_name, int condition);

static int IsMatchInt(const void* data, const void* args);
static int AddToInt(void* data, void* args);

static void TestCreateAndEmpty(void);
static void TestPushBackBasic(void);
static void TestPushFrontBasic(void);
static void TestPopBasic(void);
static void TestInsertRemoveSetData(void);
static void TestFindForEach(void);
static void TestMultiFind(void);
static void TestSplice(void);

int main(void)
{
    TestCreateAndEmpty();
    TestPushBackBasic();
    TestPushFrontBasic();
    TestPopBasic();
    TestInsertRemoveSetData();
    TestFindForEach();
    TestMultiFind();
    TestSplice();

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

static void TestCreateAndEmpty(void)
{
    dll_t* list = NULL;

    printf("\n--- TestCreateAndEmpty ---\n");

    list = DLLCreate();

    PrintTest("Create returned valid pointer", NULL != list);
    PrintTest("New list is empty", DLLIsEmpty(list));
    PrintTest("New list size is 0", 0 == DLLSize(list));
    PrintTest("Begin equals End in empty list", DLLIsSameIter(DLLBegin(list), DLLEnd(list)));

    DLLDestroy(list);
}

static void TestPushBackBasic(void)
{
    dll_t* list = NULL;
    int a = 10;
    int b = 20;
    int c = 30;

    printf("\n--- TestPushBackBasic ---\n");

    list = DLLCreate();

    DLLPushBack(list, &a);
    DLLPushBack(list, &b);
    DLLPushBack(list, &c);

    PrintTest("List is not empty after push back", !DLLIsEmpty(list));
    PrintTest("Size after 3 push back is 3", 3 == DLLSize(list));
    PrintTest("First value is 10", 10 == *(int*) DLLGetData(DLLBegin(list)));
    PrintTest("Second value is 20", 20 == *(int*) DLLGetData(DLLNext(DLLBegin(list))));
    PrintTest("Third value is 30", 30 == *(int*) DLLGetData(DLLPrev(DLLEnd(list))));

    DLLDestroy(list);
}

static void TestPushFrontBasic(void)
{
    dll_t* list = NULL;
    int a = 10;
    int b = 20;
    int c = 30;

    printf("\n--- TestPushFrontBasic ---\n");

    list = DLLCreate();

    DLLPushFront(list, &a);
    DLLPushFront(list, &b);
    DLLPushFront(list, &c);

    PrintTest("List is not empty after push front", !DLLIsEmpty(list));
    PrintTest("Size after 3 push front is 3", 3 == DLLSize(list));
    PrintTest("First value is 30", 30 == *(int*) DLLGetData(DLLBegin(list)));
    PrintTest("Second value is 20", 20 == *(int*) DLLGetData(DLLNext(DLLBegin(list))));
    PrintTest("Last value is 10", 10 == *(int*) DLLGetData(DLLPrev(DLLEnd(list))));

    DLLDestroy(list);
}

static void TestPopBasic(void)
{
    dll_t* list = NULL;
    int a = 10;
    int b = 20;
    int c = 30;
    int* data = NULL;

    printf("\n--- TestPopBasic ---\n");

    list = DLLCreate();

    DLLPushBack(list, &a);
    DLLPushBack(list, &b);
    DLLPushBack(list, &c);

    data = (int*) DLLPopFront(list);
    PrintTest("PopFront returned 10", 10 == *data);
    PrintTest("Size after PopFront is 2", 2 == DLLSize(list));

    data = (int*) DLLPopBack(list);
    PrintTest("PopBack returned 30", 30 == *data);
    PrintTest("Size after PopBack is 1", 1 == DLLSize(list));

    data = (int*) DLLPopFront(list);
    PrintTest("Last PopFront returned 20", 20 == *data);
    PrintTest("List is empty after all pops", DLLIsEmpty(list));

    DLLDestroy(list);
}

static int IsMatchInt(const void* data, const void* args)
{
    return (*(int*) data == *(int*) args);
}

static int AddToInt(void* data, void* args)
{
    *(int*) data += *(int*) args;

    return (0);
}

static void TestInsertRemoveSetData(void)
{
    dll_t* list = NULL;
    dll_iterator_t iter = NULL;
    int a = 10;
    int b = 20;
    int c = 30;
    int d = 40;

    printf("\n--- TestInsertRemoveSetData ---\n");

    list = DLLCreate();

    DLLPushBack(list, &a);
    DLLPushBack(list, &c);

    iter = DLLNext(DLLBegin(list));
    DLLInsert(iter, &b);

    PrintTest("Size after insert is 3", 3 == DLLSize(list));
    PrintTest("Middle value is 20", 20 == *(int*) DLLGetData(DLLNext(DLLBegin(list))));

    DLLSetData(DLLBegin(list), &d);
    PrintTest("SetData changed first value to 40", 40 == *(int*) DLLGetData(DLLBegin(list)));

    DLLRemove(DLLNext(DLLBegin(list)));
    PrintTest("Size after remove is 2", 2 == DLLSize(list));
    PrintTest("Second value after remove is 30", 30 == *(int*) DLLGetData(DLLNext(DLLBegin(list))));

    DLLDestroy(list);
}

static void TestFindForEach(void)
{
    dll_t* list = NULL;
    dll_iterator_t found = NULL;
    int a = 10;
    int b = 20;
    int c = 30;
    int target = 20;
    int missing = 99;
    int add = 5;

    printf("\n--- TestFindForEach ---\n");

    list = DLLCreate();

    DLLPushBack(list, &a);
    DLLPushBack(list, &b);
    DLLPushBack(list, &c);

    found = DLLFind(DLLBegin(list), DLLEnd(list), IsMatchInt, &target);
    PrintTest("Find found value 20", !DLLIsSameIter(found, DLLEnd(list)));
    PrintTest("Found data is 20", 20 == *(int*) DLLGetData(found));

    found = DLLFind(DLLBegin(list), DLLEnd(list), IsMatchInt, &missing);
    PrintTest("Find missing value returns End", DLLIsSameIter(found, DLLEnd(list)));

    DLLForEach(DLLBegin(list), DLLEnd(list), AddToInt, &add);

    PrintTest("First value after ForEach is 15", 15 == *(int*) DLLGetData(DLLBegin(list)));
    PrintTest("Last value after ForEach is 35", 35 == *(int*) DLLGetData(DLLPrev(DLLEnd(list))));

    DLLDestroy(list);
}

static void TestMultiFind(void)
{
    dll_t* list = NULL;
    dll_t* output = NULL;
    int a = 10;
    int b = 20;
    int c = 10;
    int d = 30;
    int target = 10;
    int status = 0;

    printf("\n--- TestMultiFind ---\n");

    list = DLLCreate();
    output = DLLCreate();

    DLLPushBack(list, &a);
    DLLPushBack(list, &b);
    DLLPushBack(list, &c);
    DLLPushBack(list, &d);

    status = DLLMultiFind(DLLBegin(list), DLLEnd(list), IsMatchInt, &target, output);

    PrintTest("MultiFind returned success", 0 == status);
    PrintTest("Output list size is 2", 2 == DLLSize(output));
    PrintTest("First output value is 10", 10 == *(int*) DLLGetData(DLLBegin(output)));
    PrintTest("Second output value is 10", 10 == *(int*) DLLGetData(DLLNext(DLLBegin(output))));

    DLLDestroy(output);
    DLLDestroy(list);
}

static void TestSplice(void)
{
    dll_t* list = NULL;

    int a = 10;
    int b = 20;
    int c = 30;
    int d = 40;
    int e = 50;

    dll_iterator_t where = NULL;
    dll_iterator_t from = NULL;
    dll_iterator_t to = NULL;

    printf("\n--- TestSplice ---\n");

    list = DLLCreate();

    DLLPushBack(list, &a);
    DLLPushBack(list, &b);
    DLLPushBack(list, &c);
    DLLPushBack(list, &d);
    DLLPushBack(list, &e);

    /*
        Before:
        10 20 30 40 50

        Move:
        [20 30]

        Before:
        50

        Result:
        10 40 20 30 50
    */

    from = DLLNext(DLLBegin(list)); /* 20 */
    to = DLLNext(DLLNext(from));    /* 40 */
    where = DLLPrev(DLLEnd(list));  /* 50 */

    DLLSplice(where, from, to);

    PrintTest("First value is 10", 10 == *(int*) DLLGetData(DLLBegin(list)));

    PrintTest("Second value is 40", 40 == *(int*) DLLGetData(DLLNext(DLLBegin(list))));

    PrintTest("Third value is 20", 20 == *(int*) DLLGetData(DLLNext(DLLNext(DLLBegin(list)))));

    PrintTest("Fourth value is 30",
              30 == *(int*) DLLGetData(DLLNext(DLLNext(DLLNext(DLLBegin(list))))));

    PrintTest("Fifth value is 50", 50 == *(int*) DLLGetData(DLLPrev(DLLEnd(list))));

    DLLDestroy(list);
}


