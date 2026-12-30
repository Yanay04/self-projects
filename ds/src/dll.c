/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: Implementation of a doubly linked list API
 * 
 *****************************/

#include "dll.h" /* Header File */

#include <assert.h> /* assertion check */
#include <stdlib.h> /* memory allocation */

#define FAIL 1
#define SUCCESS 0

typedef struct dll_node 
{
    void* data;
    struct dll_node* prev;
    struct dll_node* next;
}node_t;

struct dll
{
    node_t head;
    node_t tail;
};


dll_t* DLLCreate(void)
{

    dll_t* list = (dll_t*) malloc(sizeof(dll_t));

    if (NULL == list)
    {
        return (NULL);
    }


    list->head.data = NULL;
    list->head.prev = NULL;
    list->head.next = &(list->tail);
    
    list->tail.data = NULL;
    list->tail.prev = &(list->head);
    list->tail.next = NULL;
    

    return (list);
}


void DLLDestroy(dll_t* list)
{
    dll_iterator_t tmp = NULL;
    dll_iterator_t next = NULL;

    assert(list);

    tmp = DLLBegin(list);

    while (!DLLIsSameIter(tmp, DLLEnd(list)))
    {
        next = DLLNext(tmp);
        free(tmp);
        tmp = next;
    }

    free(list);
    list = NULL;

}


dll_iterator_t DLLInsert(dll_iterator_t where, void* data)
{
    node_t* tmp_node = NULL;

    assert(where);

    tmp_node = (node_t*) malloc(sizeof(node_t));

    if (NULL == tmp_node)
    {
        return (where);
    }

    tmp_node->data = data;
    tmp_node->next = where;
    tmp_node->prev = DLLPrev(where);

    where->prev->next = tmp_node;
    where->prev = tmp_node;

    return (tmp_node);

}


dll_iterator_t DLLRemove(dll_iterator_t iter)
{
    dll_iterator_t tmp_node = NULL;

    assert(iter);
    assert(iter->prev != NULL);
    assert(iter->next != NULL);

    tmp_node = DLLNext(iter);
    iter->prev->next = DLLNext(iter);
    iter->next->prev = DLLPrev(iter);

    free(iter);
    iter = NULL;

    return (tmp_node);

}


dll_iterator_t DLLBegin(const dll_t* list)
{
    assert(list);

    return ((dll_iterator_t)list->head.next);

}


dll_iterator_t DLLEnd(const dll_t* list)
{
    assert(list);

    return ((dll_iterator_t)&(list->tail));

}


dll_iterator_t DLLNext(dll_iterator_t iter)
{
    assert(iter);

    return ((dll_iterator_t)iter->next);

}



dll_iterator_t DLLPrev(dll_iterator_t iter)
{

    assert(iter);

    return ((dll_iterator_t)iter->prev);
}

static node_t* IterToNode(dll_iterator_t iterator)
{
    node_t* node = iterator;

    return (node);
}

int DLLIsSameIter(dll_iterator_t iter1, dll_iterator_t iter2)
{
    node_t* tmp1 = NULL;
    node_t* tmp2 = NULL;

    assert(iter1);
    assert(iter2);

    tmp1 = IterToNode(iter1);
    tmp2 = IterToNode(iter2);

    return (tmp1 == tmp2);
}

void* DLLGetData(dll_iterator_t iter)
{
    assert(iter);

    return (iter->data);

}


void DLLSetData(dll_iterator_t iterator, void* new_data)
{
    assert(iterator);

    iterator->data = new_data;

}



size_t DLLSize(const dll_t* list)
{
    node_t* runner = list->head.next;
    size_t count = 0;

    assert(list);

    while (runner != DLLEnd(list))
    {
        count++;
        runner = runner->next;
    }

    return (count);
}


int DLLIsEmpty(const dll_t* list)
{
    assert(list);

    return (DLLIsSameIter(DLLBegin(list), DLLEnd(list)));

}


int DLLPushFront(dll_t* list, void* data)
{
    dll_iterator_t begin = NULL;
    dll_iterator_t result = NULL;

    assert(list);

    begin = DLLBegin(list);
    result = DLLInsert(begin, data);

    return (DLLIsSameIter(result, begin));

}


int DLLPushBack(dll_t* list, void* data)
{
    dll_iterator_t end = NULL;
    dll_iterator_t result = NULL;

    assert(list);

    end = DLLEnd(list);
    result = DLLInsert(end, data);

    return (DLLIsSameIter(result, end));
}


void* DLLPopFront(dll_t* list)
{
    void* tmp_data = NULL; 

    assert(list);
    assert(0 == DLLIsEmpty(list));

    tmp_data = DLLGetData(DLLBegin(list));
    
    DLLRemove(DLLBegin(list));

    return (tmp_data);

}


void* DLLPopBack(dll_t* list)
{
    void* tmp_data = NULL;
    dll_iterator_t last = NULL;

    assert(list);
    assert(0 == DLLIsEmpty(list));


    last = DLLPrev(DLLEnd(list));
    tmp_data = DLLGetData(last);

    DLLRemove(last);

    return (tmp_data);

}


dll_iterator_t DLLFind(dll_iterator_t from, dll_iterator_t to, dll_is_match_t is_match, const void* args)
{
    assert(is_match);

    while (0 == DLLIsSameIter(from, to))
    {
        if (is_match(from->data, args))
        {
            return (from);
        }
        from = DLLNext(from);
    }

    return (to);
}


int DLLForEach(dll_iterator_t from, dll_iterator_t to, dll_action_t action, void* args)
{
    int status = 0;

    assert(action);

    while (0 == DLLIsSameIter(from, to))
    {
        status = action(from->data,args);
        if (0 != status)
        {
            return (status);
        }
        from = DLLNext(from);
    }

    return (SUCCESS);
}


int DLLMultiFind(dll_iterator_t from, dll_iterator_t to, dll_is_match_t is_match, const void* args, dll_t* target)
{

    assert(is_match);
    assert( NULL != target);

    while (0 == DLLIsSameIter(from, to))
    {
        if (is_match(from->data, args))
        {
            DLLInsert(DLLEnd(target), DLLGetData(from));
        }
        from = DLLNext(from);
    }

    return (SUCCESS);

}


void DLLSplice(dll_iterator_t where, dll_iterator_t from, dll_iterator_t to)
{
    dll_iterator_t tmp_from = NULL;
    dll_iterator_t tmp_to = NULL;
    dll_iterator_t tmp_where = NULL;

    assert(where);
    assert(from);
    assert(to);

    tmp_from = DLLPrev(from);
    tmp_to = DLLPrev(to);
    tmp_where = DLLPrev(where);

    tmp_from->next = to;
    to->prev = tmp_from;

    tmp_where->next = from;
    from->prev = tmp_where;

    tmp_to->next = where;
    where->prev = tmp_to;

}

