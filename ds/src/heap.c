/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <assert.h> /* assertion checking */
#include <stdlib.h> /* memory allocation */

#include "dvector.h" /* dvector API */
#include "heap.h" /* heap API */

#define SUCCESS (0)
#define FAIL (1)
#define TRUE (1)
#define FALSE (0)

struct heap
{
    heap_compare_func_t compare;
    void* param;
    dvector_t* dvector;
};

/*=========== Helpers Declarations ===========*/
static void Swap(void** first, void** second);
static void HeapifyDown(heap_t* heap, size_t index);
static void HeapifyUp(heap_t* heap, size_t index);

/*============ Helpers =============*/
static void Swap(void** first, void** second)
{
    void* tmp = NULL; 
    tmp = *first;
    *first = *second;
    *second = tmp;
}

static void HeapifyDown(heap_t* heap, size_t index)
{
    size_t left = 0;
    size_t right = 0;
    size_t smallest = 0;
    size_t size = HeapSize(heap);
    int cmp_status = 0;
    void** index_data = NULL;
    void** smallest_data = NULL;

    while (((index * 2) + 1) < size) 
    {
        left = (index * 2) + 1;
        right = (index * 2) + 2;

        smallest = left;

        if (right < size) 
        {
            cmp_status = heap->compare(*(void**)DvectorGetAccess(heap->dvector, right),*(void**)DvectorGetAccess(heap->dvector, left), heap->param);
            if (0 > cmp_status) 
            {
                smallest = right;
            }
        }

        index_data = (void**)DvectorGetAccess(heap->dvector, index);
        smallest_data = (void**)DvectorGetAccess(heap->dvector, smallest);

        cmp_status = heap->compare(*index_data,*smallest_data, heap->param);
        if (0 >= cmp_status) 
        {
            return;
        }

        Swap(index_data, smallest_data);

        index = smallest;
    }
}

static void HeapifyUp(heap_t* heap, size_t index)
{
    size_t parent = 0;
    int cmp_status = 0;
    void** index_data = NULL;
    void** parent_data = NULL;

    while (0 < index) 
    {
        parent = (index - 1) / 2;
        index_data = (void**)DvectorGetAccess(heap->dvector, index);
        parent_data = (void**)DvectorGetAccess(heap->dvector, parent);
        
        cmp_status = heap->compare(*index_data,*parent_data, heap->param);
        if (0 <= cmp_status) 
        {
            break;
        }

        Swap(index_data, parent_data);

        index = parent;
    }
}

/* ==================== API Functions ======================*/
heap_t* HeapCreate(size_t capacity,  heap_compare_func_t compare, void* param)
{
    heap_t* heap = NULL;

    assert(NULL != compare);
    assert(0 < capacity);

    heap = (heap_t*)malloc(sizeof(*heap));
    if (NULL == heap) 
    {
        return (NULL);
    }
    
    heap->dvector = DvectorCreate(capacity, sizeof(void*));
    if (NULL == heap->dvector) 
    {
        free(heap);
        heap = NULL;

        return (NULL);
    }

    heap->compare = compare;
    heap->param = param;

    return (heap);
}

void HeapDestroy(heap_t* heap)
{
    if (NULL == heap) 
    {
        return;
    }

    DvectorDestroy(heap->dvector);

    free(heap);
    heap = NULL;
}

int HeapPush(heap_t* heap, void* data)
{
    assert(NULL != heap);
    assert(NULL != heap->dvector);
    assert(NULL != data);

    if (SUCCESS != DvectorPushEnd(heap->dvector, &data)) 
    {
        return (FAIL);
    }

    HeapifyUp(heap, HeapSize(heap) - 1);

    return (SUCCESS);
}

void HeapPop(heap_t* heap)
{
    void** first = NULL;  
    void** last = NULL;

    assert(NULL != heap);
    assert(NULL != heap->dvector);
    assert(FALSE == HeapIsEmpty(heap));

    first = (void**)DvectorGetAccess(heap->dvector, 0);
    last = (void**)DvectorGetAccess(heap->dvector, HeapSize(heap) - 1);

    Swap(first, last);

    if (SUCCESS != DvectorPopEnd(heap->dvector))
    {
        return;
    }

    if (FALSE == HeapIsEmpty(heap)) 
    {
        HeapifyDown(heap, 0);
    }
}

void* HeapPeek(const heap_t* heap)
{
    assert(NULL != heap);
    assert(FALSE == HeapIsEmpty(heap));

    return (*(void**)DvectorGetAccess(heap->dvector, 0));
}

size_t HeapSize(const heap_t* heap)
{
    assert(NULL != heap);
    assert(NULL != heap->dvector);

    return (DvectorSize(heap->dvector));
}

void* HeapRemove(heap_t* heap, void* data, heap_is_match_t is_match_func)
{
    size_t size = HeapSize(heap);
    size_t index = 0;
    int cmp_status = 0;
    void* removed_val = NULL;
    void** curr = NULL;
    void** last = NULL;
    
    assert(NULL != heap);
    assert(NULL != data);
    assert(NULL != is_match_func);
    last = (void**)DvectorGetAccess(heap->dvector, size - 1);

    for (index = 0; index < size; index++) 
    {
        curr = (void**)DvectorGetAccess(heap->dvector, index);
        cmp_status = is_match_func(*curr, data);
        
        if (1 == cmp_status) 
        {
            break;
        }
    }

    if (index == size) 
    {
        return (NULL);
    }

    removed_val = *curr;

    Swap(curr, last);

    if (SUCCESS != DvectorPopEnd(heap->dvector)) 
    {
        return (NULL);
    }

    if (0 < index && 0 > heap->compare(*curr,*(void**)DvectorGetAccess(heap->dvector, (index - 1) / 2),heap->param))
    {
        HeapifyUp(heap, index);
    }
    else
    {
        HeapifyDown(heap, index);
    }
    return (removed_val);
}

int HeapIsEmpty(const heap_t* heap)
{
    assert(NULL != heap);
    assert(NULL != heap->dvector);

    return (0 == HeapSize(heap));
}
