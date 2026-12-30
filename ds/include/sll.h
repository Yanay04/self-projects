/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Header file for a singly linked list.
 * works with iterators and stored data as void* .
 *
 *****************************/

#ifndef DS_SLL_H
#define DS_SLL_H

#include <stdlib.h> /* size_t */

typedef struct sll sll_t;
typedef struct sll_node* sll_iterator_t;

/*
   Description:
   create Sinsly linked List

   Return: pointer to the new sll, when fail return NULL
   Complexity: O(1) time | O(1) space
*/
sll_t* SLLCreate();

/*
   Description:
   destroy the list

   Complexity: O(n) time | O(1) space
   n - number of elements
   Args: pointer to list
*/
void SLLDestroy(sll_t* list);

/*
   Description:
   create a new element and insert data to it

   Return: iterator to the inserted element, Malloc fail retuen end iterator
   Complexity: O(1) time | O(1) space
   Args: iterator and pointer to data
*/
sll_iterator_t SLLInsertBefore(sll_iterator_t iterator, void* data, sll_t* list);

/*
   Description:
   remove an element from the sll

   Complexity: O(1) time | O(1) space
   Args: iterator
*/
sll_iterator_t SLLRemove(sll_iterator_t iterator, sll_t* list);

/*
   Description:
   a refrence to the data stored in the element

   Return: reference to the value
   Complexity: O(1) time | O(1) space
   Args: iterator
*/
void* SLLGetValue(sll_iterator_t iterator);

/*
   Description:
   sets a value of a element, by refrence(pointer to the data)

   Complexity: O(1) time | O(1) space
   Args: iterator and a referance to the data
*/
void SLLSetValue(sll_iterator_t iterator, void* new_data);

/*
   Description:
   returns number of elements in the list

   Return: number of elements in a list
   Complexity: O(n) time | O(1) space
   n - number of elements in the list
   Args: singly linked list
   Preconditions: sll must not be NULL.
*/
size_t SLLSize(const sll_t* list);

/*
   Description:
   checks if a list is empty

   Return: true if empty, false if not
   Complexity: O(1) time | O(1) space
   Args: singly linked list
   Preconditions: sll must not be NULL.
*/
int SLLIsEmpty(const sll_t* list);

/*
   Description:
   return an iterrator to first element.

   Return: iterator to the first element.
   Complexity: O(1) time | O(1) space
   Args: singly linked list
   Preconditions: sll must not be NULL.
*/
sll_iterator_t SLLBegin(const sll_t* list);

/*
   Description:
   iterates to the next element in the linked list

   Return: iterator to next element
   Complexity: O(1) time | O(1) space
   Args: iterator
   Special cases: can use with end iterator
*/
sll_iterator_t SLLNext(sll_iterator_t iterator);

/*
   Description:
   returns iterator the end of the list

   Return: iterator to the end of the list
   Complexity: O(1) time | O(1) space
   Args: singly linked list
   Preconditions: sll must not be NULL.
*/
sll_iterator_t SLLEnd(const sll_t* list);

/* typedef for function calling from the user */
typedef int (*action_t)(void* data, void* args);

/*
   Description:
   apply a action to elements in range

   Return: status
   Complexity: O(n * t) time |  O(s) space
   n - range size
   t - time complexity of the function
   s - space complexity of the function

   Args: range of iterators, pointer to func, func args(if nessesery)
   Preconditions: func must not be NULL.
*/
sll_iterator_t SLLForEach(sll_iterator_t from, sll_iterator_t to, action_t, void* args);

/* typedef for function calling from the user */
typedef int (*is_match_t)(const void* data, const void* args);

/*
   Description:
   retern the first iterator that match the target

   Return: status
   iterator the matching linked list element, end iterator if we havent, return
   end iterator Complexity: O(n * t) time |  O(s) space n - range size t - time
   complexity of the function s - space complexity of the function

   Args: range of iterators, pointer to match function and a target
   Preconditions: func must not be NULL.
*/
sll_iterator_t SLLFind(sll_iterator_t from, sll_iterator_t to, is_match_t, void* args);

/*
   Description:
   compares iterators if they are the same or not

   Return: true if equal, false if not
   Complexity: O(1) time | O(1) space
Args: 2 iterators
*/
int SLLIsSameIterator(sll_iterator_t iter1, sll_iterator_t iter2);

/*
   Description:
   catinate src to dest, and empty src

   Complexity: O(1) time |O(1)  space
   Args: destination list, source list to append
   Preconditions: the lists must not be NULL.
*/
void SLLAppend(sll_t* dest, sll_t* src);

#endif /* DS_SLL_H */