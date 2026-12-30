/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <stdio.h>  /* printf */
#include <stdlib.h> /* rand, srand, qsort */
#include <time.h>   /* clock, clock_t */

#include "sort.h" /* sort API */

#define SIZE 5000
#define RANGE 100000

#define SLL_DEMO_SIZE 10

struct sll_node
{
    void* data;
    struct sll_node* next;
};

static void PrintResult(const char* test_name, int condition);
static int CompareInt(const void* data1, const void* data2, void* param);
static int CompareIntToLib(const void* data1, const void* data2);
static int IsSorted(int* arr, size_t size);
static void FillRandomArray(int* arr, size_t size);
static void CopyArray(int* dest, int* src, size_t size);
static int ArraysEqual(const int* arr1, const int* arr2, size_t size);

static sll_iterator_t BuildRawList(struct sll_node* nodes, int* values, size_t size);
static void PrintRawList(sll_iterator_t head);
static int CompareListToArray(sll_iterator_t head, const int* arr, size_t size);

static int TestBubbleSort(void);
static int TestSelectionSort(void);
static int TestInsertionSort(void);
static int TestCountingSort(void);
static int TestRadixSort(void);
static int TestMergeSort(void);
static int TestQuickSort(void);
static int TestBinarySearch(void);
static int TestSLLMergeSort(void);
static int TestHeapSort(void);

