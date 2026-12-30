/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Header file for dynamic vector API.
 *
 *****************************/
#ifndef WD_DVECTOR_H_
#define WD_DVECTOR_H_

#include <assert.h> /* assertion checking */
#include <stdio.h>  /* printf */
#include <stdlib.h> /* size_t, memory allocation */
#include <string.h> /* memcpy */

typedef struct dvector dvector_t;

/*
   Description: Create an array that can hold capacity of element size elements

   Return: pointer to the new array
   Complexity: O(1) time | O(n)  space
   n - capacity * element_size
   Args: capacity, element size to create.
   Special cases: dvector pointer is NULL will result in undefienied behavior.
*/
dvector_t* DvectorCreate(size_t capacity, size_t element_size);

/*
   Description: Destroy the array and frees it and set it to NULL

   Complexity:  time O(1) | O(1) space
   Args: vector
   Special cases: dvector pointer is NULL will result in undefienied behavior.
*/
void DvectorDestroy(dvector_t* dvector);

/*
   Description: Push a value to the end of the array

   Return: 1 if fails, 0 if success.
   Complexity: Amortized O(1) time | O(n) space
   n - size of new Data
   Args: vector, value to insert at the end, passed by refernce.
   Special cases: dvector pointer is NULL will result in undefienied behavior.
*/
int DvectorPushEnd(dvector_t* dvector, void* data);

/*
   Description: Remove element from the last size of the array

   Return: 1 if fails, 0 if success.
   Complexity: Amortized O(1) time | O(n) space
   n - capacity * element size
   Args: vector.
   Special cases: dvector pointer is NULL will result in undefienied behavior.
*/
int DvectorPopEnd(dvector_t* dvector);

/*
   Description: Return an element

   Complexity: O(1) time | O(1) space
   Args: vector, index to access in.
   Special cases: pointer is NULL or index is out of bounds will resualt in
   undefined behevior
*/
void* DvectorGetAccess(dvector_t* dvector, size_t index);

/*
   Description: Return the amount of elements in the vector.

   Return: size of the array
   Complexity: O(1) time | O(1) space
   Args: vector
   Special cases: dvector pointer is NULL will result in undefienied behavior.
*/
size_t DvectorSize(dvector_t* dvector);

/*
   Description: Return the capacity of the vector.

   Return: capacity of the array
   Complexity: O(1) time | O(1) space
   Args: vector
   Special cases: dvector pointer is NULL will result in undefienied behavior.
*/
size_t DvectorCapacity(dvector_t* dvector);

/*
   Description: Match the capacity to the amount of elements

   Return: 1 if fails, 0 if success.
   Complexity: A O(1) time | O(n) space
   n - size of the new Data
   Args: vector
   Special cases: dvector pointer is NULL will result in undefienied behavior.
*/
int DvectorShrinkToFit(dvector_t* dvector);

/*
   Description: Change the array size to the new capacity

   Return: 1 if fails, 0 if success.
   Complexity: Amortized  O(1) time | O(n) space
   n - size of the new Data
   Args: vector, new capaicity
   Special cases: dvector pointer is NULL , or new capacity is invalid number.
   will result in undefienied behavior
*/
int DvectorReserve(dvector_t* dvector, size_t new_capacity);

#endif /* WD_DVECTOR_H_ */