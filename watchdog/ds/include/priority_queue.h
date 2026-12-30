/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: pririoty queue API.
 * Elements are maintained according to a user-provided 
 * comparison function and can be inserted, removed and
 * searched efficiently.
 *****************************/

#ifndef WD_PRIORITY_QUEUE_H_
#define WD_PRIORITY_QUEUE_H_

#include <stddef.h> /*size_t*/

typedef struct priority_queue priority_queue_t;

    /*
       Description: function to compare two datas by params.
    
       Return: if data1 > data2 then positive value, if equal returns 0 , negative value if data1 < data2.
       Complexity: O(t) time | O(s) space
       t - time complexity of the function
       s - space complexity of the function
       Args: data1 , data2 and param refrences
    */
typedef int (*priority_compare_t)(const void* data1, const void* data2, void* param);
    
    /*
       Description: Pointer to a is_match function
    
       Return: true: 1,  false: 0
       Complexity: O(t) time | O(1) space
       t - time complexity of the function pointed to.
       Args: data , function args
    */
typedef int (*priority_queue_is_match_t)(const void* data,const void* args);

    /*  
       Description: creates a PriorityQueue
    
       Return: refrence to PriorityQueue
       Complexity: O(1) time | O(1) space
       Args: compare function, parameteres.
       Special Cases: if the create fails will return NULL.
    */
priority_queue_t* PriorityQueueCreate(priority_compare_t compare, void* param);

    /*
       Description: destroys a Priority Queue.
       Complexity: O(n) time | O(1)  space
       n - number of elements in the queue.

       Args: reference to queue.
    */
void PriorityQueueDestroy(priority_queue_t* p_queue);

    /*
       Description: inserts an element to the to the queue according to priority.
       
       Return: 0 on succsses, non zero on faliure.
       Complexity: O(n) time |  O(1) space
       n - number of elements in queue.
       Args: queue refrence and data to insert.
       Special cases: NULL queue will be resulted in undefiened behavior.
    */
int PriorityQueueEnqueue(priority_queue_t* p_queue, void* data);

    /*
       Description: removes an element from the top of the queue.
       
       Complexity: O(1) time | O(1) space
       Args: reference to queue.
       Special cases: NULL queue will be resulted in undefiened behavior.
    */
void PriorityQueueDequeue(priority_queue_t* p_queue);

    /*
       Description: returns refrence to the element in the head.
       
       Return: refrence to the element in the head.
       Complexity: O(1) time | O(1) space
       Special cases: NULL queue will be resulted in undefiened behavior.
    */
void* PriorityQueuePeek(const priority_queue_t* p_queue);

    /*
       Description: Returns number of elements in the queue.
    
       Return: number of elements in the queue.
       Complexity: O(n) time | O(1) space
       n - number of elements in the queue.
       Args: reference to queue.
       
       Special cases: NULL queue will be resulted in undefiened behavior
    */
size_t PriorityQueueSize(const priority_queue_t* p_queue);

    /*
       Description: checks if queue is empty.
    
       Return: 1 if empty, 0 otherwise.
       Complexity: O(1) time | O(1) space.
       Args: queue refrence.
       Special cases: NULL queue will be resulted in undefiened behavior.
    */
int PriorityQueueIsEmpty(const priority_queue_t* p_queue);

    /*
       Description: eares matching elements in the queue by function is_match by params
    
       Complexity: O(n * t) time | O(s) space
       n - number of elements in the queue.
       t - time complexity of the function.
       s - space complexity of the function.
       
       Args: refernce to queue , is match function, param to is match. 
       Special cases: NULL queue will be resulted in undefiened behavior.
    */
void* PriorityQueueErase(priority_queue_t* p_queue, priority_queue_is_match_t is_match, const void* param);

#endif /* WD_PRIORITY_QUEUE_H_ */


