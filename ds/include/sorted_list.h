/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Header file for sorted linked list implematation.
 * 
 *****************************/

#ifndef DS_SORTED_LIST_H
#define DS_SORTED_LIST_H

#include "dll.h" /* dll API for reuse */
#include <stddef.h> /* size_t */

   /* Description:
   comparison function used to maintain sorted order.

   Return: negative value if data1 comes before data2,
           zero if equal,
           positive value if data1 comes after data2

   Args: two data pointers and user parameter
*/

typedef int (*sorted_compare)(const void* data1, const void* data2, void* param);

typedef struct sortedlist sortedlist_t;

typedef struct sortedlist_iterator
{
   dll_iterator_t dll_iter;

   #ifndef NDEBUG
   sortedlist_t* origin_list;
   #endif

}sortedlist_iterator_t;

/*
   Description:
   pointer to action function used by SortedListForEach.
   The function gets element data and user args.

   Return: 0 on success, non-zero on fail
   Args: data pointer and args pointer
*/
typedef int (*sorted_action_t)(void* data, void* args);

/*
   Description:
   pointer to match function used by SortedListFind.
   The function checks if data matches args.

   Return: true if match, false if not
   Args: data pointer and args pointer
*/
typedef int (*sorted_is_match_t)(const void* data, const void* args);

/*
   Description: creates a new sorted linked list.
   
   Return: pointer to the created list
   Complexity: O(1) time | O(1) space
   Args: compare function and user parameters.
   Special cases: NULL if allocation fails
*/
sortedlist_t* SortedListCreate(sorted_compare compare, void* param);

/*
   Description: Destroy the list.
   
   Complexity: O(n) time | O(1) space
   n - number of elements in the list.
   Args: pointer to sorted list
*/
void SortedListDestroy(sortedlist_t* list);

/*
   Description: insert data to the list according to sorting rules.
   
   Return: iterator to the inserted element, if fails return the end iterator
   Complexity: O(n) time | O(1) space
   n - number of elements in the list
   Args: pointer to sorted list , data to insert
   Special cases: undefined behavior if list is NULL.
*/
sortedlist_iterator_t SortedListInsert(sortedlist_t* list, void* data);

/*
   Description:
   Returns iterator to the first element.

   Return: Iterator to first element.
   Complexity: O(1) time | O(1) space
   Args: sorted list - target list.
*/
sortedlist_iterator_t SortedListBegin(const sortedlist_t* list);

/*
   Description:
   Returns iterator to the end element.

   Return: End iterator.
   Complexity: O(1) time | O(1) space
   Args: sorted list - target list.
*/
sortedlist_iterator_t SortedListEnd(const sortedlist_t* list);

/*
   Description:
   Returns iterator to the next element.

   Return: Next iterator.
   Complexity: O(1) time | O(1) space
   Args: iter - current iterator.
*/
sortedlist_iterator_t SortedListNext(sortedlist_iterator_t iter);

/*
   Description:
   Returns iterator to the previous element.

   Return: Previous iterator.
   Complexity: O(1) time | O(1) space

   Args: iter - current iterator.
*/
sortedlist_iterator_t SortedListPrev(sortedlist_iterator_t iter);

/*
   Description:
   Removes the element at the given iterator.

   Return: Iterator to the next element.
   Complexity: O(1) time | O(1) space
   Args: iter - element to remove.
*/
sortedlist_iterator_t SortedListRemove(sortedlist_iterator_t iter);

/*
   Description:
   Compares two iterators.

   Return: 1- SUCCESS if equal, 0 -FAIL otherwise.
   Complexity: O(1) time | O(1) space
   Args: iter1, iter2 - iterators to compare.

*/
int SortedListIterIsEqual(sortedlist_iterator_t iter1, sortedlist_iterator_t iter2);

/*
   Description:
   Returns data stored in the element.

   Return: Pointer to stored data.
   Complexity: O(1) time | O(1) space
   Args: iter - target iterator.
*/
void* SortedListGetData(sortedlist_iterator_t iter);

/*
   Description: Counts the number of elements in the list.

   Return: number of elements in the list. 
   Complexity: O(n) time | O(1)  space
   n - number of elements
   Args: pointer to sorted list
*/
size_t SortedListSize(const sortedlist_t* list);

/*
   Description:
   Checks whether the list is empty.

   Return: 1 if empty, 0 otherwise.
   Complexity: O(1) time | O(1) space
   Args: list - target list.
*/
int SortedListIsEmpty(const sortedlist_t* list);

/*
   Description:
   Removes the first element from the list.

   Return: Data pointer of removed element.
   Complexity: O(1) time | O(1) space
   Args: list - target list.
*/
void* SortedListPopFront(sortedlist_t* list);

/*
   Description:
   Removes the last element from the list.

   Return: Data pointer of removed element.
   Complexity: O(1) time | O(1) space
   Args: list - target list.
*/
void* SortedListPopBack(sortedlist_t* list);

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
int SortedListForEach(sortedlist_iterator_t from, sortedlist_iterator_t to, sorted_action_t action, void* args);

/*
   Description: 
   finds data in sorted range.

   Return: 
   Complexity: O(n) time | O(1) space
   n - range size
   Args: list , range iterators, pointer to data to find
*/
sortedlist_iterator_t SortedListFindIf(sortedlist_iterator_t from, sortedlist_iterator_t to, sorted_is_match_t is_match,
                             const void* args);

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
sortedlist_iterator_t SortedListFind(sortedlist_t* list, sortedlist_iterator_t from, sortedlist_iterator_t to,
                           const void* data);
/*
   Description:
   merging 2 sorted lists
 
   Complexity: O(n+m)  time | O(1) space
   n - number of elemments in src
   m - number of elements in dest
   Args: destination list, source list
*/
void SortedListMerge( sortedlist_t* dest, sortedlist_t* src);

#endif /* DS_SORTED_LIST_H */