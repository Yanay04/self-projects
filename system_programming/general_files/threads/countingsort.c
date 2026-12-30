/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdlib.h> /* malloc, calloc */
#include <pthread.h> /* pthread_create */
#include <stdio.h> /* FILE */

#define CACHE_LINE (sizeof(size_t))
#define DICT_PATH ("/usr/share/dict/words")

typedef struct 
{
    int* arr;
    size_t size;
    size_t max;
    size_t aligned_max_size;
    int* range_indexes;
    int** threads_count_arr;
    size_t num_of_threads;

}count_context_t;

typedef struct 
{
   size_t index;
}thread_param_t;

count_context_t g_count_context;

size_t GetAlignedSize(size_t size);
void* ThreadFunc(void* range);
int InitContext(count_context_t* context, size_t num_of_threads,int arr[],size_t max, size_t size);
void SumCountArrs(int* main_thread_count);
void CalcRange();
size_t CalculateNumOfThreads();
char* ReadFile(const char* path,size_t* outer_size);
int* BuildBigBuffer(const char* base, size_t base_size, size_t copies, size_t* out_size);
int* PrepareDictionaryData(const char* path, size_t copies, size_t* out_size);
                           
void countingSort(int arr[], size_t size, size_t num_of_threads)
{
    size_t max = 0;
    int* output = NULL;
    int* count;
    pthread_t* threads_arr = NULL;
    int i = 0;
    size_t* indexes = (size_t*)malloc(sizeof(size_t) * num_of_threads);

    if (size <= 1)
    {
        free(indexes);
        return;
    }

    max = arr[0];

    for (i = 1; i < size; i++) 
    {
        if (arr[i] > max) 
        {
            max = arr[i];
        }
    }

    count = (int *)calloc(GetAlignedSize(max + 1), sizeof(int));

    if (count == NULL)
    {
        free(indexes);
        indexes = NULL;
        return;
    }

    threads_arr = (pthread_t*)malloc(num_of_threads * sizeof(pthread_t*));
    if (NULL == threads_arr)
    {
        free(count);
        count = NULL;
        free(indexes);
        indexes = NULL;
        return;
    }

    if (0 != InitContext(&g_count_context, num_of_threads, arr, max, size))
    {
        free(count);
        count = NULL;
        free(threads_arr);
        threads_arr = NULL;
        free(indexes);
        indexes = NULL;
        return;
    }

    CalcRange();
    for (i = 0; i < g_count_context.num_of_threads; i++) 
    {
        indexes[i] = i * 2;
        pthread_create(&threads_arr[i], NULL, ThreadFunc, &indexes[i]);
    }

    for (i = 0; i < g_count_context.num_of_threads; i++) 
    {
        pthread_join(threads_arr[i], NULL);
    }

    SumCountArrs(count);

    /* Linear stage */

    for (i = 1; i < g_count_context.aligned_max_size; i++)
    {
        count[i] += count[i - 1];
    }

    output = (int *)malloc(size * sizeof(int));
    if (output == NULL)
    {
        free(count);
        count = NULL;
        free(threads_arr);
        threads_arr = NULL;
        free(indexes);
        indexes = NULL;
        free(g_count_context.range_indexes);
        g_count_context.range_indexes = NULL;
        free(g_count_context.threads_count_arr);
        g_count_context.threads_count_arr = NULL;
        return;
    }

    for (i = size; i != 0; i--)
    {
        output[count[arr[i - 1]] - 1] = arr[i - 1];
        count[arr[i - 1]]--;
    }

    for (i = 0; i < size; i++)
    {
        arr[i] = output[i];
    }

        free(count);
        count = NULL;
        free(output);
        output = NULL;
        free(threads_arr);
        threads_arr = NULL;
        free(indexes);
        indexes = NULL;
        free(g_count_context.range_indexes);
        g_count_context.range_indexes = NULL;
        free(g_count_context.threads_count_arr);
        g_count_context.threads_count_arr = NULL;
}

size_t GetAlignedSize(size_t size)
{
    size_t size_in_bytes = (size * 32);
    size_t aligned_size = (size_in_bytes + (CACHE_LINE - (size_in_bytes % CACHE_LINE))) / 32;

    return (aligned_size);
}

