/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/
#include <stdlib.h> /* memory allocation */
#include <assert.h> /* assertion checking */
#include <math.h> /* pow function */

#include "hash_table.h" /* hash_table API */
#include "dll.h" /* dll API */

#define SUCCESS (0)
#define FAIL (1)
#define TRUE (1)
#define FALSE (0)

typedef struct hash_element
{
    void* data;
    void* key;
}hash_element_t;

struct hash_table
{
    hash_table_hash_func_t hash_func;
    hash_table_is_match_t is_match;
    void* hash_func_args;
    size_t capacity;
    dll_t* buckets[1];
};

typedef struct action_args
{
    hash_table_action_t action;
    void* args;
} action_args_t;


/* ========== Helpers ==========*/

static size_t CalcIndex(hash_table_t* hash_table, const void* key)
{
    size_t index = 0;
    index = hash_table->hash_func(key,hash_table->hash_func_args) % hash_table->capacity;

    return (index);
}

static int FreeHashData(void* data, void* args)
{
    (void)args;

    assert(NULL != data);

    free(data);
    data = NULL;

    return (SUCCESS);
}

static void DestroyBucket(dll_t* bucket)
{
    assert(NULL != bucket);

    DLLForEach(DLLBegin(bucket), DLLEnd(bucket), FreeHashData, NULL); 

    DLLDestroy(bucket);
}

static int ActionWrapper(void* data,void* args)
{
    action_args_t* act_args = NULL;
    hash_element_t* element = NULL;

    assert(NULL != data);
    assert(NULL != args);

    act_args = (action_args_t*)args;
    element = (hash_element_t*)data;

    return (act_args->action(element->data, act_args->args));
}

static dll_iterator_t FindIter(hash_table_t* hash_table, size_t index, const void* key)
{
    dll_iterator_t iter = NULL;
    dll_iterator_t end = NULL;
    hash_element_t* element = NULL;

    iter = DLLBegin(hash_table->buckets[index]);
    end = DLLEnd(hash_table->buckets[index]);

    while (0 == DLLIsSameIter(iter, end))
    {
        element = (hash_element_t*)DLLGetData(iter);

        if (1 == hash_table->is_match(key, element->key))
        {
            return (iter);
        }

        iter = DLLNext(iter);
    }

    return (end);   
}

/*========== API Functions ===========*/

hash_table_t* HashTableCreate(size_t capacity, hash_table_is_match_t is_match, hash_table_hash_func_t hash_func, void* args)
{
    hash_table_t* hash_table = NULL;
    size_t i = 0;

    assert(NULL != hash_func);
    assert(NULL != is_match);
    assert(0 < capacity);

    hash_table = (hash_table_t*)malloc(sizeof(*hash_table) + ((capacity - 1) * sizeof(dll_t*)));
    if (NULL == hash_table) 
    {
        return (NULL);
    }

    hash_table->capacity = capacity;
    hash_table->hash_func = hash_func;
    hash_table->is_match = is_match;
    hash_table->hash_func_args = args;
   
    for (i = 0; i < capacity; ++i)
    {
        hash_table->buckets[i] = DLLCreate();
        if (NULL == hash_table->buckets[i]) 
        {
            while (0 < i) 
            {
                i--;
                DLLDestroy(hash_table->buckets[i]);
                hash_table->buckets[i] = NULL;
            }
            
            free(hash_table);
            hash_table = NULL;

            return (NULL);
        }
    }

    return (hash_table);
}

void HashTableDestroy(hash_table_t* hash_table)
{
    size_t i = 0;

    assert(NULL != hash_table);

    for (i = 0; i < hash_table->capacity;i++) 
    {
        DestroyBucket(hash_table->buckets[i]);
    }

    free(hash_table);
    hash_table = NULL;
}

