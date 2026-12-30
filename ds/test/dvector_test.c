/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: test for dynamic vector utilitize functions
 *
 *****************************/

#include "../include/dvector.h"

static void PrintTest(const char* name, int condition, int expected, int actual)
{
    if (condition)
    {
        printf("\n\033[1;"
               "32m┌──────────────────────────────────────────────┐\033[0m\n");
        printf("\033[1;32m│ [PASS] %-36s │\033[0m\n", name);
        printf("\033[1;32m└──────────────────────────────────────────────┘\033["
               "0m\n");
    }
    else
    {
        printf("\n\033[1;"
               "31m┌──────────────────────────────────────────────┐\033[0m\n");
        printf("\033[1;31m│ [FAIL] %-36s │\033[0m\n", name);
        printf("\033[1;31m└──────────────────────────────────────────────┘\033["
               "0m\n");
    }

    printf("Expected: %d\n", expected);
    printf("Actual:   %d\n", actual);
}

static int TestDvectorCreate(void)
{
    dvector_t* vec = DvectorCreate(4, sizeof(int));
    int actual = (NULL != vec);
    int expected = 1;

    PrintTest("DvectorCreateDvector vector", actual == expected, expected,
              actual);

    DvectorDestroy(vec);

    return (actual == expected);
}

static int TestPushReturnValue(void)
{
    dvector_t* vec = DvectorCreate(2, sizeof(int));
    int a = 10;
    int actual = 0;
    int expected = 0;

    actual = DvectorPushEnd(vec, &a);

    PrintTest("DvectorDvectorDvectorDvectorPushEnd return value", actual == expected, expected, actual);

    DvectorDestroy(vec);

    return (actual == expected);
}

static int TestPushAndGetValues(void)
{
    dvector_t* vec = DvectorCreate(2, sizeof(int));
    int a = 10;
    int b = 20;
    int c = 30;
    int value0 = 0;
    int value1 = 0;
    int value2 = 0;
    int result = 1;

    DvectorPushEnd(vec, &a);
    DvectorPushEnd(vec, &b);
    DvectorPushEnd(vec, &c);

    value0 = *((int*) DvectorGetAccess(vec, 0));
    value1 = *((int*) DvectorGetAccess(vec, 1));
    value2 = *((int*) DvectorGetAccess(vec, 2));

    PrintTest("Get index 0", value0 == 10, 10, value0);
    PrintTest("Get index 1", value1 == 20, 20, value1);
    PrintTest("Get index 2", value2 == 30, 30, value2);

    result = (value0 == 10 && value1 == 20 && value2 == 30);

    DvectorDestroy(vec);

    return result;
}

static int TestSizeAfterPush(void)
{
    dvector_t* vec = DvectorCreate(2, sizeof(int));
    int a = 5;
    int b = 6;
    int actual = 0;
    int expected = 2;

    DvectorPushEnd(vec, &a);
    DvectorPushEnd(vec, &b);

    actual = (int) DvectorSize(vec);

    PrintTest("Size after 2 pushes", actual == expected, expected, actual);

    DvectorDestroy(vec);

    return (actual == expected);
}

static int TestDvectorCapacityGrowth(void)
{
    dvector_t* vec = DvectorCreate(2, sizeof(int));
    int a = 1;
    int b = 2;
    int c = 3;
    int push_result = 0;
    int actual_DvectorCapacity = 0;
    int result = 1;

    DvectorPushEnd(vec, &a);
    DvectorPushEnd(vec, &b);

    push_result = DvectorPushEnd(vec, &c);
    actual_DvectorCapacity = (int) DvectorCapacity(vec);

    PrintTest("Push that grows return", push_result == 0, 0, push_result);
    PrintTest("DvectorCapacity after growth", actual_DvectorCapacity == 4, 4,
              actual_DvectorCapacity);

    result = (push_result == 0 && actual_DvectorCapacity == 4);

    DvectorDestroy(vec);

    return result;
}

static int TestPopReturnValue(void)
{
    dvector_t* vec = DvectorCreate(4, sizeof(int));
    int a = 10;
    int b = 20;
    int actual = 0;
    int expected = 0;

    DvectorPushEnd(vec, &a);
    DvectorPushEnd(vec, &b);

    actual = DvectorPopEnd(vec);

    PrintTest("DvectorPopEnd return value", actual == expected, expected, actual);

    DvectorDestroy(vec);

    return (actual == expected);
}

