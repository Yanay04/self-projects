/*****************************
 * Written by: Yanay Shem Tov
 * Description: producer-consumer with sll + semaphore
 * supports multiple producers and consumers.
*****************************/

#include <pthread.h> /* pthread_create ,pthread_join, mutex */
#include <stdio.h> /* printf */
#include <stdlib.h> /* size_t , rand() */
#include <semaphore.h> /* sem_wait, sem_post */

#include "sll.h" /* sll API */

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)
#define FALSE (0)

#define TOTAL_MESSAGES (2000)
#define NUM_OF_PRODUCERS (5)
#define NUM_OF_CONSUMERS (5)

#define TOTAL_PRODUCED   ((NUM_OF_PRODUCERS) * (TOTAL_MESSAGES))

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
static sem_t g_semaphore;

static int  g_received_count[TOTAL_PRODUCED]; 
static pthread_mutex_t g_stats_mutex = PTHREAD_MUTEX_INITIALIZER;
static long g_consumed_total = 0;

/* =============== Helpers ===============*/
static void* Producer(void* args);
static void* Consumer(void* args);
static int ProduceData(size_t producer_id, size_t i);
static void ConsumeData(int data);

/* ============ Test Helpers =============*/

static void MarkReceived(int id);
static int VerifyAllReceivedExactlyOnce(void);


int main()
{
    size_t i = 0;
    pthread_t prod_threads[NUM_OF_PRODUCERS] = {0};
    pthread_t cons_threads[NUM_OF_CONSUMERS] = {0};
    size_t producer_ids[NUM_OF_PRODUCERS];
 
    g_list = SLLCreate();
    if (NULL == g_list)
    {
        return (FAIL);
    }
 
    if (0 != sem_init(&g_semaphore, 0, 0))
    {
        SLLDestroy(g_list);

        return (FAIL);
    }
 
    for (i = 0; i < NUM_OF_PRODUCERS; i++)
    {
        producer_ids[i] = i;
        FAILCHECK(pthread_create(&prod_threads[i], NULL, Producer, (void*)&producer_ids[i]));
    }
 
    for (i = 0; i < NUM_OF_CONSUMERS; i++)
    {
        FAILCHECK(pthread_create(&cons_threads[i], NULL, Consumer, NULL));
    }
 
    for (i = 0; i < NUM_OF_PRODUCERS; i++)
    {
        FAILCHECK(pthread_join(prod_threads[i], NULL));
    }
 
    for (i = 0; i < NUM_OF_CONSUMERS; i++)
    {
        FAILCHECK(pthread_join(cons_threads[i], NULL));
    }
 
    sem_destroy(&g_semaphore);
    pthread_mutex_destroy(&mutex);
    SLLDestroy(g_list);
 
    printf("Total produced (expected): %d\n", TOTAL_PRODUCED);
    printf("Total consumed (counted):  %ld\n", g_consumed_total);
 
    if (0 != VerifyAllReceivedExactlyOnce())
    {
        printf("TEST FAILED: message loss / duplication / sync bug detected\n");

        return (FAIL);
    }
 
    printf("TEST PASSED: every message received exactly once, no loss, no duplication\n");

    return (SUCCESS);
}

static void* Producer(void* args)
{
    size_t i = 0;
    int* data = 0;
    sll_iterator_t inserted = NULL;
    size_t producer_id = *(size_t*)args;
    (void)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        data = (int*)malloc(sizeof(*data));
        if (NULL == data) 
        {
            return (NULL);
        }

        *data = ProduceData(producer_id, i);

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
        sem_post(&g_semaphore);
    }

    return (NULL);
}

static void* Consumer(void* args)
{
    size_t i = 0;
    int* data = NULL;
    (void)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        data = NULL;
        sem_wait(&g_semaphore);

        FAILCHECKNULL(pthread_mutex_lock(&mutex));

        data = SLLGetValue(SLLBegin(g_list));
        SLLRemove(SLLBegin(g_list), g_list);
                
        FAILCHECKNULL(pthread_mutex_unlock(&mutex));

        ConsumeData(*data);
        free(data);
        data = NULL;
    }

    return (NULL);
}

static int ProduceData(size_t producer_id, size_t i)
{
    return ((int)(producer_id * TOTAL_MESSAGES + i));
}

static void ConsumeData(int data)
{
    MarkReceived(data);
    printf("data is:%d\n",data);
    fflush(stdout);
}

/* =============== Test helpers =============== */

static void MarkReceived(int id)
{
    pthread_mutex_lock(&g_stats_mutex);
 
    if (id >= 0 && id < TOTAL_PRODUCED)
    {
        g_received_count[id]++;
    }
 
    g_consumed_total++;
    pthread_mutex_unlock(&g_stats_mutex);
}
 
static int VerifyAllReceivedExactlyOnce(void)
{
    int ok = TRUE;
    int lost = 0;
    int duplicated = 0;
    size_t i = 0;
 
    for (i = 0; i < TOTAL_PRODUCED; i++)
    {
        if (0 == g_received_count[i])
        {
            lost++;
            ok = FALSE;
        }
        else if (1 < g_received_count[i])
        {
            duplicated++;
            ok = FALSE;
        }
    }
 
    if (lost > 0)
    {
        printf("  -> %d message id(s) were never consumed (lost)\n", lost);
    }
    if (duplicated > 0)
    {
        printf("  -> %d message id(s) were consumed more than once (race/duplication)\n",
               duplicated);
    }
 
    return (TRUE == ok) ? (SUCCESS) : (FAIL);
}