int HashTableInsert(hash_table_t* hash_table, const void* key, const void* val)
{
    size_t i = 0;
    hash_element_t* element = NULL;
    dll_iterator_t iter = NULL;
    dll_iterator_t inserted = NULL;

    assert(NULL != hash_table);
    assert(NULL != key);
    assert(NULL != val);

    i = CalcIndex(hash_table, key);

    iter = FindIter(hash_table, i, key);

    if (0 == DLLIsSameIter(iter, DLLEnd(hash_table->buckets[i])))
    {
        element = (hash_element_t*)DLLGetData(iter);

        element->data = (void*)val;

        return (SUCCESS);
    }

    element = (hash_element_t*)malloc(sizeof(*element));
    if (NULL == element) 
    {
        return (FAIL);
    }

    element->key = (void*)key;
    element->data = (void*)val;

    iter = DLLBegin(hash_table->buckets[i]);

    inserted = DLLInsert(iter, element);
    if (1 == DLLIsSameIter(iter, inserted)) 
    {
        free(element);
        element = NULL;
        
        return (FAIL);
    }

    return (SUCCESS);
}

int HashTableRemove(hash_table_t* hash_table, const void* key)
{
    size_t i = 0;
    dll_iterator_t iter = NULL;
    hash_element_t* element = NULL;

    assert(NULL != hash_table);
    assert(NULL != key);
    
    i = CalcIndex(hash_table, key);

    iter = FindIter(hash_table, i, key);

    if (1 == DLLIsSameIter(iter, DLLEnd(hash_table->buckets[i])))
    {
        return (FAIL);
    }

    element = (hash_element_t*)DLLGetData(iter);

    DLLRemove(iter);
    free(element);
    element = NULL;

    return (SUCCESS);
}

void* HashTableFind(hash_table_t* hashtable, const void* key)
{
    size_t i = 0;
    hash_element_t* element = NULL;
    dll_iterator_t iter = NULL;

    assert(NULL != hashtable);
    assert(NULL != key);

    i = CalcIndex(hashtable, key);

    iter = FindIter(hashtable, i, key);

    if (1 == DLLIsSameIter(iter, DLLEnd(hashtable->buckets[i])))
    {
        return (NULL);
    }

    element = (hash_element_t*)DLLGetData(iter);

    if (0 == DLLIsSameIter(iter, DLLBegin(hashtable->buckets[i])))
    {
        DLLSplice(DLLBegin(hashtable->buckets[i]), iter, DLLNext(iter));
    }

    return (element->data);
}

int HashTableForEach(hash_table_t* hash_table, hash_table_action_t action, void* args)
{
    int status = 0;
    size_t i = 0;
    action_args_t action_args;

    assert(NULL != action);
    assert(NULL != hash_table);

    action_args.action = action;
    action_args.args = args;

    for (i = 0; i < hash_table->capacity; i++) 
    {
        status = DLLForEach(DLLBegin(hash_table->buckets[i]), DLLEnd(hash_table->buckets[i]),  ActionWrapper, &action_args);

        if (SUCCESS != status) 
        {
            return (status);
        }
    }

    return (SUCCESS);
}

size_t HashTableSize(const hash_table_t* hash_table)
{
    size_t size  = 0;
    size_t i = 0;

    assert(NULL != hash_table);

    for (i = 0; i < hash_table->capacity; i++) 
    {
        size += DLLSize(hash_table->buckets[i]);
    }

    return (size);
}

int HashTableIsEmpty(const hash_table_t* hash_table)
{
    size_t i = 0;
    assert(NULL != hash_table);

    for (i = 0; i < hash_table->capacity; i++) 
    {
        if (FALSE == DLLIsEmpty(hash_table->buckets[i])) 
        {
            return (FALSE);
        }
    }

    return (TRUE);
}

double HashTableLoad(const hash_table_t* hash_table)
{
    assert(NULL != hash_table);

    return ((double)HashTableSize(hash_table) / hash_table->capacity);
}

double HashTableSD(const hash_table_t* hash_table)
{
    double mean = 0.0;
    double count = 0.0;
    size_t i = 0;

    assert(NULL != hash_table);
    assert(NULL != hash_table->buckets);

    mean = HashTableLoad(hash_table);

    for (i = 0; i < hash_table->capacity; i++) 
    {
        count += pow(((double)DLLSize(hash_table->buckets[i]) - mean), 2);
    }

    return (sqrt((double)count / hash_table->capacity));
}
