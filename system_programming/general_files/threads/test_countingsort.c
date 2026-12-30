/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SUCCESS (0)
#define FAIL (1)
#define DICT_PATH "/usr/share/dict/words"
#define DICT_COPIES (50)

void countingSort(int arr[], size_t size, size_t num_of_threads);
int* PrepareDictionaryData(const char* path, size_t copies, size_t* out_size);

static int CompareInts(const void* a, const void* b);
static int IsSorted(const int* arr, size_t size);
static void RunCase(const char* name, int* arr, size_t size, size_t num_of_threads);
static void RunTimedRandomCase(size_t size, size_t max_val, size_t num_of_threads);
static int TestCountingSort(const int* source, size_t size, size_t num_of_threads);
static void RunDictionaryBenchmark(void);

int main(void)
{
    int empty_arr[1] = { 0 };
    int single_arr[1] = { 42 };
    int sorted_arr[6] = { 1, 2, 3, 4, 5, 6 };
    int reverse_arr[6] = { 6, 5, 4, 3, 2, 1 };
    int dup_arr[8] = { 4, 1, 4, 2, 2, 8, 0, 1 };

    printf("=== Correctness tests ===\n");
    RunCase("empty (size 0)", empty_arr, 0, 2);
    RunCase("single element", single_arr, 1, 2);
    RunCase("already sorted", sorted_arr, 6, 2);
    RunCase("reverse sorted", reverse_arr, 6, 2);
    RunCase("with duplicates", dup_arr, 8, 2);

    printf("\n=== Timing tests ===\n");
    RunTimedRandomCase(1000, 1000, 1);
    RunTimedRandomCase(1000, 1000, 2);
    RunTimedRandomCase(1000, 1000, 3);
    RunTimedRandomCase(1000, 1000, 4);
    RunTimedRandomCase(100000, 10000, 1);
    RunTimedRandomCase(100000, 10000, 2);
    RunTimedRandomCase(100000, 10000, 3);
    RunTimedRandomCase(100000, 10000, 4);
    RunTimedRandomCase(1000000, 100000, 4);

    RunDictionaryBenchmark();

    return (SUCCESS);
}

static int CompareInts(const void* a, const void* b)
{
    return (*(const int*)a - *(const int*)b);
}

static int IsSorted(const int* arr, size_t size)
{
    size_t i = 0;

    for (i = 1; i < size; i++)
    {
        if (arr[i - 1] > arr[i])
        {
            return (FAIL);
        }
    }

    return (SUCCESS);
}

static void RunCase(const char* name, int* arr, size_t size, size_t num_of_threads)
{
    int* expected = NULL;

    if (size > 0)
    {
        expected = (int*)malloc(size * sizeof(int));
        memcpy(expected, arr, size * sizeof(int));
        qsort(expected, size, sizeof(int), CompareInts);
    }

    countingSort(arr, size, num_of_threads);

    if (SUCCESS != IsSorted(arr, size))
    {
        printf("[FAIL] %-20s -> output not sorted\n", name);
    }
    else if (NULL != expected && 0 != memcmp(arr, expected, size * sizeof(int)))
    {
        printf("[FAIL] %-20s -> sorted but does not match expected multiset\n", name);
    }
    else
    {
        printf("[PASS] %-20s\n", name);
    }

    free(expected);
}

static void RunTimedRandomCase(size_t size, size_t max_val, size_t num_of_threads)
{
    int* arr = (int*)malloc(size * sizeof(int));
    size_t i = 0;
    clock_t start = 0;
    clock_t end = 0;
    double elapsed_ms = 0.0;

    srand(1);
    for (i = 0; i < size; i++)
    {
        arr[i] = rand() % (int)(max_val + 1);
    }

    start = clock();
    countingSort(arr, size, num_of_threads);
    end = clock();
    elapsed_ms = ((double)(end - start) / CLOCKS_PER_SEC) * 1000.0;

    printf("size=%-8lu max_val=%-8lu threads=%-2lu -> %s, %.3f ms\n",
           (unsigned long)size, (unsigned long)max_val, (unsigned long)num_of_threads,
           (SUCCESS == IsSorted(arr, size)) ? "sorted OK" : "SORT FAILED",
           elapsed_ms);

    free(arr);
}

static int TestCountingSort(const int* source, size_t size, size_t num_of_threads)
{
    int* copy = (int*)malloc(size * sizeof(int));
    struct timespec start;
    struct timespec end;
    double elapsed_ms = 0.0;
    int status = FAIL;

    memcpy(copy, source, size * sizeof(int));

    clock_gettime(CLOCK_MONOTONIC, &start);
    countingSort(copy, size, num_of_threads);
    clock_gettime(CLOCK_MONOTONIC, &end);

    elapsed_ms = ((double)(end.tv_sec - start.tv_sec) * 1000.0) +
                 ((double)(end.tv_nsec - start.tv_nsec) / 1000000.0);

    status = IsSorted(copy, size);

    printf("letters=%-10lu threads=%-2lu -> %s, %.3f ms (wall clock)\n",
           (unsigned long)size, (unsigned long)num_of_threads,
           (SUCCESS == status) ? "sorted OK" : "SORT FAILED",
           elapsed_ms);

    free(copy);

    return (status);
}

static void RunDictionaryBenchmark(void)
{
    size_t dict_size = 0;
    int* dict_arr = NULL;
    size_t thread_counts[4] = { 1, 2, 4, 6 };
    size_t i = 0;

    printf("\n=== Dictionary benchmark ===\n");

    dict_arr = PrepareDictionaryData(DICT_PATH, DICT_COPIES, &dict_size);
    if (NULL == dict_arr)
    {
        printf("failed to prepare dictionary data from %s\n", DICT_PATH);
        return;
    }

    for (i = 0; i < sizeof(thread_counts) / sizeof(thread_counts[0]); i++)
    {
        TestCountingSort(dict_arr, dict_size, thread_counts[i]);
    }

    free(dict_arr);
}
