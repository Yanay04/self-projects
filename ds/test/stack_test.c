/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Test file for stack API implement
 * 
 *****************************/
#include "../include/stack.h"

typedef struct student
{
    int id;
    char name[20];
} student_t;

static void PrintTitle(const char* title);
static void PrintTest(const char* name, int condition);
static void PrintSizeResult(const char* name, size_t expected, size_t actual);
static void PrintIntResult(const char* name, int expected, int actual);
static void PrintDoubleResult(const char* name, double expected, double actual);
static void PrintStringResult(const char* name, const char* expected, const char* actual);

static int TestCreate(void);
static int TestIntStack(void);
static int TestDoubleStack(void);
static int TestStructStack(void);
static int TestCapacity(void);
static int TestIsEmpty(void);

int main(void)
{
    int failed = 0;

    PrintTitle("GENERIC STACK TEST FILE");

    failed += TestCreate();
    failed += TestIntStack();
    failed += TestDoubleStack();
    failed += TestStructStack();
    failed += TestCapacity();
    failed += TestIsEmpty();

    printf("\n============================================================\n");
    printf("TOTAL FAILED TESTS: %d\n", failed);
    printf("============================================================\n");

    PrintTest("FINAL RESULT", 0 == failed);

    return failed;
}

static void PrintTitle(const char* title)
{
    printf("\n");
    printf("============================================================\n");
    printf("                 %s\n", title);
    printf("============================================================\n");
}

static void PrintTest(const char* name, int condition)
{
    if (condition)
    {
        printf("\033[1;32m┌────────────────────────────────────────────────────────────────┐\033["
               "0m\n");
        printf("\033[1;32m     ✔  %s CHECK: SUCCESSFUL TEST    \033[0m\n", name);
        printf("\033[1;32m└────────────────────────────────────────────────────────────────┘\033["
               "0m\n");
    }
    else
    {
        printf("\033[1;37;41m┌─────────────────────────────────────────────────────────────┐\033["
               "0m\n");
        printf("\033[1;37;41m     ✘  %s CHECK: FAILED TEST         \033[0m\n", name);
        printf("\033[1;37;41m└─────────────────────────────────────────────────────────────┘\033["
               "0m\n");
    }

    printf("\n");
}

static void PrintSizeResult(const char* name, size_t expected, size_t actual)
{
    printf("\n-------------------- %s --------------------\n", name);
    printf("Expected output: %lu\n", (unsigned long) expected);
    printf("Actual output:   %lu\n", (unsigned long) actual);

    PrintTest(name, expected == actual);
}

static void PrintIntResult(const char* name, int expected, int actual)
{
    printf("\n-------------------- %s --------------------\n", name);
    printf("Expected output: %d\n", expected);
    printf("Actual output:   %d\n", actual);

    PrintTest(name, expected == actual);
}

static void PrintDoubleResult(const char* name, double expected, double actual)
{
    printf("\n-------------------- %s --------------------\n", name);
    printf("Expected output: %.2f\n", expected);
    printf("Actual output:   %.2f\n", actual);

    PrintTest(name, expected == actual);
}

static void PrintStringResult(const char* name, const char* expected, const char* actual)
{
    printf("\n-------------------- %s --------------------\n", name);
    printf("Expected output: %s\n", expected);
    printf("Actual output:   %s\n", actual);

    PrintTest(name, 0 == strcmp(expected, actual));
}

static int TestCreate(void)
{
    stack_t* stack = NULL;
    int failed = 0;

    PrintTitle("TEST CREATE");

    stack = StackCreate(5, sizeof(int));

    printf("Trying to create stack with capacity 5 and element size %lu\n",
           (unsigned long) sizeof(int));

    printf("Stack address: %p\n", (void*) stack);

    PrintTest("Create Stack", NULL != stack);
    failed += (NULL == stack);

    if (NULL != stack)
    {
        PrintSizeResult("Initial Size", 0, StackSize(stack));
        failed += (0 != StackSize(stack));

        PrintSizeResult("Initial Capacity", 5, StackCapacity(stack));
        failed += (5 != StackCapacity(stack));

        StackDestroy(stack);
        stack = NULL;

        printf("Stack destroyed and local pointer set to NULL\n");
    }

    return failed;
}

static int TestIntStack(void)
{
    stack_t* stack = NULL;
    int failed = 0;

    int num1 = 10;
    int num2 = 20;
    int num3 = 30;
    int result = 0;

    PrintTitle("TEST INT STACK");

    stack = StackCreate(3, sizeof(int));

    PrintTest("Create Int Stack", NULL != stack);
    failed += (NULL == stack);

    if (NULL == stack)
    {
        return failed;
    }

    printf("Action: push %d\n", num1);
    StackPush(stack, &num1);
    PrintSizeResult("Size After First Push", 1, StackSize(stack));
    failed += (1 != StackSize(stack));

    printf("Action: push %d\n", num2);
    StackPush(stack, &num2);
    PrintSizeResult("Size After Second Push", 2, StackSize(stack));
    failed += (2 != StackSize(stack));

    printf("Action: push %d\n", num3);
    StackPush(stack, &num3);
    PrintSizeResult("Size After Third Push", 3, StackSize(stack));
    failed += (3 != StackSize(stack));

    result = *(int*) StackPeek(stack);
    PrintIntResult("Peek Int", 30, result);
    failed += (30 != result);

    result = *(int*) StackPeek(stack);
    StackPop(stack);
    PrintIntResult("Pop Third Int", 30, result);
    failed += (30 != result);

    PrintSizeResult("Size After First Pop", 2, StackSize(stack));
    failed += (2 != StackSize(stack));

    result = *(int*) StackPeek(stack);
    StackPop(stack);
    PrintIntResult("Pop Second Int", 20, result);
    failed += (20 != result);

    result = *(int*) StackPeek(stack);
    StackPop(stack);
    PrintIntResult("Pop First Int", 10, result);
    failed += (10 != result);

    PrintSizeResult("Size After All Pops", 0, StackSize(stack));
    failed += (0 != StackSize(stack));

    StackDestroy(stack);
    stack = NULL;

    return failed;
}

