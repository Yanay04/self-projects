#include "../include/priority_queue.h"
#include <stdio.h>

#define GREEN "\033[0;32m"
#define RED "\033[0;31m"
#define RESET "\033[0m"

/* ----- helpers ----- */

static int CompareInts(const void* data1, const void* data2, void* param)
{
    int val1 = *(int*) data1;
    int val2 = *(int*) data2;

    (void) param;

    return (val1 == val2 ? 0 : val1 > val2 ? 1 : -1);
}

void TestPriorityQueueCreate()
{
    priority_queue_t* queue = PriorityQueueCreate(CompareInts, NULL);

    if (queue != NULL)
        printf(GREEN "[PASS] " RESET "Create returns non-NULL\n");
    else
        printf(RED "[FAIL] " RESET "Create returns non-NULL\n");

    if (PriorityQueueIsEmpty(queue))
        printf(GREEN "[PASS] " RESET "New list is empty\n");
    else
        printf(RED "[FAIL] " RESET "New list is empty\n");

    if (PriorityQueueSize(queue) == 0)
        printf(GREEN "[PASS] " RESET "New list size is 0\n");
    else
        printf(RED "[FAIL] " RESET "New list size is 0\n");

    PriorityQueueDestroy(queue);
    printf("[INFO] HeapDestroy ran without crash\n");
}

void TestPriorityQueueEnqueueDequeue()
{
    priority_queue_t* queue = PriorityQueueCreate(CompareInts, NULL);
    int a = 3;
    int b = 1;
    int c = 2;

    PriorityQueueEnqueue(queue, &a);
    PriorityQueueEnqueue(queue, &b);
    PriorityQueueEnqueue(queue, &c);

    if (*(int*) PriorityQueuePeek(queue) == 1)
        printf(GREEN "[PASS] " RESET "First element is smallest (1)\n");
    else
        printf(RED "[FAIL] " RESET "First element is smallest (1)\n");

    PriorityQueueDequeue(queue);

    if (*(int*) PriorityQueuePeek(queue) == 2)
        printf(GREEN "[PASS] " RESET "First element is is 2 after Dequeue\n");
    else
        printf(RED "[FAIL] " RESET "First element is wrong\n");

    PriorityQueueDequeue(queue);

    if (*(int*) PriorityQueuePeek(queue) == 3)
        printf(GREEN "[PASS] " RESET "First element is is 3 after Dequeue\n");
    else
        printf(RED "[FAIL] " RESET "First element is wrong\n");

    PriorityQueueDestroy(queue);
}

void TestPriorityQueueSize()
{
    priority_queue_t* queue = PriorityQueueCreate(CompareInts, NULL);
    int a = 3;
    int b = 1;
    int c = 2;

    PriorityQueueEnqueue(queue, &a);

    if (PriorityQueueSize(queue) == 1)
        printf(GREEN "[PASS] " RESET "Size is 1 after one Enqueue\n");
    else
        printf(RED "[FAIL] " RESET "Size is 1 after one Enqueue\n");

    PriorityQueueEnqueue(queue, &b);
    PriorityQueueEnqueue(queue, &c);

    if (PriorityQueueSize(queue) == 3)
        printf(GREEN "[PASS] " RESET "Size is 3 after three Enqueue\n");
    else
        printf(RED "[FAIL] " RESET "Size is 3 after three Enqueue\n");

    PriorityQueueDequeue(queue);

    if (PriorityQueueSize(queue) == 2)
        printf(GREEN "[PASS] " RESET "Size is 2 after Dequeue\n");
    else
        printf(RED "[FAIL] " RESET "Size is 2 after Dequeue\n");
}

void TestPriorityQueueIsEmpty()
{
    priority_queue_t* queue = PriorityQueueCreate(CompareInts, NULL);
    int a = 3;
    int b = 1;
    int c = 2;

    PriorityQueueEnqueue(queue, &a);
    PriorityQueueEnqueue(queue, &b);
    PriorityQueueEnqueue(queue, &c);

    if (!PriorityQueueIsEmpty(queue))
        printf(GREEN "[PASS] " RESET "Not empty after Enqueue\n");
    else
        printf(RED "[FAIL] " RESET "Not empty after Enqueue\n");

    PriorityQueueDequeue(queue);
    PriorityQueueDequeue(queue);
    PriorityQueueDequeue(queue);

    if (PriorityQueueIsEmpty(queue))
        printf(GREEN "[PASS] " RESET "empty after Dequeue\n");
    else
        printf(RED "[FAIL] " RESET "Not empty after Dequeue\n");

    PriorityQueueDestroy(queue);
}

int main()
{
    printf("\n");
    TestPriorityQueueCreate();
    printf("\n");
    TestPriorityQueueEnqueueDequeue();
    printf("\n");
    TestPriorityQueueIsEmpty();
    printf("\n");
    TestPriorityQueueSize();
    printf("\n");

    return 0;
}