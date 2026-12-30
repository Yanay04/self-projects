/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <assert.h> /* assertion checking */
 
#include "vsa.h" /* Header File */

#define WORD_SIZE sizeof(size_t) /* Word Size */
#define HEADER_SIZE sizeof(vsa_header_t) /* size of block header */
#define MASK ((size_t)1) /* mask for marking sign */
#define MAGIC 0xDEADBEEFU /* magic number for debug version */

/* enum for occupied/not statuc for block */
enum OCCUPIED_STATUS
{
   FREE = 0,
   OCCUPIED = 1
};

typedef struct vsa_header
{
    size_t block_size;
#ifndef NDEBUG
    unsigned int magic;
#endif    
}vsa_header_t;

struct vsa 
{
    vsa_header_t pool_size;
};

/************ HELPERS ************/
static size_t GetBlockSize(const vsa_header_t* block)
{
    return (block->block_size & (~MASK));
}

static size_t AlignDown(size_t size)
{
    return (size & ~(WORD_SIZE - 1));
}

static size_t AlignUp(size_t size)
{
    return ((size + WORD_SIZE - 1) & ~(WORD_SIZE - 1));
}

static vsa_header_t* GetNextBlock(vsa_header_t* block)
{
    assert(NULL != block);

    return (vsa_header_t*)((char*)block + HEADER_SIZE + GetBlockSize(block));
}

static int IsOccupied(const vsa_header_t* block)
{
    return (0 != (block->block_size & MASK));
}

static void SetOccuiped(vsa_header_t* block, int is_occupied)
{
    if (OCCUPIED == is_occupied) 
    {
        block->block_size |= MASK;
    }
    else 
    {
        block->block_size &= (~MASK);
    }
}

static void Defragment(vsa_header_t* block)
{
    vsa_header_t* next = GetNextBlock(block);

    while (0 != next->block_size && 0 == IsOccupied(next)) 
    {
        block->block_size = GetBlockSize(block) + HEADER_SIZE + GetBlockSize(next);
        next = GetNextBlock(block);
    }
}

/****************** API Functions ******************/

vsa_t* VSAInit(void* memory_pool, size_t block_size)
{
    vsa_t* vsa = NULL;
    vsa_header_t* end = NULL;
    size_t AlignDowned_pool = 0;

    assert(NULL != memory_pool);
    assert(0 < block_size);

    AlignDowned_pool = AlignDown(block_size);
    if (AlignDowned_pool <= (2 * HEADER_SIZE)) 
    {
        return (NULL);
    }

    vsa = (vsa_t*)memory_pool;
    vsa->pool_size.block_size = AlignDowned_pool - (HEADER_SIZE * 2);
#ifndef NDEBUG
    vsa->pool_size.magic = MAGIC;
#endif   
    end = GetNextBlock(&vsa->pool_size);
#ifndef NDEBUG
    end->magic = MAGIC;
#endif    
    end->block_size = 0;

    return (vsa);
}

void* VSAAlloc(vsa_t* vsa, size_t size)
{
    vsa_header_t* runner = NULL;
    vsa_header_t* new_block = NULL;
    size_t aligned_size = 0;
    size_t curr_size = 0;
    
    assert(NULL != vsa);

    if (0 == size) 
    {
        return (NULL);
    }

    aligned_size = AlignUp(size);
    runner = &(vsa->pool_size);

    while (0 != GetBlockSize(runner))
    {
         if (FREE == IsOccupied(runner)) 
        {
            Defragment(runner);
            curr_size = GetBlockSize(runner);
            if (curr_size >= aligned_size) 
            {
                if (curr_size >= (aligned_size + HEADER_SIZE + WORD_SIZE)) 
                {
                    new_block = (vsa_header_t*)((char*)runner + aligned_size + HEADER_SIZE);

                    new_block->block_size = curr_size - aligned_size - HEADER_SIZE;
                    SetOccuiped(new_block, FREE);
                    runner->block_size = aligned_size;
#ifndef NDEBUG
                    runner->magic = MAGIC;
#endif
                }

                SetOccuiped(runner, OCCUPIED);
                return ((char*)runner + HEADER_SIZE);
            }
        }

        runner = GetNextBlock(runner);
    }

    return (NULL);
}

void VSAFree(void* block_to_free)
{
    vsa_header_t* header = NULL;

    if (NULL == block_to_free) 
    {
        return;
    }

    header = (vsa_header_t*)((char*)block_to_free - HEADER_SIZE);

    assert(header->magic == MAGIC);
    assert(1 == IsOccupied(header));

    SetOccuiped(header, FREE);
}

size_t VSAGetLargestChunk(const vsa_t* vsa)
{
    vsa_t* tmp_vsa = NULL;
    size_t max_size = 0;
    vsa_header_t* runner = NULL;

    assert(NULL != vsa);

    tmp_vsa = (vsa_t*)vsa;
    runner = &(tmp_vsa->pool_size);

    while (0 != GetBlockSize(runner)) 
    {
        if (FREE == IsOccupied(runner)) 
        {
            Defragment(runner);
            if (GetBlockSize(runner) > max_size) 
            {
                max_size = GetBlockSize(runner);
            }
        }
        runner = GetNextBlock(runner);
    }

    return (max_size);
}

