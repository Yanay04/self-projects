/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description:
 *
 *****************************/

#include <stdio.h>  /* printf */
#include <stdlib.h> /* NULL */

#include "queue.h"

#define SUCCESS (0)
#define FAIL (1)

static void PrintTest(const char* test_name, int condition);

static int TestCreateAndEmpty(void);
static int TestEnqueuePeekSize(void);
static int TestDequeueFIFO(void);
static int TestMixedOperations(void);
static int TestSingleElement(void);
static int TestEnqueueAfterEmpty(void);
static int TestPeekDoesNotRemove(void);
static int TestAppendTwoQueues(void);
static int TestAppendEmptySource(void);
static int TestAppendToEmptyDestination(void);

int main(void)
{
    printf("\n===== QUEUE TESTS =====\n\n");

    TestCreateAndEmpty();
    printf("\n");

    TestEnqueuePeekSize();
    printf("\n");

    TestDequeueFIFO();
    printf("\n");

    TestMixedOperations();
    printf("\n");

    TestSingleElement();
    printf("\n");

    TestEnqueueAfterEmpty();
    printf("\n");

    TestPeekDoesNotRemove();
    printf("\n");

    TestAppendTwoQueues();
    printf("\n");

    TestAppendEmptySource();
    printf("\n");

    TestAppendToEmptyDestination();
    printf("\n");

    printf("===== END OF TESTS =====\n\n");

    return (SUCCESS);
}

static void PrintTest(const char* test_name, int condition)
{
    if (condition)
    {
        printf("\033[1;32m[PASS]\033[0m %s\n", test_name);
    }
    else
    {
        printf("\033[1;31m[FAIL]\033[0m %s\n", test_name);
    }
}

static int TestCreateAndEmpty(void)
{
    queue_t* queue = QueueCreate();

    PrintTest("QueueCreate returned valid pointer", NULL != queue);

    if (NULL == queue)
    {
        return (FAIL);
    }

    PrintTest("New queue is empty", QueueIsEmpty(queue));
    PrintTest("New queue size is 0", 0 == QueueSize(queue));

    QueueDestroy(queue);

    return (SUCCESS);
}

static int TestEnqueuePeekSize(void)
{
    queue_t* queue = QueueCreate();
    int x = 10;
    int y = 20;
    int z = 30;

    if (NULL == queue)
    {
        return (FAIL);
    }

    PrintTest("Enqueue first element", SUCCESS == QueueEnqueue(queue, &x));
    PrintTest("Size after 1 enqueue", 1 == QueueSize(queue));
    PrintTest("Peek after 1 enqueue", 10 == *(int*) QueuePeek(queue));

    PrintTest("Enqueue second element", SUCCESS == QueueEnqueue(queue, &y));
    PrintTest("Enqueue third element", SUCCESS == QueueEnqueue(queue, &z));
    PrintTest("Size after 3 enqueues", 3 == QueueSize(queue));
    PrintTest("Peek still first element", 10 == *(int*) QueuePeek(queue));

    QueueDestroy(queue);

    return (SUCCESS);
}

