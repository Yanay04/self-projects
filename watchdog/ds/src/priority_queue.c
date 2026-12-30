/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <assert.h> /* assertion checking */
#include <stdlib.h> /* size_t */

#include "priority_queue.h" /* priority queue API */
#include "heap.h" /* Heap API  */

#define SUCCESS (0)
#define FAIL (1)
#define INITIAL_CAPACITY 10

struct priority_queue
{
    heap_t* heap;
};

priority_queue_t* PriorityQueueCreate(priority_compare_t compare, void* param)
{
    priority_queue_t* p_queue = NULL;

    assert(NULL != compare);

    p_queue = (priority_queue_t*)malloc(sizeof(*p_queue));
    if (NULL == p_queue)
    {
        return (NULL);
    }

    p_queue->heap = HeapCreate(INITIAL_CAPACITY,compare, param);
    if (NULL == p_queue->heap)
    {
        free(p_queue);
        p_queue = NULL;
        return (NULL);
    }

    return (p_queue);
}

void PriorityQueueDestroy(priority_queue_t* p_queue)
{
    assert(NULL != p_queue);

    HeapDestroy(p_queue->heap);
    
    free(p_queue);
    p_queue = NULL;
}

int PriorityQueueEnqueue(priority_queue_t* p_queue, void* data)
{
    int push_status = SUCCESS;

    assert(NULL != p_queue);

    push_status = HeapPush(p_queue->heap, data);

    if (SUCCESS != push_status)
    {
        return (FAIL);
    }

    return (SUCCESS);
}

void PriorityQueueDequeue(priority_queue_t* p_queue)
{
    assert(NULL != p_queue);
    assert(0 == PriorityQueueIsEmpty(p_queue));

    HeapPop(p_queue->heap);
}

void* PriorityQueuePeek(const priority_queue_t* p_queue)
{
    assert(NULL != p_queue);
    assert(0 == PriorityQueueIsEmpty(p_queue));

    return (HeapPeek(p_queue->heap));
}

size_t PriorityQueueSize(const priority_queue_t* p_queue)
{
    assert(NULL != p_queue);

    return (HeapSize(p_queue->heap));
}

int PriorityQueueIsEmpty(const priority_queue_t* p_queue)
{
    assert(NULL != p_queue);

    return (HeapIsEmpty(p_queue->heap));
}

void* PriorityQueueErase(priority_queue_t* p_queue, priority_queue_is_match_t is_match, const void* param)
{
    assert(NULL != p_queue);
    assert(NULL != is_match);

   return (HeapRemove(p_queue->heap, (void*) param, is_match));
}