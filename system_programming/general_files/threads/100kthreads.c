/*****************************
 * Written by: Yanay Shem Tov
 *****************************/
#define _POSIX_C_SOURCE 200809L /* Enable Posix Functions */

#include <stdio.h> /* perror */
#include <unistd.h> /* fork */
#include <sys/types.h> /* pid_t */
#include <pthread.h> /* pthread_create, pthred_join() */
#include <string.h> /* strerror */
#include <stdlib.h> /* atoll */

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)

#define CACHE_LINE_SIZE (64)
#define NUM_THREADS (10)

typedef struct padded_int
{
    int value;
    char padding[CACHE_LINE_SIZE - sizeof(int)];
}padded_int_t;

typedef struct thread_args
{
    long number;
    size_t start;
    size_t end;
    size_t thread_index;
} thread_args_t;

static padded_int_t g_arr[NUM_THREADS];

static int CreateThreads(pthread_t threads[], thread_args_t args[], size_t num_threads, size_t number);
static int JoinThreads(pthread_t threads[], size_t num_threads);
static size_t SumResults(void);

void* ThreadRoutine(void* args)
{
    thread_args_t* thread_args = (thread_args_t*)args;
    size_t i = 0;
    size_t sum = 0;

    for (i = thread_args->start; i < thread_args->end; ++i)
    {
        if (0 == thread_args->number % i)
        {
            sum += i;
        }
    }

    g_arr[thread_args->thread_index].value = sum;

    return (NULL);
    
}

static int CreateThreads(pthread_t threads[], thread_args_t args[], size_t num_threads,size_t number)
{
    size_t i = 0;
    int thread_status = 0;
    size_t range_size = (size_t)number / num_threads + 1;
    
   for (i = 0; i < num_threads; i++) 
    {
        args[i].number = number;
        args[i].thread_index = i;
        args[i].start = i * range_size + 1;
        args[i].end = args[i].start + range_size;

        if (args[i].end > (size_t)number + 1)
        {
            args[i].end = (size_t)number + 1;
        }
        
        thread_status = pthread_create(&threads[i], NULL, ThreadRoutine, &args[i]);
        if (SUCCESS != thread_status)
        {
            fprintf(stdout, "Create fail in thread no.%lu %s\n",i, strerror(thread_status));
            return (FAIL);
        }

    }
    
    return (SUCCESS);
}

static int JoinThreads(pthread_t threads[], size_t num_threads)
{
    size_t i = 0;
    int status = 0;

    for(i = 0; i < num_threads; i++)
    {
        status = pthread_join(threads[i], NULL);

        if (SUCCESS != status)
        {
            fprintf(stdout, "Join failed thread %lu: %s\n", i, strerror(status));

            return (FAIL);
        }
    }

    return (SUCCESS);
}


static size_t SumResults(void)
{
    size_t i = 0;
    size_t total = 0;

    for (i = 0; i < NUM_THREADS; i++) 
    {
        total += g_arr[i].value;
    }

    return (total);
}

int main(int argc, char* argv[])
{
    pthread_t threads[NUM_THREADS];
    thread_args_t args[NUM_THREADS];
    size_t number = 0;
    time_t start = 0;

    if (2 != argc) 
    {
        fprintf(stderr, "Usage: %s <number>\n", argv[0]);
        return (FAIL);
    }

    number = atoll(argv[1]);
    printf("num of threads:%d\n", NUM_THREADS);

   
    printf("Calculating sum of divisors for: %lu\n", number);

    start = time(NULL);

    if (SUCCESS != CreateThreads(threads, args, NUM_THREADS,number))
    {
        return (FAIL);
    }
    
    if (SUCCESS != JoinThreads(threads, NUM_THREADS))
    {
        return (FAIL);
    } 
    

    printf("Sum of divisors: %lu\n", SumResults());
    
    printf("Execution time: %ld seconds\n", time(NULL) - start);
    
    return (SUCCESS);
}