void* ThreadFunc(void* index)
{
    size_t i = 0;
    size_t start = *(size_t*)index;
    size_t end = start + 1;
    int* count = NULL;
    size_t max = g_count_context.max;
    int* arr = g_count_context.arr;

    count = (int *)calloc(GetAlignedSize(max + 1), sizeof(int));
    if (count == NULL) 
    {
        return (NULL);
    }

    for (i = g_count_context.range_indexes[start]; i < g_count_context.range_indexes[end]; i++) 
    {
        count[arr[i]]++;
    }

    g_count_context.threads_count_arr[(start / 2)] = count;

    return (count);
}

int InitContext(count_context_t* context, size_t num_of_threads,int arr[],size_t max, size_t size)
{
    context->aligned_max_size = GetAlignedSize(max + 1);
    context->arr = arr;
    context->num_of_threads = num_of_threads;
    context->max = max;
    context->size = size;
    context->range_indexes = (int*)malloc(num_of_threads * 2 * sizeof(int*));

    if (NULL == context->range_indexes)
    {
        return (1);
    }

    context->threads_count_arr =(int**)malloc(g_count_context.num_of_threads * sizeof(int*));

    if (NULL == context->threads_count_arr)
    {
        return (1);
    }
    return (0);
}

void CalcRange()
{
    size_t chunk = g_count_context.size / g_count_context.num_of_threads;
    size_t remainder = g_count_context.size % g_count_context.num_of_threads;
    size_t start = 0;
    size_t t = 0;
    size_t end = 0;

    for (t = 0; t < g_count_context.num_of_threads; t++)
    {
        end = start + chunk + ((t < remainder) ? 1 : 0);
        g_count_context.range_indexes[t * 2] = start;
        g_count_context.range_indexes[t * 2 + 1] = end;
        start = end;
    }
}

void SumCountArrs(int* main_thread_count)
{
    int i = 0;
    int j = 0;
    int* count_arr_iter = NULL;
    for (i = 0; i < g_count_context.num_of_threads; i++)
    {
        count_arr_iter = g_count_context.threads_count_arr[i];
        for (j = 0; j <= g_count_context.max; j++)
        {
            main_thread_count[j] += count_arr_iter[j];
        }
        free (count_arr_iter);
        count_arr_iter = NULL;
    }
}

char* ReadFile(const char* path,size_t* outer_size)
{
    FILE* file;
    size_t file_size = 0;
    char* buffer = NULL;

    file = fopen(path, "r");
    if (NULL == file) 
    {
        return (NULL);
    }

    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    buffer = (char*)malloc(file_size);
    if (NULL == buffer) 
    {
        fclose(file);
        return (NULL);
    }

    if(file_size != fread(buffer, sizeof(char), file_size, file)) 
    {
        free(buffer);
        buffer = NULL;
        fclose(file);
        return (NULL);
    };

    *outer_size = file_size;
    fclose(file);

    return (buffer);
}

int* BuildBigBuffer(const char* base, size_t base_size, size_t copies, size_t* out_size)
{
    int* arr = NULL;
    size_t i = 0;
    size_t j = 0;

    arr = (int*)malloc(base_size * copies * sizeof(int));
    if (NULL == arr) 
    {
        return (NULL);
    }

    for (i = 0; i < copies; i++) 
    {
        for (j = 0; j < base_size; j++) 
        {
            arr[(i * base_size) + j] = (int)((unsigned char)base[j]); 
        }
    }

    *out_size = base_size * copies;

    return (arr);
}

int* PrepareDictionaryData(const char* path, size_t copies, size_t* out_size)
{
    char* buffer = NULL;
    int* arr = NULL;
    size_t file_size = 0;

    buffer = ReadFile(path, &file_size);
    if (NULL == buffer) 
    {
        return (NULL);
    }

    arr = BuildBigBuffer(buffer, file_size, copies, out_size);
    if (NULL == arr) 
    {
        free(buffer);
        buffer = NULL;

        return (NULL);
    }

    free(buffer);

    return (arr);
}