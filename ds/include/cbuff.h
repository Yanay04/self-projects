/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Header file for circular buffer utility functions.
 *
 *****************************/

#ifndef DS_CBUFF_H
#define DS_CBUFF_H

#include <stddef.h> /* size_t*/

typedef struct cbuff cbuff_t;

/*
   Description:
   Creates a new circular buffer with given capacity.

   Return: pointer to the new buffer, or NULL if allocation failed.
   Complexity: O(1) time | O(n) space
   n - capacity size.
   Args: capacity of the buffer.
   Special cases: capacity must be bigger than 0.
*/
cbuff_t* CbuffCreate(size_t capacity);

/*
   Description:
   Destroys the circular buffer and frees its memory.

   Complexity: O(1) time | O(1) space
   Args: pointer to circular buffer.
   Special cases: cbuff can be NULL.
*/
void CbuffDestroy(cbuff_t* cbuff);

/*
   Description:
   Writes n bytes from src into the circular buffer.

   Return: number of bytes actually written.
   Complexity: O(n) time | O(1) space
   Args: pointer to buffer, source buffer, number of bytes to write.
   Special cases: if n is bigger than free space, writes only available space.
*/
size_t CbuffWrite(cbuff_t* cbuff, const char* src, size_t n);

/*
   Description:
   Reads n bytes from the circular buffer into dest.

   Return: number of bytes actually read.
   Complexity: O(n) time | O(1) space
   Args: pointer to buffer, destination buffer, number of bytes to read.
   Special cases: if n is bigger than current size, reads only existing data.
*/
size_t CbuffRead(cbuff_t* cbuff, char* dest, size_t n);

/*
   Description:
   Returns the total capacity of the circular buffer.

   Return: buffer capacity in bytes.
   Complexity: O(1) time | O(1) space
   Args: pointer to circular buffer.
   Special cases: cbuff must not be NULL.
*/
size_t CbuffCapacity(const cbuff_t* cbuff);

/*
   Description:
   Returns the number of free bytes left in the circular buffer.

   Return: number of free bytes.
   Complexity: O(1) time | O(1) space
   Args: pointer to circular buffer.
   Special cases: cbuff must not be NULL.
*/
size_t CbuffFreeSpace(const cbuff_t* cbuff);

/*
   Description:
   Checks if the circular buffer is empty.

   Return: True if empty, False if not.
   Complexity: O(1) time | O(1) space
   Args: pointer to circular buffer.
   Special cases: cbuff must not be NULL.
*/
int CbuffIsEmpty(const cbuff_t* cbuff);

#endif /* DS_CBUFF_H */