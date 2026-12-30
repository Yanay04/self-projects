/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description: Sort API
 ***********************************************/
#ifndef DS_SORT_H
#define DS_SORT_H

#include <stddef.h> /* size_t */

typedef struct sll_node* sll_iterator_t;

/*
   Description:
   comparison function used to maintain tree order.

    Return:negative value if data1 comes before data2,
           positive value if data1 comes after data2
   Complexity: O(t) time | O(s) space
   t - time of the given function.
   s - space of the given fucntion.
   Args: data1, data2, param.
*/
typedef int (*sort_compare_t)(const void* data1, const void* data2, void* param);

/*
   Description: Sorting the given array using the bubble sort algorithm
 
   Complexity: O(n^2)  time |O(1)  space
   Args:
    arr  - Pointer to the first element of the sequence.
    size - Number of elements in the sequence.
    element_size - Size of each element in bytes.
    param - compare param.
*/
void BubbleSort(void* arr, size_t size, size_t element_size, sort_compare_t compare, void* param);

/*
   Description: Sorts the given sequence using the Selection Sort algorithm.

   Complexity:  O(n^2) time |  O(1) space

   Args:
    arr  - Pointer to the first element of the sequence.
    size - Number of elements in the sequence.
    element_size - Size of each element in bytes.
    param - compare param.

*/ 
void SelectionSort(void* arr, size_t size, size_t element_size, sort_compare_t compare, void* param);

/*
   Description: Sorts the given sequence using the insertion Sort algorithm.

   Complexity: O(n^2) time | O(1) space

   Args:
    arr  - Pointer to the first element of the sequence.
    size - Number of elements in the sequence.
    element_size - Size of each element in bytes.
    param - compare param.
*/ 
void InsertionSort(void* arr, size_t size, size_t element_size, sort_compare_t compare, void* param);

/*
   Description: Sorts the given sequence using the counting Sort algorithm.
   
   Complexity: O(n) time | O(n + k) space
   n - number of elements
   k - range of values
   Args: array , size of the array 
*/
void CountingSort(int* arr, size_t size);

/*
   Description: Sorts the given sequence using the Radix Sort algorithm.
   
   Complexity: O(d * n) time | O(n + k)  space
   d - number of digits
   n - number of elements
   k - Base Size( 10 in decimal)
   Args: array , size of the array
*/
void RadixSort(int* arr, size_t size);

/*
   Description: Sorts a given array using the Merge Sort algorithm.

   Complexity: O(n*log(n)) time | O(n) space
   Args:
       base - pointer to the first element of the array.
       num_elements - number of elements in the array.
       element_size - size of each element in bytes.
       compare - comparison function used to determine element order.
       param - additional parameter passed to the comparison function.
*/
int MergeSort(void* base, size_t num_elements, size_t element_size, sort_compare_t compare, void* param);

/*
   Description: Sorts a given array using the Quick Sort algorithm.

   Complexity: O(n*log(n)) average time | o(n^2) worst | O(log(n)) space
   Args:
       base - pointer to the first element of the array.
       num_elements - number of elements in the array.
       element_size - size of each element in bytes.
       compare - comparison function used to determine element order.
       param - additional parameter passed to the comparison function.
*/
void QuickSort(void* base, size_t num_elements, size_t element_size, sort_compare_t compare, void* param);

/*
   Description: Searches for a target value in a sorted integer array using an iterative Binary Search algorithm.

   Return:
       Index of the target element if found.
       -1 if the target does not exist in the array.

   Complexity: O(log(n)) time | O(1) space
   Args:
       arr - pointer to the sorted integer array.
       size - number of elements in the array.
       target - value to search for.
*/
int BinarySearchIterative(const int* arr, size_t size, int target);

/*
   Description: Searches for a target value in a sorted integer array using a recursive Binary Search algorithm.

   Return:
       Index of the target element if found.
       -1 if the target does not exist in the array.

   Complexity: O(log(n)) time | O(log(n)) space
   Args:
       arr - pointer to the sorted integer array.
       size - number of elements in the array.
       target - value to search for.
*/
int BinarySearchRec(const int* arr, size_t size, int target);


/*
   Description: Sorts a singly linked list using the Merge Sort algorithm.

   Return:
       Pointer to the first node of the sorted linked list.

   Complexity: O(n*log(n)) time | O(n) space
   Args:
       head - iterator pointing to the first node of the linked list.
       compare - comparison function used to determine node order.
       param - additional parameter passed to the comparison function.
*/
sll_iterator_t SLLMergeSort(sll_iterator_t head, sort_compare_t compare, void* param);

void HeapSort(int* arr, size_t size);

#endif /* DS_SORT_H */
