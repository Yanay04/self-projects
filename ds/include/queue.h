/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Header file for a queue data structure.
 * based on linked list and works by FIFO principle.
 *****************************/

#ifndef DS_QUEUE_H
#define DS_QUEUE_H
#include "sll.h"   /* sll API for reuse */
#include <stdio.h> /* size_t */

typedef struct queue queue_t;

/*
   Description:
   create Queue

   Return: pointer to the new queue, when fail return NULL
   Complexity: O(1) time | O(1) space
*/
queue_t* QueueCreate();

/*
   Description:
   destroy the Queue

   Complexity: O(n) time | O(1) space
   n - number of elements
   Args: pointer to queue
*/
void QueueDestroy(queue_t* queue);

/*
   Description:
    insert new data.

   Return: success/fail status.
   Complexity: O(1) time | O(1) space
   Args: queue and pointer to data
*/
int QueueEnqueue(queue_t* queue, void* data);

/*
   Description:
   remove a data from the queue

   Complexity: O(1) time | O(1) space
   Args: queue
*/
void QueueDequeue(queue_t* queue);

/*
   Description:
   a reference to the first data stored in the queue

   Return: reference to the value
   Complexity: O(1) time | O(1) space
   Args: queue
*/
void* QueuePeek(queue_t* queue);

/*
   Description:
   return the size of data in the queue

   Return: size of data in the queue
   Complexity: O(n) time | O(1) space
   n - number of data in the list
   Args: queue
   Preconditions: queue must not be NULL.
*/
size_t QueueSize(const queue_t* queue);

/*
   Description:
   checks if a list is empty

   Return: true if empty, false if not
   Complexity: O(1) time | O(1) space
   Args: queue
   Preconditions: queue must not be NULL.
*/
int QueueIsEmpty(const queue_t* queue);

/*
   Description:
   catinate src to dest, and empty src

   Complexity: O(1) time |O(1)  space
   Args: destination queue, source queue to append
   Preconditions: the queues must not be NULL.
*/
void QueueAppend(queue_t* dest, queue_t* src);

#endif