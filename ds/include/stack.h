/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Header file for stack data structure.
 * Provides utility functions for stack operations
 *****************************/

#ifndef DS_STACK_H
#define DS_STACK_H

#include <assert.h> /* Assrtion */
#include <stdio.h>  /* printf */
#include <stdlib.h> /* size_t variable */
#include <string.h> /* memcpy */

typedef struct stack stack_t;

/*
   Description: Creates a stack using a single contiguous memory allocation for
   struct and data buffer. Return: Pointer to stack or NULL on failure.
   Complexity: time O(1) | space O(capacity * element_size)
   Args: capacity - max elements, element_size - size of each element in bytes
   Special cases: returns NULL on invalid input or allocation failure.
*/
stack_t* StackCreate(size_t capacity, size_t element_size);

/*
   Description: Frees all memory associated with the stack.
   Return: void
   Complexity: time O(1) | space O(1)
   Args: stack - pointer to stack
   Special cases: stack must be created by StackCreate.
*/
void StackDestroy(stack_t* stack);

/*
   Description: Pushes an element onto the top of the stack.
   Return: void
   Complexity: time O(1) | space O(1)
   Args: stack - pointer to stack, data - element to copy
   Special cases: undefined behavior if stack is full.
*/
void StackPush(stack_t* stack, const void* data);

/*
   Description: Removes and returns the top element of the stack.
   Return: pointer to popped element
   Complexity: time O(1) | space O(1)
   Args: stack - pointer to stack
   Special cases: undefined behavior if stack is empty.
*/
void StackPop(stack_t* stack);

/*
   Description: Checks if the stack is empty.
   Return: 1 if empty, 0 otherwise
   Complexity: time O(1) | space O(1)
   Args: stack - pointer to stack
   Special cases: none
*/
int IsStackEmpty(const stack_t* stack);

/*
   Description: Returns the top element without removing it.
   Return: pointer to top element
   Complexity: time O(1) | space O(1)
   Args: stack - pointer to stack
   Special cases: undefined behavior if stack is empty.
*/
void* StackPeek(const stack_t* stack);

/*
   Description: Returns current number of elements in the stack.
   Return: number of elements
   Complexity: time O(1) | space O(1)
   Args: stack - pointer to stack
   Special cases: none
*/
size_t StackSize(const stack_t* stack);

/*
   Description: Returns maximum capacity of the stack.
   Return: capacity
   Complexity: time O(1) | space O(1)
   Args: stack - pointer to stack
   Special cases: none
*/
size_t StackCapacity(const stack_t* stack);

#endif /*  DS_STACK_H */