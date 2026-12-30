/*****************************
 * Written by: Yanay Shem Tov
 * Description: producer-consumer with sll
 * supports multiple producers and consumers.
*****************************/

#include <pthread.h> /* pthread_create */
#include <stdio.h> /* printf */
#include <stdlib.h> /* size_t , rand() */

#include "sll.h" /* sll API */

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)
#define FALSE (0)

#define TOTAL_MESSAGES (20)
#define NUM_OF_PRODUCERS (5)
#define NUM_0F_CONSUMERS (5)

#define FAILCHECK(call) \
    do { \
        if (0 != (call)) \
        { \
            return (FAIL); \
        } \
    } while (0)

#define FAILCHECKNULL(call) \
    do { \
        if (0 != (call)) \
        { \
            return (NULL); \
        } \
    } while (0)

static sll_t* g_list = NULL;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

/* =============== Helpers ===============*/

static void* Producer(void* args);
static void* Consumer(void* args);
static int ProduceData(void);
static void ConsumeData(int data);

int main()
{
    size_t i = 0;
    pthread_t prodouce_threads[NUM_OF_PRODUCERS] = {0};
    pthread_t consume_threads[NUM_0F_CONSUMERS] = {0};

    g_list = SLLCreate();
    if (NULL == g_list) 
    {
        return (FAIL);
    }

    FAILCHECK(pthread_mutex_init(&mutex, NULL));

    for (i = 0; i < NUM_OF_PRODUCERS; i++) 
    {
        FAILCHECK(pthread_create(&prodouce_threads[i], NULL, Producer, NULL));
    }

    for (i = 0; i < NUM_0F_CONSUMERS; i++) 
    {
        FAILCHECK(pthread_create(&consume_threads[i], NULL, Consumer, NULL));
    }

    for (i = 0; i < NUM_OF_PRODUCERS; i++) 
    {
        FAILCHECK(pthread_join(prodouce_threads[i], NULL));
    }

    for (i = 0; i < NUM_0F_CONSUMERS; i++) 
    {
        FAILCHECK(pthread_join(consume_threads[i], NULL));
    }

    pthread_mutex_destroy(&mutex);
    SLLDestroy(g_list);

    return (SUCCESS);
}

static void* Producer(void* args)
{
    size_t i = 0;
    int* data = 0;
    sll_iterator_t inserted = NULL;
    (void)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        data = (int*)malloc(sizeof(*data));
        if (NULL == data) 
        {
            return (NULL);
        }

        *data = ProduceData();

        FAILCHECKNULL(pthread_mutex_lock(&mutex));

        inserted = SLLInsertBefore(SLLEnd(g_list), data , g_list);
        if (TRUE == SLLIsSameIterator(inserted, SLLEnd(g_list))) 
        {
            FAILCHECKNULL(pthread_mutex_unlock(&mutex));
            free(data);
            data = NULL;

            return (NULL);
        }
        
        FAILCHECKNULL(pthread_mutex_unlock(&mutex));
    }

    return (NULL);
}

static void* Consumer(void* args)
{
    size_t i = 0;
    int is_got_data = FALSE;
    int* data = NULL;
    (void)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        is_got_data = FALSE;
        data = NULL;

        while (FALSE == is_got_data) 
        {
            FAILCHECKNULL(pthread_mutex_lock(&mutex));

            if (FALSE == SLLIsEmpty(g_list)) 
            {
                data = SLLGetValue(SLLBegin(g_list));
                SLLRemove(SLLBegin(g_list), g_list);
                is_got_data = TRUE; 
            }

            FAILCHECKNULL(pthread_mutex_unlock(&mutex));
        }

        ConsumeData(*data);

        free(data);
        data = NULL;
    }

    return (NULL);
}

static int ProduceData(void)
{
    return (rand() % 100);
}

static void ConsumeData(int data)
{
    printf("data is:%d\n",data);
    fflush(stdout);
}
