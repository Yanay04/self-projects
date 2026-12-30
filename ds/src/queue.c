/*****************************
 * Written by: Yanay Shem Tov
 *****************************/
#include <assert.h> /* assertion checking */

#include "queue.h"  /* Header file */
#include "sll.h"    /* sll API for reuse */


struct queue
{
    sll_t* sll;
};

queue_t* QueueCreate()
{
    queue_t* queue = (queue_t*) malloc(sizeof(queue_t));

    if (NULL == queue)
    {
        return (NULL);
    }

    queue->sll = SLLCreate();

    if (NULL == queue->sll)
    {
        free(queue);
        queue = NULL;
        return (NULL);
    }

    return (queue);
}

void QueueDestroy(queue_t* queue)
{
    assert(NULL != queue);

    SLLDestroy(queue->sll);

    free(queue);
    queue = NULL;
}

int QueueEnqueue(queue_t* queue, void* data)
{
    sll_iterator_t insert = NULL;
    assert(NULL != queue);

    insert = SLLInsertBefore(SLLEnd(queue->sll), data, queue->sll);

    return (SLLIsSameIterator(insert, SLLEnd(queue->sll)));
}

void QueueDequeue(queue_t* queue)
{
    assert(NULL != queue);
    assert(!QueueIsEmpty(queue));

    SLLRemove(SLLBegin(queue->sll), queue->sll);
}

void* QueuePeek(queue_t* queue)
{
    assert(NULL != queue);
    assert(!QueueIsEmpty(queue));

    return (SLLGetValue(SLLBegin(queue->sll)));
}

size_t QueueSize(const queue_t* queue)
{
    assert(NULL != queue);

    return (SLLSize(queue->sll));
}

int QueueIsEmpty(const queue_t* queue)
{
    assert(NULL != queue);

    return (SLLIsEmpty(queue->sll));
}

void QueueAppend(queue_t* dest, queue_t* src)
{
    assert(NULL != src);
    assert(NULL != dest);

    if (QueueIsEmpty(src))
    {
        return;
    }

    SLLAppend(dest->sll, src->sll);
}
