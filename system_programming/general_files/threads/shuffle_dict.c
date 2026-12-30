/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#define _POSIX_C_SOURCE (199309L)

#include <stdlib.h> /* malloc, calloc */
#include <pthread.h> /* pthread_create */
#include <stdio.h> /* FILE */
#include <string.h> /* strcmp, memcpy */
#include <time.h> /* clock_gettime */

#define DICT_PATH ("/usr/share/dict/words")
#define DICT_COPIES (30)

typedef struct
{
    char** arr;
    size_t start;
    size_t end;

} thread_param_t;
char* ReadFile(const char* path,size_t* outer_size);
char** BuildWordPointerArray(char* buffer, size_t buffer_size, size_t* out_word_count);
char** DuplicatePointerArray(char** words, size_t num_of_words, size_t copies, size_t* out_total);
int RandomCompare(const void* a, const void* b);
int SortWithThreads(char** arr, size_t total_size, size_t num_of_threads, thread_param_t** out_params);
void* SortSegmentThread(void* arg);
int StringCompare(const void* a, const void* b);
char** MergeSegments(char** arr, thread_param_t* params, size_t num_of_threads, size_t total_size);
char** PrepareShuffledWordData(const char* path, size_t copies, char** out_buffer, size_t* out_total);
int IsSortedStrings(char** arr, size_t size);

int main(void)
{
    char* buffer = NULL;
    char** dup = NULL;
    char** work = NULL;
    char** sorted = NULL;
    thread_param_t* params = NULL;
    size_t total = 0;
    size_t thread_counts[4] = { 1, 2, 6, 8 };
    size_t k = 0;
    struct timespec start;
    struct timespec end;
    double elapsed_ms = 0.0;

    dup = PrepareShuffledWordData(DICT_PATH, DICT_COPIES, &buffer, &total);
    if (NULL == dup)
    {
        printf("failed to prepare shuffled word data\n");
        return (1);
    }

    printf("total words (after duplication): %lu\n\n", (unsigned long)total);

    for (k = 0; k < sizeof(thread_counts) / sizeof(thread_counts[0]); k++)
    {
        work = (char**)malloc(total * sizeof(char*));
        if (NULL == work) 
        {
            return (1);
        }
        memcpy(work, dup, total * sizeof(char*));

        clock_gettime(CLOCK_MONOTONIC, &start);

        SortWithThreads(work, total, thread_counts[k], &params);
        sorted = MergeSegments(work, params, thread_counts[k], total);

        clock_gettime(CLOCK_MONOTONIC, &end);

        elapsed_ms = ((double)(end.tv_sec - start.tv_sec) * 1000.0) +
                     ((double)(end.tv_nsec - start.tv_nsec) / 1000000.0);

        printf("threads=%-2lu -> %s, %.3f ms (wall clock)\n",
               (unsigned long)thread_counts[k],
               IsSortedStrings(sorted, total) ? "sorted OK" : "SORT FAILED",
               elapsed_ms);

        free(params);
        params = NULL;
        free(work);
        work = NULL;
        free(sorted);
        sorted = NULL;
    }

    free(dup);
    dup = NULL;
    free(buffer);
    buffer = NULL;

    return (0);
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
    
    buffer = (char*)malloc(file_size + 1);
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

    buffer[file_size] = '\0';

    *outer_size = file_size;
    fclose(file);

    return (buffer);
}

char** BuildWordPointerArray(char* buffer, size_t buffer_size, size_t* out_word_count)
{
    char** pointers_buffer = NULL;
    size_t num_of_words = 0;
    size_t i = 0;
    size_t ptr_i = 0;
    char* start_word;
    int has_trailing_word = 0;

    if (0 == buffer_size)
    {
        return (NULL);
    }

    has_trailing_word = ('\n' != buffer[buffer_size - 1]);

   for (i = 0; i < buffer_size; i++)
   {
        if ('\n' == buffer[i])
        {
            num_of_words++;
        }
   }

    if (has_trailing_word)
    {
        num_of_words++;
    }

    pointers_buffer = (char**)malloc(num_of_words * sizeof(char*));
    if (NULL == pointers_buffer)
    {
        return (NULL);
    }

    start_word = &buffer[0];

    for (i = 0; i < buffer_size; i++)
    {
        if ('\n' == buffer[i])
        {
            buffer[i] = '\0';
            pointers_buffer[ptr_i] = start_word;
            ptr_i++;
            start_word = &buffer[i + 1];
        }
    }

    if (has_trailing_word)
    {
        pointers_buffer[ptr_i] = start_word;
        ptr_i++;
    }

    *out_word_count = num_of_words;

    return (pointers_buffer);
}

