/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <stdio.h> /* printf */

#include "heap.h" /* heap API */

#define INITIAL_CAPACITY 10

#define SUCCESS 0
#define FAIL 1

#define GREEN "\033[0;32m"
#define RED "\033[0;31m"
#define YELLOW "\033[0;33m"
#define RESET "\033[0m"

/***************** Test Functions *****************/

static int TestCreateDestroy(void);
static int TestPushPeekSize(void);
static int TestPop(void);
static int TestRemoveRoot(void);
static int TestRemoveHeapifyDown(void);
static int TestRemoveHeapifyUp(void);
static int TestRemoveLast(void);
static int TestRemoveNotFound(void);
static int TestDuplicateValues(void);

static int TestDescendingInsert(void);
static int TestAlternatingPushPop(void);
static int TestRemoveRootRepeatedly(void);
static int TestRemoveAllDuplicates(void);
static int TestLargeStress(void);

static int TestMixedOperationsStress(void);

/***************** Utility Functions *****************/

static int CompareInts(const void* val1, const void* val2, void* param);
static int IsMatchInt(const void* val1, const void* val2);

static int FillHeap(heap_t* heap, int* values, size_t size);
static int ValidatePopOrder(heap_t* heap, const int* expected, size_t expected_size);

static void PrintTestResult(const char* test_name, int status);

/***************** Main *****************/

int main(void)
{
    int status = SUCCESS;

    printf(YELLOW "\n========== HEAP TESTS ==========\n\n" RESET);

    status += TestCreateDestroy();
    status += TestPushPeekSize();
    status += TestPop();
    status += TestRemoveRoot();
    status += TestRemoveHeapifyDown();
    status += TestRemoveHeapifyUp();
    status += TestRemoveLast();
    status += TestRemoveNotFound();
    status += TestDuplicateValues();

    status += TestDescendingInsert();
    status += TestAlternatingPushPop();
    status += TestRemoveRootRepeatedly();
    status += TestRemoveAllDuplicates();
    status += TestLargeStress();

    status += TestMixedOperationsStress();

    printf(YELLOW "\n========== TEST SUMMARY ==========\n" RESET);

    if (SUCCESS == status)
    {
        printf(GREEN "All Heap tests passed successfully!\n\n" RESET);
    }
    else
    {
        printf(RED "%d Heap test(s) failed.\n\n" RESET, status);
    }

    return (status);
}

/***************** Test Functions *****************/

static int TestCreateDestroy(void)
{
    heap_t* heap = NULL;
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (0 != HeapSize(heap))
        {
            status = FAIL;
        }

        if (1 != HeapIsEmpty(heap))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapCreate / HeapDestroy", status);

    return (status);
}

static int TestPushPeekSize(void)
{
    heap_t* heap = NULL;
    int values[] = {7, 3, 10, 1, 5};
    size_t size = sizeof(values) / sizeof(values[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, size))
        {
            status = FAIL;
        }

        if (size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (0 != HeapIsEmpty(heap))
        {
            status = FAIL;
        }

        if (1 != *(int*) HeapPeek(heap))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapPush / HeapPeek / HeapSize", status);

    return (status);
}

static int TestPop(void)
{
    heap_t* heap = NULL;
    int values[] = {7, 3, 10, 1, 5, 2, 8};
    int expected[] = {1, 2, 3, 5, 7, 8, 10};
    size_t size = sizeof(values) / sizeof(values[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, size))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, size))
        {
            status = FAIL;
        }

        if (1 != HeapIsEmpty(heap))
        {
            status = FAIL;
        }

        if (0 != HeapSize(heap))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapPop - sorted order", status);

    return (status);
}