static int TestDoubleStack(void)
{
    stack_t* stack = NULL;
    int failed = 0;

    double num1 = 1.5;
    double num2 = 2.5;
    double result = 0;

    PrintTitle("TEST DOUBLE STACK");

    stack = StackCreate(2, sizeof(double));

    PrintTest("Create Double Stack", NULL != stack);
    failed += (NULL == stack);

    if (NULL == stack)
    {
        return failed;
    }

    printf("Action: push %.2f\n", num1);
    StackPush(stack, &num1);

    printf("Action: push %.2f\n", num2);
    StackPush(stack, &num2);

    PrintSizeResult("Double Stack Size", 2, StackSize(stack));
    failed += (2 != StackSize(stack));

    result = *(double*) StackPeek(stack);
    PrintDoubleResult("Peek Double", 2.5, result);
    failed += (2.5 != result);

    result = *(double*) StackPeek(stack);
    StackPop(stack);
    PrintDoubleResult("Pop Second Double", 2.5, result);
    failed += (2.5 != result);

    result = *(double*) StackPeek(stack);
    StackPop(stack);
    PrintDoubleResult("Pop First Double", 1.5, result);
    failed += (1.5 != result);

    PrintSizeResult("Double Stack Empty", 0, StackSize(stack));
    failed += (0 != StackSize(stack));

    StackDestroy(stack);
    stack = NULL;

    return failed;
}

static int TestStructStack(void)
{
    stack_t* stack = NULL;
    int failed = 0;

    student_t student1;
    student_t student2;
    student_t result;

    PrintTitle("TEST STRUCT STACK");

    student1.id = 1;
    strcpy(student1.name, "Tal");

    student2.id = 2;
    strcpy(student2.name, "Dan");

    stack = StackCreate(2, sizeof(student_t));

    PrintTest("Create Struct Stack", NULL != stack);
    failed += (NULL == stack);

    if (NULL == stack)
    {
        return failed;
    }

    printf("Action: push student { id: %d, name: %s }\n", student1.id, student1.name);
    StackPush(stack, &student1);

    printf("Action: push student { id: %d, name: %s }\n", student2.id, student2.name);
    StackPush(stack, &student2);

    result = *(student_t*) StackPeek(stack);

    PrintIntResult("Peek Struct ID", 2, result.id);
    failed += (2 != result.id);

    PrintStringResult("Peek Struct Name", "Dan", result.name);
    failed += (0 != strcmp("Dan", result.name));

    result = *(student_t*) StackPeek(stack);
    StackPop(stack);

    PrintIntResult("Pop Second Struct ID", 2, result.id);
    failed += (2 != result.id);

    PrintStringResult("Pop Second Struct Name", "Dan", result.name);
    failed += (0 != strcmp("Dan", result.name));

    result = *(student_t*) StackPeek(stack);
    StackPop(stack);

    PrintIntResult("Pop First Struct ID", 1, result.id);
    failed += (1 != result.id);

    PrintStringResult("Pop First Struct Name", "Tal", result.name);
    failed += (0 != strcmp("Tal", result.name));

    PrintSizeResult("Struct Stack Empty", 0, StackSize(stack));
    failed += (0 != StackSize(stack));

    StackDestroy(stack);
    stack = NULL;

    return failed;
}

static int TestCapacity(void)
{
    stack_t* stack = NULL;
    int failed = 0;

    int num1 = 7;
    int num2 = 8;

    PrintTitle("TEST CAPACITY");

    stack = StackCreate(2, sizeof(int));

    PrintTest("Create Capacity Stack", NULL != stack);
    failed += (NULL == stack);

    if (NULL == stack)
    {
        return failed;
    }

    PrintSizeResult("Capacity Value", 2, StackCapacity(stack));
    failed += (2 != StackCapacity(stack));

    printf("Action: push %d\n", num1);
    StackPush(stack, &num1);

    printf("Action: push %d\n", num2);
    StackPush(stack, &num2);

    PrintSizeResult("Size Equals Capacity", StackCapacity(stack), StackSize(stack));
    failed += (StackSize(stack) != StackCapacity(stack));

    StackDestroy(stack);
    stack = NULL;

    return failed;
}

static int TestIsEmpty(void)
{
    stack_t* stack = NULL;
    int failed = 0;
    int num = 10;

    PrintTitle("TEST IS EMPTY");

    stack = StackCreate(3, sizeof(int));

    PrintTest("Create Empty Stack", NULL != stack);
    failed += (NULL == stack);

    if (NULL == stack)
    {
        return failed;
    }

    PrintIntResult("Empty After Create", 1, IsStackEmpty(stack));
    failed += (1 != IsStackEmpty(stack));

    StackPush(stack, &num);

    PrintIntResult("Not Empty After Push", 0, IsStackEmpty(stack));
    failed += (0 != IsStackEmpty(stack));

    StackPop(stack);

    PrintIntResult("Empty After Pop", 1, IsStackEmpty(stack));
    failed += (1 != IsStackEmpty(stack));

    StackDestroy(stack);
    stack = NULL;

    return failed;
}


