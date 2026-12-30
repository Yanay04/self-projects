/*****************************
 * Written by: Yanay Shem Tov
 * Description: producer-consumer with FSQ + 2 semaphores + 2 mutexes
 * supports multiple producers and consumers.
*****************************/

#include <pthread.h> /* pthread_create , pthread_join, mutex */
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

static int  g_received_count[TOTAL_PRODUCED]; 
static pthread_mutex_t g_stats_mutex = PTHREAD_MUTEX_INITIALIZER;
static long g_consumed_total = 0;

typedef struct fsq
{
    int buffer[FSQ_CAPACITY];
    size_t read_index;
    size_t write_index;

    pthread_mutex_t read_mutex;
    pthread_mutex_t write_mutex;

    sem_t empty_slots;
    sem_t full_slots;
}fsq_t;

static fsq_t* g_queue = NULL;

/* =============== Helpers ===============*/

static int FSQInit(fsq_t* queue);
static void FSQEnqueue(fsq_t* queue, int data);
static int FSQDequeue(fsq_t* queue);
static void FSQDestroy(fsq_t* queue);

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
 
    for (i = 0; i < TOTAL_PRODUCED; i++)
    {
        g_received_count[i] = 0;
    }
 
    g_queue = (fsq_t*)malloc(sizeof(*g_queue));
    if (NULL == g_queue)
    {
        return (FAIL);
    }

    if (SUCCESS != FSQInit(g_queue))
    {
        free(g_queue);
        g_queue = NULL;
        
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
 
    FSQDestroy(g_queue);

    free(g_queue);
    g_queue = NULL;
 
    printf("Total produced (expected): %d\n", TOTAL_PRODUCED);
    printf("Total consumed (counted):  %ld\n", g_consumed_total);
 
    if (SUCCESS != VerifyAllReceivedExactlyOnce())
    {
        printf("TEST FAILED: message loss / duplication / sync bug detected\n");
        return (FAIL);
    }
 
    printf("TEST PASSED: every message received exactly once, no loss, no duplication\n");

    return (SUCCESS);
}

static int FSQInit(fsq_t* queue)
{
    queue->read_index = 0;
    queue->write_index = 0;

    FAILCHECK(pthread_mutex_init(&queue->read_mutex, NULL));

    if (SUCCESS != pthread_mutex_init(&queue->write_mutex, NULL)) 
    {
        pthread_mutex_destroy(&queue->read_mutex);

        return (FAIL);
    }

    if (SUCCESS != sem_init(&queue->empty_slots, 0, FSQ_CAPACITY )) 
    {
        pthread_mutex_destroy(&queue->read_mutex);
        pthread_mutex_destroy(&queue->read_mutex);

        return (FAIL);
    }

    if (SUCCESS != sem_init(&queue->full_slots, 0, 0)) 
    {
        pthread_mutex_destroy(&queue->read_mutex);
        pthread_mutex_destroy(&queue->write_mutex);
        sem_destroy(&queue->empty_slots); 

        return (FAIL);
    }

    return (SUCCESS);
}

static void FSQDestroy(fsq_t* queue)
{
    sem_destroy(&queue->empty_slots);
    sem_destroy(&queue->full_slots);

    pthread_mutex_destroy(&queue->read_mutex);
    pthread_mutex_destroy(&queue->write_mutex);
}

static void FSQEnqueue(fsq_t* queue, int data)
{
    sem_wait(&queue->empty_slots);
    pthread_mutex_lock(&queue->write_mutex);

    queue->buffer[queue->write_index] = data;
    queue->write_index = (queue->write_index + 1) % FSQ_CAPACITY;

    pthread_mutex_unlock(&queue->write_mutex);
    sem_post(&queue->full_slots);
}

static int FSQDequeue(fsq_t* queue)
{
    int data = 0;

    sem_wait(&queue->full_slots);
    FAILCHECK(pthread_mutex_lock(&queue->read_mutex));

    data = queue->buffer[queue->read_index];
    queue->read_index = (queue->read_index + 1) % FSQ_CAPACITY;

    FAILCHECK(pthread_mutex_unlock(&queue->read_mutex));
    sem_post(&queue->empty_slots);

    return (data);
}

static void* Producer(void* args)
{
    size_t i = 0;
    int data = 0;
    size_t producer_id = *(size_t*)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        data = ProduceData(producer_id, i);
        FSQEnqueue(g_queue, data);
    }

    return (NULL);
}

static void* Consumer(void* args)
{
    size_t i = 0;
    int data = 0;
    (void)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        data = FSQDequeue(g_queue);
        ConsumeData(data);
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

/* ========== Test Helpers ============ */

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
