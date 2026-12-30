/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Header file for bit array operations library.
 * Provides utility functions for manipulating bits inside
 * a fixed-size bit array
 *
 *****************************/

#ifndef DS_BIT_ARRAY_H
#define DS_BIT_ARRAY_H

#include <assert.h> /* assertion */
#include <stdio.h>  /* printf */

typedef size_t bit_arr_t;

/*  Description: Create empty bit array.
    return: Empty bit array
    complexity: O(1) time / O(1) space
    args: None
    special cases: None
*/
bit_arr_t BitArrCreate(void);

/*  Description: Set all bits ON.
    return: Updated bit array
    complexity: O(n) time / O(1) space
    args: bit_arr_t
    special cases: None
*/
bit_arr_t SetAll(bit_arr_t);

/*  Description: Reset all bits to OFF.
    return: Updated bit array
    complexity: O(n) time / O(1) space
    args: bit_arr_t
    special cases: None
*/
bit_arr_t ResetAll(bit_arr_t);

/*  Description: Set specific bit ON.
    return: Updated bit array
    complexity: O(1) time / O(1) space
    args: bit_arr_t, unsigned int
    special cases: Assertion if index out of range
*/
bit_arr_t SetOn(bit_arr_t, unsigned int);

/*  Description: Set specific bit OFF.
    return: Updated bit array
    complexity: O(1) time / O(1) space
    args: bit_arr_t, unsigned int
    special cases: Assertion if index out of range
*/
bit_arr_t SetOff(bit_arr_t, unsigned int);

/*  Description: Set bit according to given value.
    return: Updated bit array
    complexity: O(1) time / O(1) space
    args: bit_arr_t, unsigned int, int
    special cases: Assertion if index out of range
*/
bit_arr_t SetBit(bit_arr_t, unsigned int, int);

/*  Description: Get value of bit at specific index.
    return: 0 or 1
    complexity: O(1) time / O(1) space
    args: bit_arr_t, unsigned int
    special cases: Assertion if index out of range
*/
int GetVal(bit_arr_t, unsigned int);

/*  Description: Flip bit at specific index.
    return: Updated bit array
    complexity: O(1) time / O(1) space
    args: bit_arr_t, unsigned int
    special cases: Assertion if index out of range
*/
bit_arr_t Flip(bit_arr_t, unsigned int);

/*  Description: Mirror all bits in bit array.
    return: Mirrored bit array
    complexity: O(n) time / O(1) space
    args: bit_arr_t
    special cases: None
*/
bit_arr_t Mirror(bit_arr_t);

/*  Description: Rotate bits left by given amount.
    return: Rotated bit array
    complexity: O(1) time / O(1) space
    args: bit_arr_t, unsigned int
    special cases: Rotation larger than word size supported
*/
bit_arr_t RotateLeft(bit_arr_t, unsigned int);

/*  Description: Rotate bits right by given amount.
    return: Rotated bit array
    complexity: O(1) time / O(1) space
    args: bit_arr_t, unsigned int
    special cases: Rotation larger than word size supported
*/
bit_arr_t RotateRight(bit_arr_t, unsigned int);

/*  Description: Count bits that are ON.
    return: Number of ON bits
    complexity: O(n) time / O(1) space
    args: bit_arr_t
    special cases: None
*/
unsigned int CountOn(bit_arr_t);

/*  Description: Count bits that are OFF.
    return: Number of OFF bits
    complexity: O(n) time / O(1) space
    args: bit_arr_t
    special cases: None
*/
unsigned int CountOff(bit_arr_t);

/*  Description: Convert bit array to binary string.
    return: Pointer to target string
    complexity: O(n) time / O(1) space
    args: bit_arr_t, char*
    special cases: target must contain enough memory
*/
char* ToString(bit_arr_t, char*);

#endif /* DS_BIT_ARRAY_H */