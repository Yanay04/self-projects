/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Header file for doubly linked list implematation.
 * 
 *****************************/

#ifndef DS_DLL_H
#define DS_DLL_H

#include <stddef.h> /* size_t */

typedef struct dll dll_t;
typedef struct dll_node* dll_iterator_t;


/*
   Description:
   pointer to action function used by DLLForEach.
   The function gets element data and user args.

   Return: 0 on success, non-zero on fail
   Args: data pointer and args pointer
*/
typedef int (*dll_action_t)(void* data, void* args);

/*
   Description:
   pointer to match function used by DLLFind and DLLMultiFind.
   The function checks if data matches args.

   Return: true if match, false if not
   Args: data pointer and args pointer
*/
typedef int (*dll_is_match_t)(const void* data, const void* args);

/*
   Description:
   Creates a new doubly linked list.

   Return: Pointer to the created list.
   Complexity: O(1) time | O(1) space

   Special cases:
   Returns NULL if allocation fails.
*/
dll_t* DLLCreate(void);

/*
   Description:
   destroy the list

   Complexity: O(n) time | O(1) space
   n - number of elements
   Args: pointer to dll
*/
void DLLDestroy(dll_t* list);

/*
   Description:
   create a new element before the iterator and insert data to it.

   Return: iterator to the inserted element, if fails return the given iterator
   Complexity: O(1) time | O(1) space
   Args: iterator and pointer to data
*/
dll_iterator_t DLLInsert(dll_iterator_t where, void* data);

/*
   Description:
   Removes the element at the given iterator.

   Return: Iterator to the next element.
   Complexity: O(1) time | O(1) space
   Args: iter - element to remove.
   Special cases: Undefined behavior if iter is end iterator.
*/
dll_iterator_t DLLRemove(dll_iterator_t iter);

/*
   Description:
   Returns iterator to the first element.

   Return: Iterator to first element.
   Complexity: O(1) time | O(1) space
   Args: dll - target list.
   Special cases: Returns end iterator if list is empty.
*/
dll_iterator_t DLLBegin(const dll_t* list);

/*
   Description:
   Returns iterator to the end element.

   Return: End iterator.
   Complexity: O(1) time | O(1) space
   Args: dll - target list.
*/
dll_iterator_t DLLEnd(const dll_t* list);

/*
   Description:
   Returns iterator to the next element.

   Return: Next iterator.
   Complexity: O(1) time | O(1) space
   Args: iter - current iterator.
   Special cases: Undefined behavior if iter is invalid.
*/
dll_iterator_t DLLNext(dll_iterator_t iter);


/*
   Description:
   Returns iterator to the previous element.

   Return: Previous iterator.
   Complexity: O(1) time | O(1) space

   Args: iter - current iterator.
   Special cases: Undefined behavior if iter is invalid.
*/
dll_iterator_t DLLPrev(dll_iterator_t iter);

/*
   Description:
   Compares two iterators.

   Return: 1 if equal, 0 otherwise.
   Complexity: O(1) time | O(1) space
   Args: iter1, iter2 - iterators to compare.

*/
int DLLIsSameIter(dll_iterator_t iter1, dll_iterator_t iter2);


/*
   Description:
   Returns data stored in the element.

   Return: Pointer to stored data.
   Complexity: O(1) time | O(1) space
   Args: iter - target iterator.
   Special cases: Undefined behavior if iter is invalid.
*/
void* DLLGetData(dll_iterator_t iter);

/*
   Description:
   Replaces data stored in the element.
   
   Complexity: O(1) time | O(1) space
   Args: 
   iter - target iterator. 
   data - new data pointer.
   Special cases: Undefined behavior if iter is invalid.
*/
void DLLSetData(dll_iterator_t iter, void* new_data);


/*
   Description:
   Counts the number of elements in the list.

   Return: Number of elements.
   Complexity: O(n) time | O(1) space
   n - number of elements
   Args: dll - target list.
   Special cases: Undefined behavior if dll is NULL.
*/
size_t DLLSize(const dll_t* list);

/*
   Description:
   Checks whether the list is empty.

   Return: SUCCESS if empty, FAIL otherwise.
   Complexity: O(1) time | O(1) space
   Args: dll - target list.
   Special cases: Undefined behavior if dll is NULL.
*/
int DLLIsEmpty(const dll_t* list);

/*
   Description:
   Inserts a new element at the beginning of the list.

   Return: 0 on success, non zero on failure.
   Complexity: O(1) time | O(1) space
   Args:
   dll - target list.
   data - data to insert.
*/
int DLLPushFront(dll_t* list, void* data);

/*
   Description:
   Inserts a new element at the end of the list.

   Return: 0 on success, non zero on failure.
   Complexity: O(1) time | O(1) space
   Args:
   dll - target list.
   data - data to insert.
*/
int DLLPushBack(dll_t* list, void* data);

/*
   Description:
   Removes the first element from the list.

   Return: Data pointer of removed element.
   Complexity: O(1) time | O(1) space
   Args: dll - target list.
   Special cases: Undefined behavior if list is empty.
*/
void* DLLPopFront(dll_t* list);

/*
   Description:
   Removes the last element from the list.

   Return: Data pointer of removed element.
   Complexity: O(1) time | O(1) space
   Args: dll - target list.
   Special cases:
   Undefined behavior if list is empty.
*/
void* DLLPopBack(dll_t* list);

/*
   Description:
   Searches for the first matching element in range [from, to).

   Return: Iterator to matching element or to if not found.
   Complexity: O(n * t) time | O(s) space
    n - range size
    t - time complexity of the matching function
    s - space complexity of the matching function
   Args:
   from - range start.
   to - range end.
   is_match - matching function.
   args - comparison argument.
*/
dll_iterator_t DLLFind(dll_iterator_t from, dll_iterator_t to, dll_is_match_t is_match, const void* args);

/*
   Description:
   Applies an action on all elements in range [from, to).

   Return: 0 on success, non-zero on failure.
   Complexity: O(n * t) time | O(s) space
    n - range size
    t - time complexity of the action function
    s - space complexity of the action function
   Args:
   from - range start.
   to - range end.
   action - operation function.
   args - action argument.
   Special cases: Stops on first failure.
*/
int DLLForEach(dll_iterator_t from, dll_iterator_t to, dll_action_t action, void* args);

/*
   Description:
   Finds all matching elements in range [from, to)
   and stores them in output_list.

   Return: 0 on success, non-zero on failure.
   Complexity: O(n * t) time | O(s) space
    n - range size
    t - time complexity of the matching function
    s - space complexity of the matching function
   Args:
   from - range start.
   to - range end.
   is_match - matching function.
   args - comparison argument.
   target - destination list.
   Special cases: Undefined behavior if output_list is NULL.
*/
int DLLMultiFind(dll_iterator_t from, dll_iterator_t to, dll_is_match_t is_match, const void* args, dll_t* target);

/*
   Description:
   Moves range [from, to) before where.

   Complexity:O(1) time | O(1) space
   Args:
   where - destination position.
   from - first element in range.
   to - one past last element in range.
   Special cases: Source and destination may belong to the same list.
*/
void DLLSplice(dll_iterator_t where, dll_iterator_t from, dll_iterator_t to);

#endif /* DS_DLL_H */
