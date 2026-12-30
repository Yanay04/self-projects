/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description: Heap abstract data type 
 * for storing and retrieving elements by priority.
 ***********************************************/

#ifndef WD_HEAP_H_
#define WD_HEAP_H_

#include <stddef.h> /* size_t */

typedef struct heap heap_t;

/*
   Description: compares two values
   
   Return:
   negative value if val1 is smaller than val2
   0 if the values are equal
   positive value if val1 is greater than val2

   Complexity: depends on the user implementation

   Args:
   val1 - first value
   val2 - second value
   param - user parameter
*/
typedef int (*heap_compare_func_t)(const void* val1, const void* val2, void* param);

/*
   Description: checks whether a value matches a given condition
   
   Return:
   non-zero value if the value matches
   0 otherwise

   Complexity: depends on the user implementation

   Args:
   value - value to check
   is_match_param - user parameter

*/
typedef int (*heap_is_match_t)(const void* value, const void* is_match_param);

/*
   Description: creates a new binary heap
   
   Return:
   Reference to the created heap on success,
   NULL on failure

   Complexity: O(1) time | O(n) space
   n - capacity * sizeof(void*)

   Args:
   capacity - initial heap capacity
   compare - comparison function
   param - user parameter passed to the compare function

*/
heap_t* HeapCreate(size_t capacity, heap_compare_func_t compare, void* param);

/*
   Description: destroys the heap and releases all allocated resources
   
   Complexity: O(1) time | O(1) space

   Args:
   heap - heap to destroy
*/
void HeapDestroy(heap_t* heap);

/*
   Description: inserts a new element into the heap
   
   Return:
   0 on success, non-zero on failure

   Complexity: O(log n) time | O(1) space
   n - number of elements

   Args:
   heap - destination heap
   data - element to insert
*/
int HeapPush(heap_t* heap, void* data);

/*
   Description: removes the highest-priority element from the heap

   Complexity: O(log n) time | O(1) space
   n - number of elements

   Args:
   heap - heap to remove the top element from
*/
void HeapPop(heap_t* heap);

/*
   Description: returns the first element in the heap
   
   Return:
   Reference to the top element

   Complexity: O(1) time | O(1) space

   Args:
   heap - heap to inspect
*/
void* HeapPeek(const heap_t* heap);

/*
   Description: returns the number of elements in the heap
   
   Return:
   Number of elements currently stored in the heap

   Complexity: O(1) time | O(1) space

   Args:
   heap - heap to inspect
*/
size_t HeapSize(const heap_t* heap);

/*
   Description: removes the first element matching the given predicate
   
   Return:
   Reference to the removed element on success,
   NULL if no matching element is found

   Complexity: O(n) time | O(1) space
   n - number of elements

   Args:
   heap - heap to remove an element from
   data - value used for matching
   is_match_func - matching function
*/
void* HeapRemove(heap_t* heap, void* data, heap_is_match_t is_match_func);

/*
   Description: checks whether the heap is empty
   
   Return:
   1 if the heap is empty,
   0 otherwise

   Complexity: O(1) time | O(1) space

   Args:
   heap - heap to inspect
*/
int HeapIsEmpty(const heap_t* heap);

#endif /* WD_HEAP_H_ */