static int TestPopChangesSize(void)
{
    dvector_t* vec = DvectorCreate(4, sizeof(int));
    int a = 10;
    int b = 20;
    int value0 = 0;
    int actual_size = 0;
    int result = 1;

    DvectorPushEnd(vec, &a);
    DvectorPushEnd(vec, &b);

    DvectorPopEnd(vec);

    actual_size = (int) DvectorSize(vec);
    value0 = *((int*) DvectorGetAccess(vec, 0));

    PrintTest("Size after DvectorDvectorPopEnd", actual_size == 1, 1, actual_size);
    PrintTest("First value after DvectorDvectorPopEnd", value0 == 10, 10, value0);

    result = (actual_size == 1 && value0 == 10);

    DvectorDestroy(vec);

    return result;
}

static int TestDvectorReserveReturnValue(void)
{
    dvector_t* vec = DvectorCreate(2, sizeof(int));
    int actual = 0;
    int expected = 0;

    actual = DvectorReserve(vec, 10);

    PrintTest("DvectorReserve return value", actual == expected, expected, actual);

    DvectorDestroy(vec);

    return (actual == expected);
}

static int TestDvectorReserveDvectorCapacity(void)
{
    dvector_t* vec = DvectorCreate(2, sizeof(int));
    int actual_DvectorCapacity = 0;
    int result = 1;

    DvectorReserve(vec, 10);

    actual_DvectorCapacity = (int) DvectorCapacity(vec);

    PrintTest("DvectorCapacity after DvectorReserve", actual_DvectorCapacity == 10, 10,
              actual_DvectorCapacity);

    result = (actual_DvectorCapacity == 10);

    DvectorDestroy(vec);

    return result;
}

static int TestShrinkReturnValue(void)
{
    dvector_t* vec = DvectorCreate(10, sizeof(int));
    int a = 1;
    int b = 2;
    int actual = 0;
    int expected = 0;

    DvectorPushEnd(vec, &a);
    DvectorPushEnd(vec, &b);

    actual = DvectorShrinkToFit(vec);

    PrintTest("ShrinkToFit return value", actual == expected, expected, actual);

    DvectorDestroy(vec);

    return (actual == expected);
}

static int TestShrinkDvectorCapacity(void)
{
    dvector_t* vec = DvectorCreate(10, sizeof(int));
    int a = 1;
    int b = 2;
    int actual_size = 0;
    int actual_DvectorCapacity = 0;
    int result = 1;

    DvectorPushEnd(vec, &a);
    DvectorPushEnd(vec, &b);

    DvectorShrinkToFit(vec);

    actual_size = (int) DvectorSize(vec);
    actual_DvectorCapacity = (int) DvectorCapacity(vec);

    PrintTest("Size after ShrinkToFit", actual_size == 2, 2, actual_size);
    PrintTest("DvectorCapacity after ShrinkToFit", actual_DvectorCapacity == 4, 4,
              actual_DvectorCapacity);

    result = (actual_size == 2 && actual_DvectorCapacity == 4);
    DvectorDestroy(vec);

    return result;
}

int main(void)
{
    int failed = 0;

    printf("\n=========== DYNAMIC VECTOR TESTS ===========\n");

    failed += !TestDvectorCreate();
    failed += !TestPushReturnValue();
    failed += !TestPushAndGetValues();
    failed += !TestSizeAfterPush();
    failed += !TestDvectorCapacityGrowth();
    failed += !TestPopReturnValue();
    failed += !TestPopChangesSize();
    failed += !TestDvectorReserveReturnValue();
    failed += !TestDvectorReserveDvectorCapacity();
    failed += !TestShrinkReturnValue();
    failed += !TestShrinkDvectorCapacity();

    printf("\n============================================\n");

    if (0 == failed)
    {
        printf("\033[1;32mAll dynamic vector tests passed "
               "successfully!\033[0m\n\n");
    }
    else
    {
        printf("\033[1;31m%d dynamic vector test groups failed.\033[0m\n\n",
               failed);
    }

    return failed;
}