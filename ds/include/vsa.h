/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Variable Fixed Size API
 *****************************/

#ifndef DS_VSA_H
#define DS_VSA_H

#include <stddef.h> /* size_t */

typedef struct vsa vsa_t;

/*
   Description: Initializes a VSA pool.
   
   Return: reference to the VSA pool.
   Complexity: O(1) time | O(1) spaces
   Args: 
   mem_pool - the main memory pool the user provides
   pool_size - the memory pool size
*/
vsa_t* VSAInit(void* memory_pool, size_t size); 

/*
   Description: Allocates memory block from the vsa requested by the user.
   
   Return: reference to the start of the block sequence, NULL if fail.
   Complexity: O(n) time | O(1) space
   Args: 
   vsa_pool - reference to the managed pool
   requested_size - requested size by the user
   Special cases: if we dont have enough memory for size, will result in undefined behavior
*/
void* VSAAlloc(vsa_t* vsa_pool, size_t requested_size); 

/*
   Description: Frees a referenced block and returns it back to the pool to be managed
   
   Complexity: O(1) time | O(1) space
   Args: 
   block_to_free - the block to free that was previously given to the user
   Special cases: freeing freed pointer or unrelated pointer(random pointer) will result in undefined behavior.
*/
void VSAFree(void* block_to_free); 

/*
   Description: returns the largest chunk(in bytes) that is currently available to be allocated
   
   Return: size(in bytes) on the largest chunk
   Complexity: O(n) time | O(1) space
   Args:
   mem_pool - reference to the managed pool
*/
size_t VSAGetLargestChunk(const vsa_t* vsa); 

#endif /* DS_VSA_H */
