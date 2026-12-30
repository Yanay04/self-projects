/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description: Recursive implementation of a self-balancing Binary
 * Search Tree (AVL).
 *
 ***********************************************/
#ifndef DS_AVL_H
#define DS_AVL_H

#include <stddef.h> /* size_t */

#include "dll.h" /* DLL API*/

typedef enum traverse_order
{
    PRE_ORDER = 0,
    IN_ORDER,
    POST_ORDER,

    NUM_OF_TRAVERSE
} traverse_order_t;

typedef enum insert_status
{
    SUCCESS = 0,
    EXIST,
    FAIL,

    NUM_OF_STATUS
} insert_status_t;

typedef struct avl avl_t;

/*
   Description: compares two keys

   Return:
   negative value if key1 is smaller than key2
   0 if the keys are equal
   positive value if key1 is greater than key2

   Complexity: O(1) time | O(1) space

   Args:
   key1 - first key
   key2 - second key
   param - user parameter
*/
typedef int (*avl_compare_t)(const void* key1, const void* key2, void* param);

/*
   Description: performs an action on a value

   Return:
   0 on success
   non-zero value on failure

   Complexity: depends on the implementation

   Args:
   data - value to process
   param - user parameter
*/
typedef int (*avl_action_t)(void* data, void* param);

/*
   Description: checks whether a value matches a given condition

   Return:
   non-zero value if the value matches
   0 otherwise

   Complexity: depends on the implementation

   Args:
   value - value to check
   is_match_param - user parameter
*/
typedef int (*avl_is_match_t)(const void* value, const void* is_match_param);

/*
   Description: creates an empty avl

   Return:
   pointer to the created avl on success
   NULL on failure

   Complexity: O(1) time | O(1) space

   Args:
   compare - key comparison function
   param - parameter for comparison function
*/
avl_t* AVLCreate(avl_compare_t compare, void* param);

/*
   Description: destroys an avl

   Complexity: O(n) time | O(log n) space
   n - number of elements in an avl

   Args:
   avl - avl reference
*/
void AVLDestroy(avl_t* avl);

/*
   Description: inserts a key-value pair into an avl

   Return:
   0 on success
   non-zero value on failure

   Complexity: O(log n) time | O(log n) space
   n - number of elements in an avl

   Args:
   avl - avl reference
   key - key to insert
   value - value associated with the key
*/
int AVLInsert(avl_t* avl, void* key, void* value);

/*
   Description: removes a key-value pair from an avl by key

   Complexity: O(log n) time | O(log n) space
   n - number of elements in an avl

   Args:
   avl - avl reference
   data - key to remove
*/
void AVLRemove(avl_t* avl, const void* key);

/*
   Description: finds a value in an avl by key

   Return:
   pointer to the matching value
   NULL if the key was not found

   Complexity: O(log n) time | O(1) space
   n - number of elements in an avl

   Args:
   avl - avl reference
   data - key to find
*/
void* AVLFind(const avl_t* avl, const void* key);

/*
   Description: returns number of nodes in an avl

   Return:
   number of nodes in a tree

   Complexity: O(n) time | O(log n) space
   n - number of elements in an avl

   Args:
   avl - avl reference
*/
size_t AVLSize(const avl_t* avl);

/*
   Description: checks if an avl is empty

   Return:
   non-zero value if the avl is empty
   0 otherwise

   Complexity: O(1) time | O(1) space

   Args:
   avl - avl reference
*/
int AVLIsEmpty(const avl_t* avl);

/*
   Description: returns the height of an avl

   Return:
   height of the avl

   Complexity: O(1) time | O(1) space

   Args:
   avl - avl reference
*/
size_t AVLHeight(const avl_t* avl);

/*
   Description: performs an action on every value in an avl
   according to the given traversal order

   Return:
   0 on success
   first non-zero value returned by action on failure

   Complexity: O(n) time | O(log n) space
   n - number of elements in an avl

   Args:
   avl - avl reference
   action - action function
   param - parameter for action function
   traverse_order - requested traversal order
*/
int AVLForEach(avl_t* avl, avl_action_t action, void* param, traverse_order_t traverse_order);

/*
   Description: inserts all matching values into a destination list

   Return:
   0 on success
   non-zero value on failure

   Complexity: O(n) time | O(log n) space
   n - number of elements in an avl

   Args:
   avl - avl reference
   is_match - value matching function
   is_match_param - parameter for matching function
   dest_list - destination list for matching values
*/
int AVLMultiFind(const avl_t* avl, avl_is_match_t is_match, void* is_match_param, dll_t* dest_list);

/*
   Description: removes all nodes whose values match a given condition

   Return:
   0 on success
   non-zero value on failure

   Complexity: O(n log n) time | O(n) space
   n - number of elements in an avl

   Args:
   avl - avl reference
   is_match - value matching function
   is_match_param - parameter for matching function
*/
int AVLMultiRemove(avl_t* avl, avl_is_match_t is_match, void* is_match_param);

#endif /* DS_AVL_H */
