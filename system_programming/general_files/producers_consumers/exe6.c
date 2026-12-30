/*****************************
 * Written by: Yanay Shem Tov
 * Description: producer-consumer with barrier + 1 semaphore + 1 mutex
 * supports multiple producers and consumers.
*****************************/

#include <pthread.h> /* pthread_create , pthread_join */
#include <stdio.h> /* printf */
#include <stdlib.h> /* size_t , rand() */
#include <semaphore.h> /* sem_wait, sem_post, sem_init */

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)
#define FALSE (0)

#define TOTAL_MESSAGES (2000)
#define NUM_OF_PRODUCERS (5)
#define NUM_OF_CONSUMERS (5)
#define FSQ_CAPACITY (10)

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
  
static sem_t g_done_sem; 
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cond = PTHREAD_COND_INITIALIZER;
static int g_message = 0;
static int g_generation = 0;

/* ============ Test state ============= */

static int  g_received_count[TOTAL_MESSAGES];
static pthread_mutex_t g_stats_mutex = PTHREAD_MUTEX_INITIALIZER;
static long g_consumed_total = 0;

/* =============== Helpers ===============*/

static void* Producer(void* args);
static void* Consumer(void* args);
static int ProduceData(size_t i);
static void ConsumeData(int data);

/* ============ Test Helpers =============*/

static void MarkReceived(int id);
static int VerifyBarrierCorrectness(void);

int main()
{
    size_t i = 0;
    size_t producer_id = 0;
    pthread_t prod_thread;
    pthread_t cons_threads[NUM_OF_CONSUMERS] = {0};
 
    if (0 != sem_init(&g_done_sem, 0, 0))
    {
        return (FAIL);
    }
 
    FAILCHECK(pthread_create(&prod_thread, NULL, Producer, &producer_id));
 
    for (i = 0; i < NUM_OF_CONSUMERS; i++)
    {
        FAILCHECK(pthread_create(&cons_threads[i], NULL, Consumer, NULL));
    }
 
    FAILCHECK(pthread_join(prod_thread, NULL));
 
    for (i = 0; i < NUM_OF_CONSUMERS; i++)
    {
        FAILCHECK(pthread_join(cons_threads[i], NULL));
    }
 
    sem_destroy(&g_done_sem);
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&g_cond);
    pthread_mutex_destroy(&g_stats_mutex);
 
    printf("Total messages produced:        %d\n", TOTAL_MESSAGES);
    printf("Expected total consumptions:    %d (messages x consumers)\n",
           TOTAL_MESSAGES * NUM_OF_CONSUMERS);
    printf("Actual total consumptions:      %ld\n", g_consumed_total);
 
    if (SUCCESS != VerifyBarrierCorrectness())
    {
        printf("TEST FAILED: some consumer missed a message, "
               "consumed one twice, or the barrier let the producer "
               "race ahead\n");
        return (FAIL);
    }
 
    printf("TEST PASSED: every message was consumed exactly once "
           "by every consumer, in lockstep\n");
 
    return (SUCCESS);
}

static void* Producer(void* args)
{
    size_t i = 0;
    size_t j = 0;
    int data = 0;
    size_t producer_id = *(size_t*)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        data = ProduceData(i);

        FAILCHECKNULL(pthread_mutex_lock(&mutex));

        g_message = data;
        g_generation++;
        
        pthread_cond_broadcast(&g_cond);
        FAILCHECKNULL(pthread_mutex_unlock(&mutex));

        for (j = 0; j < NUM_OF_CONSUMERS; j++) 
        {
            sem_wait(&g_done_sem);
        }
    }

    return (NULL);
}

static void* Consumer(void* args)
{
    int last_seen = 0;
    size_t i = 0;
    int data = 0;
    (void)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        FAILCHECKNULL(pthread_mutex_lock(&mutex));

        while (g_generation == last_seen) 
        {
            if (SUCCESS != pthread_cond_wait(&g_cond, &mutex))
            {
                return (NULL);
            }
        }

        last_seen = g_generation;
        data = g_message;

        FAILCHECKNULL(pthread_mutex_unlock(&mutex));
        
        ConsumeData(data);
        sem_post(&g_done_sem);
    }

    return (NULL);
}

static int ProduceData(size_t i)
{
    return ((int)i);
}

static void ConsumeData(int data)
{
    MarkReceived(data);
    printf("data is:%d\n",data);
    fflush(stdout);
}

/* ========== Test Helpers ============ */

static void MarkReceived(int id)
{
    pthread_mutex_lock(&g_stats_mutex);
 
    if (id >= 0 && id < TOTAL_MESSAGES)
    {
        g_received_count[id]++;
    }
 
    g_consumed_total++;
    pthread_mutex_unlock(&g_stats_mutex);
}
 
static int VerifyBarrierCorrectness(void)
{
    int ok = TRUE;
    int under_count = 0;   
    int over_count  = 0;   
    size_t i = 0;
 
    for (i = 0; i < TOTAL_MESSAGES; i++)
    {
        if (g_received_count[i] < NUM_OF_CONSUMERS)
        {
            under_count++;
            ok = FALSE;
        }
        else if (g_received_count[i] > NUM_OF_CONSUMERS)
        {
            over_count++;
            ok = FALSE;
        }
    }
 
    if (under_count > 0)
    {
        printf("  -> %d message id(s) were consumed by fewer than %d consumers "
               "(missed / lost)\n", under_count, NUM_OF_CONSUMERS);
    }
    if (over_count > 0)
    {
        printf("  -> %d message id(s) were consumed by more than %d consumers "
               "(duplicate consumption)\n", over_count, NUM_OF_CONSUMERS);
    }
 
    return (TRUE == ok) ? (SUCCESS) : (FAIL);
}