static int TestDequeueFIFO(void)
{
    queue_t* queue = QueueCreate();
    int x = 10;
    int y = 20;
    int z = 30;

    if (NULL == queue)
    {
        return (FAIL);
    }

    QueueEnqueue(queue, &x);
    QueueEnqueue(queue, &y);
    QueueEnqueue(queue, &z);

    PrintTest("First value before dequeue is first element",
              10 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Size after first dequeue", 2 == QueueSize(queue));
    PrintTest("Peek after first dequeue", 20 == *(int*) QueuePeek(queue));

    PrintTest("Second value before dequeue is second element",
              20 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Size after second dequeue", 1 == QueueSize(queue));
    PrintTest("Peek after second dequeue", 30 == *(int*) QueuePeek(queue));

    PrintTest("Third value before dequeue is third element",
              30 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Queue empty after all dequeues", QueueIsEmpty(queue));
    PrintTest("Size after all dequeues", 0 == QueueSize(queue));

    QueueDestroy(queue);

    return (SUCCESS);
}

static int TestMixedOperations(void)
{
    queue_t* queue = QueueCreate();
    int a = 1;
    int b = 2;
    int c = 3;
    int d = 4;

    if (NULL == queue)
    {
        return (FAIL);
    }

    QueueEnqueue(queue, &a);
    QueueEnqueue(queue, &b);

    PrintTest("Mixed first value before dequeue is 1",
              1 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    QueueEnqueue(queue, &c);
    QueueEnqueue(queue, &d);

    PrintTest("Mixed second value before dequeue is 2",
              2 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Mixed third value before dequeue is 3",
              3 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Mixed fourth value before dequeue is 4",
              4 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Mixed queue is empty", QueueIsEmpty(queue));
    PrintTest("Mixed queue size is 0", 0 == QueueSize(queue));

    QueueDestroy(queue);

    return (SUCCESS);
}

static int TestSingleElement(void)
{
    queue_t* queue = QueueCreate();
    int x = 100;

    if (NULL == queue)
    {
        return (FAIL);
    }

    QueueEnqueue(queue, &x);

    PrintTest("Single element size is 1", 1 == QueueSize(queue));
    PrintTest("Single element peek is correct",
              100 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Queue empty after single dequeue", QueueIsEmpty(queue));
    PrintTest("Size after single dequeue is 0", 0 == QueueSize(queue));

    QueueDestroy(queue);

    return (SUCCESS);
}

static int TestEnqueueAfterEmpty(void)
{
    queue_t* queue = QueueCreate();
    int x = 5;
    int y = 15;

    if (NULL == queue)
    {
        return (FAIL);
    }

    QueueEnqueue(queue, &x);

    PrintTest("First value before dequeue is 5", 5 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Queue is empty before refill", QueueIsEmpty(queue));

    QueueEnqueue(queue, &y);

    PrintTest("Size after enqueue to empty queue", 1 == QueueSize(queue));
    PrintTest("Peek after enqueue to empty queue",
              15 == *(int*) QueuePeek(queue));

    QueueDequeue(queue);

    PrintTest("Queue empty after refill test", QueueIsEmpty(queue));

    QueueDestroy(queue);

    return (SUCCESS);
}

static int TestPeekDoesNotRemove(void)
{
    queue_t* queue = QueueCreate();
    int x = 7;
    int y = 8;
    size_t size_before = 0;
    size_t size_after = 0;

    if (NULL == queue)
    {
        return (FAIL);
    }

    QueueEnqueue(queue, &x);
    QueueEnqueue(queue, &y);

    size_before = QueueSize(queue);

    PrintTest("Peek returns first value", 7 == *(int*) QueuePeek(queue));

    size_after = QueueSize(queue);

    PrintTest("Peek does not change size", size_before == size_after);
    PrintTest("Peek still returns same first value",
              7 == *(int*) QueuePeek(queue));

    QueueDestroy(queue);

    return (SUCCESS);
}

static int TestAppendTwoQueues(void)
{
    queue_t* dest = QueueCreate();
    queue_t* src = QueueCreate();

    int a = 10;
    int b = 20;
    int c = 30;
    int d = 40;

    if (NULL == dest || NULL == src)
    {
        return (FAIL);
    }

    QueueEnqueue(dest, &a);
    QueueEnqueue(dest, &b);

    QueueEnqueue(src, &c);
    QueueEnqueue(src, &d);

    QueueAppend(dest, src);

    PrintTest("Append two queues dest size is 4", 4 == QueueSize(dest));

    PrintTest("Append two queues src is empty", QueueIsEmpty(src));

    PrintTest("Append first value is 10", 10 == *(int*) QueuePeek(dest));
    QueueDequeue(dest);

    PrintTest("Append second value is 20", 20 == *(int*) QueuePeek(dest));
    QueueDequeue(dest);

    PrintTest("Append third value is 30", 30 == *(int*) QueuePeek(dest));
    QueueDequeue(dest);

    PrintTest("Append fourth value is 40", 40 == *(int*) QueuePeek(dest));
    QueueDequeue(dest);

    PrintTest("Append dest empty after all dequeues", QueueIsEmpty(dest));

    QueueDestroy(dest);
    QueueDestroy(src);

    return (SUCCESS);
}

static int TestAppendEmptySource(void)
{
    queue_t* dest = QueueCreate();
    queue_t* src = QueueCreate();

    int a = 10;
    int b = 20;

    if (NULL == dest || NULL == src)
    {
        return (FAIL);
    }

    QueueEnqueue(dest, &a);
    QueueEnqueue(dest, &b);

    QueueAppend(dest, src);

    PrintTest("Append empty source dest size stays 2", 2 == QueueSize(dest));

    PrintTest("Append empty source src is still empty", QueueIsEmpty(src));

    PrintTest("Append empty source first value is 10",
              10 == *(int*) QueuePeek(dest));
    QueueDequeue(dest);

    PrintTest("Append empty source second value is 20",
              20 == *(int*) QueuePeek(dest));
    QueueDequeue(dest);

    PrintTest("Append empty source dest is empty after remove",
              QueueIsEmpty(dest));

    QueueDestroy(dest);
    QueueDestroy(src);

    return (SUCCESS);
}

static int TestAppendToEmptyDestination(void)
{
    queue_t* dest = QueueCreate();
    queue_t* src = QueueCreate();

    int a = 30;
    int b = 40;

    if (NULL == dest || NULL == src)
    {
        return (FAIL);
    }

    QueueEnqueue(src, &a);
    QueueEnqueue(src, &b);

    QueueAppend(dest, src);

    PrintTest("Append to empty dest size is 2", 2 == QueueSize(dest));

    PrintTest("Append to empty dest src is empty", QueueIsEmpty(src));

    PrintTest("Append to empty dest first value is 30",
              30 == *(int*) QueuePeek(dest));
    QueueDequeue(dest);

    PrintTest("Append to empty dest second value is 40",
              40 == *(int*) QueuePeek(dest));
    QueueDequeue(dest);

    PrintTest("Append to empty dest becomes empty", QueueIsEmpty(dest));

    QueueDestroy(dest);
    QueueDestroy(src);

    return (SUCCESS);
}