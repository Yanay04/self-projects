/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Fixed Size Allocator API
 *****************************/

#ifndef DS_FSA_H
#define DS_FSA_H

#include <stddef.h> /* size_t */

typedef struct fsa fsa_t;

/*
   Description:
   Initializes the allocated memory pool as a fixed size allocator.

   Complexity: O(n) time | O(1) space
   n - number of blocks.
   Args:
   allocated_pool - pointer to the allocated memory pool.
   size_of_block - size of each block in bytes.
   how_many_blocks - number of blocks in the pool.
*/
fsa_t* FSAInit(void* managment_pool, size_t size_of_block, size_t how_many_blocks);

/*
   Description:
   Allocates one fixed size block from the pool.

   Return: Pointer to allocated block of memory.
   If no free blocks are available, returns NULL.
   Complexity: O(1) time | O(1) space
   Args: fsa - pointer to the fixed size allocator.
*/
void* FSAAlloc(fsa_t* fsa);

/*
   Description:
   Frees one block of memory back into the pool.

   Complexity: O(1) time | O(1) space
   Args:
   fsa - pointer to the fixed size allocator.
   block_to_free - pointer to block to free.
*/
void FSAFree(fsa_t* fsa, void* block_to_free);

/*
   Description:
   Returns number of free blocks in the pool.

   Return: Number of free blocks in the pool.
   Complexity: O(n) time | O(1) space
   n - number of blocks.
   Args: fsa - pointer to the fixed size allocator.
*/
size_t FSANumFreeBlocks(const fsa_t* fsa);

/*
   Description:
   Suggests the size of memory to allocate by the user.

   Return: Full size to allocate by the user.
   Complexity: O(1) time | O(1) space
   Args:
   size_of_block - required size of each block in bytes.
   how_many_blocks - number of blocks required.
*/
size_t FSAGetSuggestSize(size_t size_of_block, size_t how_many_blocks);

#endif /* DS_FSA_H */
