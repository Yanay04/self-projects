/*****************************
 * Written by: Yanay Shem Tov
 * Description: producer-consumer with spinlock
*****************************/

#define _POSIX_C_SOURCE 200809L

#include <pthread.h> /* pthread_create ,pthread_join */
#include <stdio.h> /* printf */
#include <stdlib.h> /* size_t , rand() */

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)
#define FALSE (0)

#define TOTAL_MESSAGES (20)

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

static pthread_spinlock_t g_spinlock;
static int g_has_message = 0; /* 0 = empty, 1 = full */
static int g_message = 0;

/* =============== Helpers ===============*/

static void* Producer(void* args);
static void* Consumer(void* args);
static int ProduceData(void);
static void ConsumeData(int data);

int main()
{
    pthread_t prod_thread = 0;
    pthread_t cons_thread = 0;

    FAILCHECK(pthread_spin_init(&g_spinlock, PTHREAD_PROCESS_PRIVATE));
    
    FAILCHECK(pthread_create(&prod_thread, NULL, Producer, NULL));

    FAILCHECK(pthread_create(&cons_thread, NULL, Consumer, NULL));

    if (-1 == pthread_join(prod_thread, NULL)) 
    {
        return (FAIL);
    }

    if (-1 == pthread_join(cons_thread, NULL)) 
    {
        pthread_spin_destroy(&g_spinlock);
        return (FAIL);
    }

    pthread_spin_destroy(&g_spinlock);
    return (SUCCESS);
}

static void* Producer(void* args)
{
    size_t i = 0;
    int data = 0;
    int is_inserted = FALSE;
    (void)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        data = ProduceData();
        is_inserted = FALSE;

        while (FALSE == is_inserted) 
        {
            FAILCHECKNULL(pthread_spin_lock(&g_spinlock));

            if (0 == g_has_message) 
            {
                g_message = data;
                g_has_message = 1;
                is_inserted = TRUE;
            }

            FAILCHECKNULL(pthread_spin_unlock(&g_spinlock));
        }
    }

    return (NULL);
}

static void* Consumer(void* args)
{
    size_t i = 0;
    int data = 0;
    int is_got_data = FALSE;
    (void)args;

    for (i = 0; i < TOTAL_MESSAGES; i++) 
    {
        is_got_data = FALSE;

        while (FALSE == is_got_data) 
        {
            FAILCHECKNULL(pthread_spin_lock(&g_spinlock));

            if (1 == g_has_message) 
            {
                data = g_message;
                g_has_message = 0;
                is_got_data = TRUE;
            }

            FAILCHECKNULL(pthread_spin_unlock(&g_spinlock));
        }

        ConsumeData(data);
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