char** DuplicatePointerArray(char** words, size_t num_of_words, size_t copies, size_t* out_total)
{
    char** arr = NULL;
    size_t i = 0;
    size_t j = 0;

    arr = (char**)malloc(num_of_words * copies * sizeof(char*));
    if (NULL == arr) 
    {
        return (NULL);
    }

    for (i = 0; i < copies; i++) 
    {
        for (j = 0; j < num_of_words; j++) 
        {
            arr[(i * num_of_words) + j] = words[j]; 
        }
    }

    *out_total = num_of_words * copies;

    return (arr);
}

int RandomCompare(const void* a, const void* b)
{
    int random_num;
    int min = -10;
    int max = 10; 
    
    random_num = (rand() % (max - min + 1)) + min;

    return (random_num);
}

char** PrepareShuffledWordData(const char* path, size_t copies,char** out_buffer, size_t* out_total)
{
    char* buffer = NULL;
    char** arr = NULL;
    char** dup = NULL;
    size_t file_size = 0;
    size_t num_of_words = 0;

    buffer = ReadFile(path, &file_size);
    if (NULL == buffer) 
    {
        return (NULL);
    }

    arr = BuildWordPointerArray(buffer, file_size, &num_of_words);
    if (NULL == arr) 
    {
        free(buffer);
        buffer = NULL;

        return (NULL);
    }

    dup = DuplicatePointerArray(arr, num_of_words, copies, out_total);
    if (NULL == dup)
    {
        free(arr);
        arr = NULL;
        free(buffer);
        buffer = NULL;
        return (NULL);
    }

    free(arr);
    arr = NULL;

    srand(time(NULL));
    qsort(dup, *out_total, sizeof(char*), RandomCompare);

    *out_buffer = buffer;

    return (dup);
}

int SortWithThreads(char** arr, size_t total_size, size_t num_of_threads, thread_param_t** out_params)
{
    size_t chunk = total_size / num_of_threads;
    size_t remainder = total_size % num_of_threads;
    size_t start = 0;
    size_t end = 0;
    size_t i = 0;
    pthread_t* threads_arr = NULL;

    thread_param_t* params = (thread_param_t*)malloc(num_of_threads * sizeof(*params));
    if (NULL == params) 
    {
        return (1);
    }

    threads_arr = (pthread_t*)malloc(num_of_threads * sizeof(*threads_arr));
    if (NULL == threads_arr) 
    {
        free(params);
        params = NULL;

        return (1);
    }

    for (i = 0; i < num_of_threads; i++) 
    {
        end = start + chunk + ((i < remainder) ? 1 : 0);
        params[i].arr = arr;        
        params[i].start = start;
        params[i].end   = end;
        start = end;
    }

    for (i = 0; i < num_of_threads; i++) 
    {
        pthread_create(&threads_arr[i], NULL, SortSegmentThread, &params[i]);
    }

    for (i = 0; i < num_of_threads; i++)
    { 
        pthread_join(threads_arr[i], NULL);
    }

    
    free(threads_arr);
    threads_arr = NULL;

    *out_params = params;

    return (0);
}

void* SortSegmentThread(void* arg)
{
    thread_param_t* params = (thread_param_t*)arg;
    char** arr = params->arr;
    size_t start = params->start;
    size_t end = params->end;

    qsort(&arr[start], end - start, sizeof(char*), StringCompare);

    return (NULL);
}

int StringCompare(const void* a, const void* b)
{
    return (strcmp(*(const char**)a, *(const char**)b));
}

char** MergeSegments(char** arr, thread_param_t* params, size_t num_of_threads, size_t total_size)
{
    char** result = NULL;
    size_t* cursors = NULL; 
    size_t i = 0;
    size_t j = 0;
    size_t best_segmant = (size_t)-1;

    result = (char**)malloc(total_size * sizeof(char*));
    if (NULL == result) 
    {
        return (NULL);
    }

    cursors = malloc(num_of_threads * sizeof(*cursors));
    if (NULL == cursors) 
    {
        free(result);
        result = NULL;

        return (NULL);
    }

    for (i = 0; i < num_of_threads; i++) 
    {
        cursors[i] = params[i].start;
    }

    for (i = 0; i < total_size; i++) 
    {
        best_segmant = (size_t)-1;
        for (j = 0; j < num_of_threads; j++) 
        {
            if (cursors[j] < params[j].end) 
            {
                if ((size_t)-1 == best_segmant || (strcmp(arr[cursors[j]], arr[cursors[best_segmant]]) < 0)) 
                {
                    best_segmant = j;
                }
            }
        }

        result[i] = arr[cursors[best_segmant]];
        cursors[best_segmant]++;
    }

    free(cursors);
    cursors = NULL;

    return (result);
}

int IsSortedStrings(char** arr, size_t size)
{
    size_t i = 0;

    for (i = 1; i < size; i++)
    {
        if (strcmp(arr[i - 1], arr[i]) > 0)
        {
            return (0);
        }
    }

    return (1);
}