int main(void)
{
    int failed = 0;

    srand((unsigned int) time(NULL));

    failed += TestBubbleSort();
    printf("\n");
    failed += TestSelectionSort();
    printf("\n");
    failed += TestInsertionSort();
    printf("\n");
    failed += TestCountingSort();
    printf("\n");
    failed += TestRadixSort();
    printf("\n");
    failed += TestMergeSort();
    printf("\n");
    failed += TestQuickSort();
    printf("\n");
    failed += TestBinarySearch();
    printf("\n");
    failed += TestSLLMergeSort();
    printf("\n");
    failed += TestHeapSort();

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

static int TestBubbleSort(void)
{
    int failed = 0;
    int arr[SIZE] = {0};
    int qsort_arr[SIZE] = {0};
    clock_t start = 0;
    clock_t end = 0;
    double my_time = 0;
    double qsort_time = 0;

    FillRandomArray(arr, SIZE);
    CopyArray(qsort_arr, arr, SIZE);

    start = clock();
    BubbleSort(arr, SIZE, sizeof(int), CompareInt, NULL);
    end = clock();
    my_time = ((double) (end - start)) / CLOCKS_PER_SEC;

    start = clock();
    qsort(qsort_arr, SIZE, sizeof(int), CompareIntToLib);
    end = clock();
    qsort_time = ((double) (end - start)) / CLOCKS_PER_SEC;

    PrintResult("BubbleSort functional test", IsSorted(arr, SIZE));
    failed += (0 == IsSorted(arr, SIZE));

    printf("BubbleSort time: %.6f sec | qsort time: %.6f sec\n", my_time, qsort_time);

    return (failed);
}

static int TestSelectionSort(void)
{
    int failed = 0;
    int arr[SIZE] = {0};
    int qsort_arr[SIZE] = {0};
    clock_t start = 0;
    clock_t end = 0;
    double my_time = 0;
    double qsort_time = 0;

    FillRandomArray(arr, SIZE);
    CopyArray(qsort_arr, arr, SIZE);

    start = clock();
    SelectionSort(arr, SIZE, sizeof(int), CompareInt, NULL);
    end = clock();
    my_time = ((double) (end - start)) / CLOCKS_PER_SEC;

    start = clock();
    qsort(qsort_arr, SIZE, sizeof(int), CompareIntToLib);
    end = clock();
    qsort_time = ((double) (end - start)) / CLOCKS_PER_SEC;

    PrintResult("SelectionSort functional test", IsSorted(arr, SIZE));
    failed += (0 == IsSorted(arr, SIZE));

    printf("SelectionSort time: %.6f sec | qsort time: %.6f sec\n", my_time, qsort_time);

    return (failed);
}

static int TestInsertionSort(void)
{
    int failed = 0;
    int arr[SIZE] = {0};
    int qsort_arr[SIZE] = {0};
    clock_t start = 0;
    clock_t end = 0;
    double my_time = 0;
    double qsort_time = 0;

    FillRandomArray(arr, SIZE);
    CopyArray(qsort_arr, arr, SIZE);

    start = clock();
    InsertionSort(arr, SIZE, sizeof(int), CompareInt, NULL);
    end = clock();
    my_time = ((double) (end - start)) / CLOCKS_PER_SEC;

    start = clock();
    qsort(qsort_arr, SIZE, sizeof(int), CompareIntToLib);
    end = clock();
    qsort_time = ((double) (end - start)) / CLOCKS_PER_SEC;

    PrintResult("InsertionSort functional test", IsSorted(arr, SIZE));
    failed += (0 == IsSorted(arr, SIZE));

    printf("InsertionSort time: %.6f sec | qsort time: %.6f sec\n", my_time, qsort_time);

    return (failed);
}

static int TestCountingSort(void)
{
    int failed = 0;
    int arr[SIZE] = {0};
    int qsort_arr[SIZE] = {0};
    clock_t start = 0;
    clock_t end = 0;
    double my_time = 0;
    double qsort_time = 0;
    size_t i = 0;

    for (i = 0; i < SIZE; ++i)
    {
        arr[i] = (rand() % 100) + 1;
    }

    CopyArray(qsort_arr, arr, SIZE);

    start = clock();
    CountingSort(arr, SIZE);
    end = clock();

    my_time = (double) (end - start) / CLOCKS_PER_SEC;

    start = clock();
    qsort(qsort_arr, SIZE, sizeof(int), CompareIntToLib);
    end = clock();

    qsort_time = (double) (end - start) / CLOCKS_PER_SEC;

    PrintResult("CountingSort functional test", IsSorted(arr, SIZE));
    failed += (!IsSorted(arr, SIZE));

    printf("CountingSort time: %.6f sec | qsort time: %.6f sec\n", my_time, qsort_time);

    return (failed);
}

static int TestRadixSort(void)
{
    int failed = 0;
    int arr[SIZE] = {0};
    int qsort_arr[SIZE] = {0};
    clock_t start = 0;
    clock_t end = 0;
    double my_time = 0;
    double qsort_time = 0;
    size_t i = 0;

    for (i = 0; i < SIZE; ++i)
    {
        arr[i] = 1000000 + (rand() % 9000000);
    }

    CopyArray(qsort_arr, arr, SIZE);

    start = clock();
    RadixSort(arr, SIZE);
    end = clock();

    my_time = (double) (end - start) / CLOCKS_PER_SEC;

    start = clock();
    qsort(qsort_arr, SIZE, sizeof(int), CompareIntToLib);
    end = clock();

    qsort_time = (double) (end - start) / CLOCKS_PER_SEC;

    PrintResult("RadixSort functional test", IsSorted(arr, SIZE));
    failed += (!IsSorted(arr, SIZE));

    printf("RadixSort time: %.6f sec | qsort time: %.6f sec\n", my_time, qsort_time);

    return (failed);
}

static int TestMergeSort(void)
{
    int failed = 0;
    int condition = 1;

    int arr[SIZE] = {0};
    int qsort_arr[SIZE] = {0};

    int duplicates[] = {5, 2, 5, 1, 2, 5, 3, 3, 1};
    int expected_duplicates[] = {1, 1, 2, 2, 3, 3, 5, 5, 5};

    int sorted[] = {1, 2, 3, 4, 5, 6};

    int reversed[] = {6, 5, 4, 3, 2, 1};
    int expected_reversed[] = {1, 2, 3, 4, 5, 6};

    int single[] = {42};

    size_t duplicates_size = sizeof(duplicates) / sizeof(duplicates[0]);
    size_t sorted_size = sizeof(sorted) / sizeof(sorted[0]);
    size_t reversed_size = sizeof(reversed) / sizeof(reversed[0]);

    clock_t start = 0;
    clock_t end = 0;

    double my_time = 0;
    double qsort_time = 0;

    FillRandomArray(arr, SIZE);
    CopyArray(qsort_arr, arr, SIZE);

    start = clock();
    MergeSort(arr, SIZE, sizeof(int), CompareInt, NULL);
    end = clock();
    my_time = (double) (end - start) / CLOCKS_PER_SEC;

    start = clock();
    qsort(qsort_arr, SIZE, sizeof(int), CompareIntToLib);
    end = clock();
    qsort_time = (double) (end - start) / CLOCKS_PER_SEC;

    condition &= IsSorted(arr, SIZE);
    condition &= ArraysEqual(arr, qsort_arr, SIZE);

    MergeSort(duplicates, duplicates_size, sizeof(int), CompareInt, NULL);
    condition &= ArraysEqual(duplicates, expected_duplicates, duplicates_size);

    MergeSort(sorted, sorted_size, sizeof(int), CompareInt, NULL);
    condition &= IsSorted(sorted, sorted_size);

    MergeSort(reversed, reversed_size, sizeof(int), CompareInt, NULL);
    condition &= ArraysEqual(reversed, expected_reversed, reversed_size);

    MergeSort(single, 1, sizeof(int), CompareInt, NULL);
    condition &= (42 == single[0]);

    MergeSort(NULL, 0, sizeof(int), CompareInt, NULL);

    PrintResult("MergeSort functional test", condition);
    failed += (!condition);

    printf("MergeSort time: %.6f sec | qsort time: %.6f sec\n", my_time, qsort_time);

    return (failed);
}

static int TestQuickSort(void)
{
    int failed = 0;
    int condition = 1;

    int arr[SIZE] = {0};
    int qsort_arr[SIZE] = {0};

    int duplicates[] = {5, 2, 5, 1, 2, 5, 3, 3, 1};
    int expected_duplicates[] = {1, 1, 2, 2, 3, 3, 5, 5, 5};

    int sorted[] = {1, 2, 3, 4, 5, 6};

    int reversed[] = {6, 5, 4, 3, 2, 1};
    int expected_reversed[] = {1, 2, 3, 4, 5, 6};

    int single[] = {42};

    size_t duplicates_size = sizeof(duplicates) / sizeof(duplicates[0]);
    size_t sorted_size = sizeof(sorted) / sizeof(sorted[0]);
    size_t reversed_size = sizeof(reversed) / sizeof(reversed[0]);

    clock_t start = 0;
    clock_t end = 0;

    double my_time = 0;
    double qsort_time = 0;

    FillRandomArray(arr, SIZE);
    CopyArray(qsort_arr, arr, SIZE);

    start = clock();
    QuickSort(arr, SIZE, sizeof(int), CompareInt, NULL);
    end = clock();
    my_time = (double) (end - start) / CLOCKS_PER_SEC;

    start = clock();
    qsort(qsort_arr, SIZE, sizeof(int), CompareIntToLib);
    end = clock();
    qsort_time = (double) (end - start) / CLOCKS_PER_SEC;

    condition &= IsSorted(arr, SIZE);
    condition &= ArraysEqual(arr, qsort_arr, SIZE);

    QuickSort(duplicates, duplicates_size, sizeof(int), CompareInt, NULL);
    condition &= ArraysEqual(duplicates, expected_duplicates, duplicates_size);

    QuickSort(sorted, sorted_size, sizeof(int), CompareInt, NULL);
    condition &= IsSorted(sorted, sorted_size);

    QuickSort(reversed, reversed_size, sizeof(int), CompareInt, NULL);
    condition &= ArraysEqual(reversed, expected_reversed, reversed_size);

    QuickSort(single, 1, sizeof(int), CompareInt, NULL);
    condition &= (42 == single[0]);

    QuickSort(NULL, 0, sizeof(int), CompareInt, NULL);

    PrintResult("QuickSort functional test", condition);
    failed += (!condition);

    printf("QuickSort time: %.6f sec | qsort time: %.6f sec\n", my_time, qsort_time);

    return (failed);
}

static int TestBinarySearch(void)
{
    int failed = 0;

    int arr[] = {1, 3, 5, 7, 9, 11, 13, 15, 17, 19};

    int condition = 1;

    condition &= (0 == BinarySearchIterative(arr, 10, 1));
    condition &= (4 == BinarySearchIterative(arr, 10, 9));
    condition &= (9 == BinarySearchIterative(arr, 10, 19));
    condition &= (-1 == BinarySearchIterative(arr, 10, 6));
    condition &= (-1 == BinarySearchIterative(arr, 10, 20));

    condition &= (0 == BinarySearchRec(arr, 10, 1));
    condition &= (4 == BinarySearchRec(arr, 10, 9));
    condition &= (9 == BinarySearchRec(arr, 10, 19));
    condition &= (-1 == BinarySearchRec(arr, 10, 6));
    condition &= (-1 == BinarySearchRec(arr, 10, 20));

    PrintResult("Binary Search functional test", condition);
    failed += (!condition);

    return (failed);
}

static int TestSLLMergeSort(void)
{
    int failed = 0;
    int condition = 1;

    int demo_values[SLL_DEMO_SIZE] = {54, 12, 91, 8, 33, 71, 4, 45, 19, 62};
    int expected_demo[SLL_DEMO_SIZE] = {4, 8, 12, 19, 33, 45, 54, 62, 71, 91};
    struct sll_node demo_nodes[SLL_DEMO_SIZE];
    sll_iterator_t demo_head = NULL;

    int list_values[SIZE] = {0};
    int quick_arr[SIZE] = {0};
    struct sll_node nodes[SIZE];
    sll_iterator_t head = NULL;

    clock_t start = 0;
    clock_t end = 0;
    double sll_time = 0;
    double quick_time = 0;

    printf("==================================================\n");
    printf("              SLL MERGE SORT TEST\n");
    printf("==================================================\n\n");

    demo_head = BuildRawList(demo_nodes, demo_values, SLL_DEMO_SIZE);

    printf("Original list:\n");
    PrintRawList(demo_head);

    demo_head = SLLMergeSort(demo_head, CompareInt, NULL);

    printf("\nSorted list:\n");
    PrintRawList(demo_head);

    condition &= CompareListToArray(demo_head, expected_demo, SLL_DEMO_SIZE);

    FillRandomArray(list_values, SIZE);
    CopyArray(quick_arr, list_values, SIZE);

    head = BuildRawList(nodes, list_values, SIZE);

    start = clock();
    head = SLLMergeSort(head, CompareInt, NULL);
    end = clock();

    sll_time = (double) (end - start) / CLOCKS_PER_SEC;

    start = clock();
    QuickSort(quick_arr, SIZE, sizeof(int), CompareInt, NULL);
    end = clock();

    quick_time = (double) (end - start) / CLOCKS_PER_SEC;

    condition &= CompareListToArray(head, quick_arr, SIZE);

    printf("\n");
    PrintResult("SLL MergeSort functional test", condition);
    failed += (0 == condition);

    printf("SLL MergeSort time: %.6f sec | QuickSort time: %.6f sec\n", sll_time, quick_time);

    printf("Result matches QuickSort: %s\n", condition ? "YES" : "NO");

    printf("==================================================\n");

    return (failed);
}

static int TestHeapSort(void)

{
    int failed = 0;

    int arr[SIZE] = {0};

    int qsort_arr[SIZE] = {0};

    clock_t start = 0;

    clock_t end = 0;

    double my_time = 0;

    double qsort_time = 0;

    printf("==================================================\n");
    printf("              HEAP SORT TEST\n");
    printf("==================================================\n\n");

    FillRandomArray(arr, SIZE);

    CopyArray(qsort_arr, arr, SIZE);



    start = clock();

    HeapSort(arr, SIZE);

    end = clock();

    my_time = ((double) (end - start)) / CLOCKS_PER_SEC;



    start = clock();

    qsort(qsort_arr, SIZE, sizeof(int), CompareIntToLib);

    end = clock();

    qsort_time = ((double) (end - start)) / CLOCKS_PER_SEC;



    PrintResult("HeapSort functional test", IsSorted(arr, SIZE));

    failed += (0 == IsSorted(arr, SIZE));



    printf("HeapSort time: %.6f sec | qsort time: %.6f sec\n", my_time, qsort_time);



    return (failed);

}


static int CompareInt(const void* data1, const void* data2, void* param)
{
    int num1 = *(const int*) data1;
    int num2 = *(const int*) data2;
    (void) param;

    return (num1 - num2);
}

static int CompareIntToLib(const void* data1, const void* data2)
{
    int num1 = *(const int*) data1;
    int num2 = *(const int*) data2;

    return (num1 - num2);
}

static int ArraysEqual(const int* arr1, const int* arr2, size_t size)
{
    size_t i = 0;

    for (i = 0; i < size; ++i)
    {
        if (arr1[i] != arr2[i])
        {
            return (0);
        }
    }

    return (1);
}

static int IsSorted(int* arr, size_t size)
{
    size_t i = 0;

    for (i = 0; i + 1 < size; ++i)
    {
        if (arr[i] > arr[i + 1])
        {
            return (0);
        }
    }

    return (1);
}

static void FillRandomArray(int* arr, size_t size)
{
    size_t i = 0;

    for (i = 0; i < size; ++i)
    {
        arr[i] = rand() % RANGE;
    }
}

static void CopyArray(int* dest, int* src, size_t size)
{
    size_t i = 0;

    for (i = 0; i < size; ++i)
    {
        dest[i] = src[i];
    }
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

static sll_iterator_t BuildRawList(struct sll_node* nodes, int* values, size_t size)
{
    size_t i = 0;

    if (0 == size)
    {
        return (NULL);
    }

    for (i = 0; i < size; ++i)
    {
        nodes[i].data = &values[i];

        if (i + 1 < size)
        {
            nodes[i].next = &nodes[i + 1];
        }
        else
        {
            nodes[i].next = NULL;
        }
    }

    return (&nodes[0]);
}

static void PrintRawList(sll_iterator_t head)
{
    sll_iterator_t runner = head;

    while (NULL != runner)
    {
        printf("%d", *(int*) runner->data);

        if (NULL != runner->next)
        {
            printf(" -> ");
        }

        runner = runner->next;
    }

    printf(" -> NULL\n");
}

static int CompareListToArray(sll_iterator_t head, const int* arr, size_t size)
{
    size_t i = 0;
    sll_iterator_t runner = head;

    while (NULL != runner && i < size)
    {
        if (*(int*) runner->data != arr[i])
        {
            return (0);
        }

        runner = runner->next;
        ++i;
    }

    return (size == i && NULL == runner);
}