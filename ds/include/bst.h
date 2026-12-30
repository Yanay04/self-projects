/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Binary Search Tree API
 * 
 *****************************/

#ifndef DS_BST_H
#define DS_BST_H

#include <stddef.h> /* size_t */

typedef struct bst bst_t;
typedef struct bst_node* bst_iterator_t;

/*
   Description:
   comparison function used to maintain tree order.

    Return:negative value if data1 comes before data2,
           zero if equal,
           positive value if data1 comes after data2
   Complexity: O(t) time | O(s) space
   t - time of the given function.
   s - space of the given fucntion.
   Args: data1, data2, params.
   Special cases:
*/
typedef int (*bst_compare_t)(const void* data1, const void* data2, void* param);

/*
   Description:
   Action function for BSTForEach.

   Return: 0 on success, non-zero on fail.
   Complexity: O(t) time | O(s) space
   t - time of the given action.
   s - space of the given action.
   Args: data, params.
   Special cases:
*/
typedef int (*bst_action_t)(void* data, void* param);

/*
   Description: Creates a new binary search tree.
   
   Return: Reference to bst, if fail returns NULL.
   Complexity: O(1) time | O(1) space
   Args: compare function , parmaters.
   Special cases: 
*/
bst_t* BSTCreate( bst_compare_t compare, void* param);

/*
   Description:
   Destroy the tree and free all the resurces.

   Complexity: O(n) time | O(1) space
   n - number of elements.
   Args: binary search tree.
   Special cases:
*/
void BSTDestroy(bst_t* tree);

/*
   Description:
   Insert new element by the compare logic.

   Return: The new bst iterator, end iterator if fail.
   Complexity: O(log(n)) time | O(1) space
   n - number of elements.
   Args: bst tree, data.
   Special cases: if there is duplication, return the original iterator.
*/
bst_iterator_t BSTInsert(bst_t* tree, void* data);

/*
   Description:
   Remove the selected element from the tree.

   Return:
   Complexity: O(1) time | O(1) space
   Args: bst iterator.
*/
bst_iterator_t BSTRemove(bst_iterator_t iter);

/*
   Description:
   Find data by the compare logic.

   Return: Bst iterator of the find data, end iterator if don't find.
   Complexity: O(log(n)) time | O(1) space
   n - number of elements.
   Args: bst tree, data.
*/
bst_iterator_t BSTFind(const bst_t* tree, const void* data);

/*
   Description:
   Calculate the size of the tree.

   Return: Size of the tree.
   Complexity: O(n) time | O(1) space
   n - number of elements.
   Args: bst tree.
*/
size_t BSTSize(const bst_t* tree);

/*
   Description:
   Check if the tree is empty.

   Return: 1 if empty, 0 if not empty.
   Complexity: O(1) time | O(1) space
   Args: bst tree.
*/
int BSTIsEmpty(const bst_t* tree);

/*
   Description:
   Implement action logic on the elements on range.

   Return: 0 on success, non zero on fail.
   Complexity: O(n) time | O(1) space
   n - number of elements.
   Args: bst iterator from, bst iterator to, action, param.
*/
int BSTForEach(bst_iterator_t from, bst_iterator_t to, bst_action_t action, void* param);

/*
   Description:
   Get access to the begin iterator of the tree

   Return: Begin bst iterator.
   Complexity: O(1), worst - O(log(n)) time | O(1) space
   n - number of elements.
   Args: bst tree.
*/
bst_iterator_t BSTBegin(const bst_t* tree);

/*
   Description:
   Get access to the end of the tree

   Return: End bst iterator.
   Complexity: O(1) time | O(1) space
   Args: bst tree.
*/
bst_iterator_t BSTEnd(const bst_t* tree);

/*
   Description:
   Get access to the next iterator.

   Return: Next bst iterator.
   Complexity: O(1) time | O(1) space
   Args: bst iterator.
   Special cases: next for end iterator is undefined.
*/
bst_iterator_t BSTNext(bst_iterator_t iter);

/*
   Description:
   Get access to the prev iterator.

   Return: prev bst iterator.
   Complexity: O(1) time | O(1) space
   Args: bst iterator..
   Special cases: prev for begin itertator is undefined.
*/
bst_iterator_t BSTPrev(bst_iterator_t iter);

/*
   Description:
   Get the data of the element.

   Return: Refernce to the data.
   Complexity: O(1) time | O(1) space
   Args: bst iterator.
*/
void* BSTGetData(const bst_iterator_t iter);

/*
   Description:
   Check if 2 iterators is the same one.

   Return: 1 if same, 0 if not same.
   Complexity: O(1) time | O(1) space
   Args: 2 bst iterators.
*/
int BSTIsSameIter(const bst_iterator_t iter1, const bst_iterator_t iter2);

#endif /* DS_BST_H */