static int TestRemoveRoot(void)
{
    heap_t* heap = NULL;
    void* removed = NULL;
    int values[] = {7, 3, 10, 1, 5, 2, 8};
    int expected[] = {2, 3, 5, 7, 8, 10};
    int target = 1;
    size_t values_size = sizeof(values) / sizeof(values[0]);
    size_t expected_size = sizeof(expected) / sizeof(expected[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, values_size))
        {
            status = FAIL;
        }

        if (SUCCESS == status)
        {
            removed = HeapRemove(heap, &target, IsMatchInt);

            if (NULL == removed || 1 != *(int*) removed)
            {
                status = FAIL;
            }
        }

        if (expected_size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, expected_size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapRemove - root", status);

    return (status);
}

static int TestRemoveHeapifyDown(void)
{
    heap_t* heap = NULL;
    void* removed = NULL;

    /*
                    1
                  /   \
                 2     3
                / \   / \
               4   5 6   7
              / \
             8   9

        Removing 2 moves 9 into its position.
        9 must move down.
    */

    int values[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    int expected[] = {1, 3, 4, 5, 6, 7, 8, 9};
    int target = 2;
    size_t values_size = sizeof(values) / sizeof(values[0]);
    size_t expected_size = sizeof(expected) / sizeof(expected[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, values_size))
        {
            status = FAIL;
        }

        if (SUCCESS == status)
        {
            removed = HeapRemove(heap, &target, IsMatchInt);

            if (NULL == removed || 2 != *(int*) removed)
            {
                status = FAIL;
            }
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, expected_size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapRemove - HeapifyDown", status);

    return (status);
}

static int TestRemoveHeapifyUp(void)
{
    heap_t* heap = NULL;
    void* removed = NULL;
    int values[] = {1, 10, 2, 11, 12, 3, 4};
    int expected[] = {1, 2, 3, 4, 10, 12};
    int target = 11;
    size_t values_size = sizeof(values) / sizeof(values[0]);
    size_t expected_size = sizeof(expected) / sizeof(expected[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, values_size))
        {
            status = FAIL;
        }

        if (SUCCESS == status)
        {
            removed = HeapRemove(heap, &target, IsMatchInt);

            if (NULL == removed || 11 != *(int*) removed)
            {
                status = FAIL;
            }
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, expected_size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapRemove - HeapifyUp", status);

    return (status);
}

static int TestRemoveLast(void)
{
    heap_t* heap = NULL;
    void* removed = NULL;
    int values[] = {1, 10, 2, 11, 12, 3, 4};
    int expected[] = {1, 2, 3, 10, 11, 12};
    int target = 4;
    size_t values_size = sizeof(values) / sizeof(values[0]);
    size_t expected_size = sizeof(expected) / sizeof(expected[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, values_size))
        {
            status = FAIL;
        }

        if (SUCCESS == status)
        {
            removed = HeapRemove(heap, &target, IsMatchInt);

            if (NULL == removed || 4 != *(int*) removed)
            {
                status = FAIL;
            }
        }

        if (expected_size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, expected_size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapRemove - last element", status);

    return (status);
}

static int TestRemoveNotFound(void)
{
    heap_t* heap = NULL;
    void* removed = NULL;
    int values[] = {5, 2, 8, 1, 3};
    int expected[] = {1, 2, 3, 5, 8};
    int target = 100;
    size_t size = sizeof(values) / sizeof(values[0]);
    size_t original_size = 0;
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, size))
        {
            status = FAIL;
        }

        original_size = HeapSize(heap);

        if (SUCCESS == status)
        {
            removed = HeapRemove(heap, &target, IsMatchInt);

            if (NULL != removed)
            {
                status = FAIL;
            }
        }

        if (original_size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapRemove - value not found", status);

    return (status);
}

static int TestDuplicateValues(void)
{
    heap_t* heap = NULL;
    void* removed = NULL;
    int values[] = {4, 2, 2, 7, 1, 2};
    int expected[] = {1, 2, 2, 4, 7};
    int target = 2;
    size_t values_size = sizeof(values) / sizeof(values[0]);
    size_t expected_size = sizeof(expected) / sizeof(expected[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, values_size))
        {
            status = FAIL;
        }

        if (SUCCESS == status)
        {
            removed = HeapRemove(heap, &target, IsMatchInt);

            if (NULL == removed || 2 != *(int*) removed)
            {
                status = FAIL;
            }
        }

        if (expected_size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, expected_size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("Heap - duplicate values", status);

    return (status);
}

static int TestDescendingInsert(void)
{
    heap_t* heap = NULL;
    int values[] = {20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};

    int expected[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20};

    size_t size = sizeof(values) / sizeof(values[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, size))
        {
            status = FAIL;
        }

        if (size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("Heap - descending insertion", status);

    return (status);
}

static int TestAlternatingPushPop(void)
{
    heap_t* heap = NULL;
    int values[] = {10, 5, 20, 3, 15, 1, 8};
    int expected[] = {8, 10, 15, 20};
    size_t expected_size = sizeof(expected) / sizeof(expected[0]);
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != HeapPush(heap, &values[0]))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != HeapPush(heap, &values[1]))
        {
            status = FAIL;
        }

        if (SUCCESS == status && 5 != *(int*) HeapPeek(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status)
        {
            HeapPop(heap);
        }

        if (SUCCESS == status && SUCCESS != HeapPush(heap, &values[2]))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != HeapPush(heap, &values[3]))
        {
            status = FAIL;
        }

        if (SUCCESS == status && 3 != *(int*) HeapPeek(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status)
        {
            HeapPop(heap);
        }

        if (SUCCESS == status && SUCCESS != HeapPush(heap, &values[4]))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != HeapPush(heap, &values[5]))
        {
            status = FAIL;
        }

        if (SUCCESS == status && 1 != *(int*) HeapPeek(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status)
        {
            HeapPop(heap);
        }

        if (SUCCESS == status && SUCCESS != HeapPush(heap, &values[6]))
        {
            status = FAIL;
        }

        if (expected_size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, expected_size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("Heap - alternating Push and Pop", status);

    return (status);
}

static int TestRemoveRootRepeatedly(void)
{
    heap_t* heap = NULL;
    void* removed = NULL;
    void* root = NULL;

    int values[] = {14, 3, 18, 1, 9, 7, 20, 2, 11, 6};
    int expected[] = {1, 2, 3, 6, 7, 9, 11, 14, 18, 20};

    size_t size = sizeof(values) / sizeof(values[0]);
    size_t i = 0;
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, size))
        {
            status = FAIL;
        }

        for (i = 0; SUCCESS == status && i < size; ++i)
        {
            root = HeapPeek(heap);

            if (NULL == root || expected[i] != *(int*) root)
            {
                status = FAIL;
            }
            else
            {
                removed = HeapRemove(heap, root, IsMatchInt);

                if (removed != root || expected[i] != *(int*) removed)
                {
                    status = FAIL;
                }
            }
        }

        if (SUCCESS == status && (0 != HeapSize(heap) || 1 != HeapIsEmpty(heap)))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapRemove - remove root repeatedly", status);

    return (status);
}

static int TestRemoveAllDuplicates(void)
{
    heap_t* heap = NULL;
    void* removed = NULL;

    int values[] = {5, 2, 2, 7, 2, 1, 2, 9, 2, 3};
    int expected[] = {1, 3, 5, 7, 9};

    int target = 2;

    size_t values_size = sizeof(values) / sizeof(values[0]);
    size_t expected_size = sizeof(expected) / sizeof(expected[0]);
    size_t duplicate_count = 5;
    size_t i = 0;

    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        if (SUCCESS != FillHeap(heap, values, values_size))
        {
            status = FAIL;
        }

        for (i = 0; SUCCESS == status && i < duplicate_count; ++i)
        {
            removed = HeapRemove(heap, &target, IsMatchInt);

            if (NULL == removed || 2 != *(int*) removed)
            {
                status = FAIL;
            }
        }

        if (SUCCESS == status && NULL != HeapRemove(heap, &target, IsMatchInt))
        {
            status = FAIL;
        }

        if (expected_size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, expected_size))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("HeapRemove - remove all duplicates", status);

    return (status);
}

static int TestLargeStress(void)
{
    heap_t* heap = NULL;

    int values[100];
    int expected[100];

    size_t i = 0;
    size_t size = sizeof(values) / sizeof(values[0]);

    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        for (i = 0; i < size; ++i)
        {
            values[i] = (int) (size - i);
            expected[i] = (int) (i + 1);
        }

        if (SUCCESS != FillHeap(heap, values, size))
        {
            status = FAIL;
        }

        if (size != HeapSize(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && 1 != *(int*) HeapPeek(heap))
        {
            status = FAIL;
        }

        if (SUCCESS == status && SUCCESS != ValidatePopOrder(heap, expected, size))
        {
            status = FAIL;
        }

        if (SUCCESS == status && (0 != HeapSize(heap) || 1 != HeapIsEmpty(heap)))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("Heap - large stress test", status);

    return (status);
}

static int TestMixedOperationsStress(void)
{
    enum
    {
        ITEM_COUNT = 128,
        OPERATION_COUNT = 5000
    };

    heap_t* heap = NULL;
    void* removed = NULL;
    void* current = NULL;

    int values[ITEM_COUNT];
    int active[ITEM_COUNT];

    unsigned long seed = 123456789UL;

    size_t index = 0;
    size_t i = 0;
    size_t operation = 0;
    size_t reference_size = 0;
    size_t min_index = 0;

    int found_min = 0;
    int previous = 0;
    int has_previous = 0;
    int status = SUCCESS;

    heap = HeapCreate(INITIAL_CAPACITY, CompareInts, NULL);
    if (NULL == heap)
    {
        status = FAIL;
    }
    else
    {
        for (i = 0; i < ITEM_COUNT; ++i)
        {
            values[i] = (int) (i * 17 + 3);
            active[i] = 0;
        }

        for (operation = 0; SUCCESS == status && operation < OPERATION_COUNT; ++operation)
        {
            seed = seed * 1103515245UL + 12345UL;
            index = (size_t) (seed % ITEM_COUNT);

            seed = seed * 1103515245UL + 12345UL;

            switch (seed % 3)
            {
                case 0:
                    if (0 == active[index])
                    {
                        if (SUCCESS != HeapPush(heap, &values[index]))
                        {
                            status = FAIL;
                        }
                        else
                        {
                            active[index] = 1;
                        }
                    }
                    else
                    {
                        removed = HeapRemove(heap, &values[index], IsMatchInt);

                        if (&values[index] != removed)
                        {
                            status = FAIL;
                        }
                        else
                        {
                            active[index] = 0;
                        }
                    }

                    break;

                case 1:
                    if (1 == active[index])
                    {
                        removed = HeapRemove(heap, &values[index], IsMatchInt);

                        if (&values[index] != removed)
                        {
                            status = FAIL;
                        }
                        else
                        {
                            active[index] = 0;
                        }
                    }
                    else
                    {
                        if (SUCCESS != HeapPush(heap, &values[index]))
                        {
                            status = FAIL;
                        }
                        else
                        {
                            active[index] = 1;
                        }
                    }

                    break;

                case 2:
                    if (0 == HeapIsEmpty(heap))
                    {
                        found_min = 0;

                        for (i = 0; i < ITEM_COUNT; ++i)
                        {
                            if (1 == active[i] && (0 == found_min || values[i] < values[min_index]))
                            {
                                min_index = i;
                                found_min = 1;
                            }
                        }

                        current = HeapPeek(heap);

                        if (0 == found_min || &values[min_index] != current)
                        {
                            status = FAIL;
                        }
                        else
                        {
                            HeapPop(heap);
                            active[min_index] = 0;
                        }
                    }
                    else
                    {
                        if (SUCCESS != HeapPush(heap, &values[index]))
                        {
                            status = FAIL;
                        }
                        else
                        {
                            active[index] = 1;
                        }
                    }

                    break;
            }

            reference_size = 0;
            found_min = 0;

            for (i = 0; i < ITEM_COUNT; ++i)
            {
                if (1 == active[i])
                {
                    ++reference_size;

                    if (0 == found_min || values[i] < values[min_index])
                    {
                        min_index = i;
                        found_min = 1;
                    }
                }
            }

            if (reference_size != HeapSize(heap))
            {
                status = FAIL;
            }

            if ((0 == reference_size) != HeapIsEmpty(heap))
            {
                status = FAIL;
            }

            if (0 < reference_size)
            {
                current = HeapPeek(heap);

                if (&values[min_index] != current)
                {
                    status = FAIL;
                }
            }
        }

        while (SUCCESS == status && 0 == HeapIsEmpty(heap))
        {
            current = HeapPeek(heap);

            if (NULL == current)
            {
                status = FAIL;
            }
            else if (has_previous && *(int*) current < previous)
            {
                status = FAIL;
            }
            else
            {
                previous = *(int*) current;
                has_previous = 1;

                HeapPop(heap);
            }
        }

        if (SUCCESS == status && (0 != HeapSize(heap) || 1 != HeapIsEmpty(heap)))
        {
            status = FAIL;
        }

        HeapDestroy(heap);
        heap = NULL;
    }

    PrintTestResult("Heap - mixed operations model stress", status);

    return (status);
}

/***************** Utility Functions *****************/

static int CompareInts(const void* val1, const void* val2, void* param)
{
    int first = 0;
    int second = 0;

    (void) param;

    first = *(const int*) val1;
    second = *(const int*) val2;

    if (first < second)
    {
        return (-1);
    }

    if (first > second)
    {
        return (1);
    }

    return (0);
}

static int IsMatchInt(const void* val1, const void* val2)
{
    return (*(const int*) val1 == *(const int*) val2);
}

static int FillHeap(heap_t* heap, int* values, size_t size)
{
    size_t i = 0;

    for (i = 0; i < size; ++i)
    {
        if (SUCCESS != HeapPush(heap, &values[i]))
        {
            return (FAIL);
        }
    }

    return (SUCCESS);
}

static int ValidatePopOrder(heap_t* heap, const int* expected, size_t expected_size)
{
    size_t i = 0;
    int current = 0;

    for (i = 0; i < expected_size; ++i)
    {
        if (HeapIsEmpty(heap))
        {
            return (FAIL);
        }

        current = *(int*) HeapPeek(heap);

        if (expected[i] != current)
        {
            printf(RED "    Expected: %d | Received: %d | Index: %lu\n" RESET, expected[i], current,
                   (unsigned long) i);

            return (FAIL);
        }

        HeapPop(heap);
    }

    if (0 == HeapIsEmpty(heap))
    {
        return (FAIL);
    }

    return (SUCCESS);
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