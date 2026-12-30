/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <assert.h> /* assertion checking */

#include "fsa.h" /* Header File */

#define WORD_SIZE (sizeof(size_t)) /* word size to align */

struct fsa
{
    size_t next_free_block;
};

static size_t Align(size_t size)
{
    return ((size + WORD_SIZE - 1) & ~(WORD_SIZE - 1));
}

fsa_t* FSAInit(void* managment_pool, size_t size_of_block, size_t how_many_blocks)
{
    size_t curr = 0;
    size_t next_offset = 0;
    size_t aligned_block = 0;
    size_t aligned_meta = 0;
    char* jump = NULL;
    fsa_t* fsa = NULL;

    assert(NULL != managment_pool);
    assert(0 < size_of_block);
    assert(0 < how_many_blocks);
    
    fsa = (fsa_t*)managment_pool;

    aligned_meta = Align(sizeof(*fsa));
    fsa->next_free_block = aligned_meta;

    aligned_block = Align(size_of_block);

    jump = (char*)fsa + aligned_meta;

    for (curr = 0; curr < how_many_blocks - 1; curr++) 
    {
        next_offset = (size_t)((char*)jump + aligned_block - (char*)fsa);
        *(size_t*)jump = next_offset;
        jump += aligned_block;
    }

    *(size_t*)jump = 0;
    
    return (fsa);
}

void* FSAAlloc(fsa_t* fsa)
{
    void* block = NULL;

    assert(NULL != fsa);
    
    if (0 == fsa->next_free_block) 
    {
        return (NULL);
    }

    block = (char*)fsa + fsa->next_free_block;
    fsa->next_free_block = *(size_t*)block;

    return (block);
}

void FSAFree(fsa_t* fsa, void* block_to_free)
{
    size_t offset = 0;

    assert(NULL != block_to_free);
    assert(NULL != fsa);

    offset = (size_t)((char*)block_to_free - (char*)fsa);
    *(size_t*)block_to_free = fsa->next_free_block;

    fsa->next_free_block = offset;
}

size_t FSANumFreeBlocks(const fsa_t* fsa)
{
    size_t offset = 0;
    size_t count = 0;

    assert(NULL != fsa);

    offset = fsa->next_free_block;
    while (0 != offset) 
    {
        ++count;
        offset = *(size_t*)(offset + (char*)fsa);
    }

    return (count);
}

size_t FSAGetSuggestSize(size_t size_of_block, size_t how_many_blocks)
{
    size_t block_size = 0;
    size_t meta = 0;

    assert(0 < size_of_block);
    assert(0 < how_many_blocks);

    meta = Align(sizeof(fsa_t));
    block_size = Align(size_of_block);
    
    if (WORD_SIZE > block_size) 
    {
        block_size = WORD_SIZE;
    }

    return (meta + (how_many_blocks * block_size));
}

