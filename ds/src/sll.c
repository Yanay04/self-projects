/*****************************
 * Written by: Yanay Shem Tov
 *****************************/
#include <assert.h> /* assertion checking */
#include <stdlib.h> /* size_t, memory allocation */

#include "sll.h"    /* Header File */


typedef struct sll_node
{
    void* data;
    struct sll_node* next;
} node_t;

struct sll
{
    node_t* head;
    node_t* tail;
};

static node_t* IterToNode(sll_iterator_t iterator);

sll_t* SLLCreate()
{
    node_t* dummy = NULL;

    sll_t* list = (sll_t*) malloc(sizeof(sll_t));

    if (NULL == list)
    {
        return (NULL);
    }

    dummy = (node_t*) malloc(sizeof(node_t));

    if (NULL == dummy)
    {
        free(list);
        list = NULL;
        return (NULL);
    }

    dummy->data = NULL;
    dummy->next = NULL;

    list->head = dummy;
    list->tail = dummy;

    return (list);
}

void SLLDestroy(sll_t* list)
{
    sll_iterator_t tmp = NULL;
    sll_iterator_t iterator = NULL;

    assert(NULL != list);

    iterator = list->head;

    while (NULL != iterator)
    {
        tmp = SLLNext(iterator);
        free(iterator);
        iterator = tmp;
    }

    free(iterator);
    iterator = NULL;
    free(list);
    list = NULL;
}

sll_iterator_t SLLInsertBefore(sll_iterator_t iterator, void* data, sll_t* list)
{
    sll_iterator_t tmp_node = NULL;

    assert(NULL != iterator);
    assert(NULL != list);

    tmp_node = (node_t*) malloc(sizeof(node_t));

    if (NULL == tmp_node)
    {
        return (NULL);
    }

    if (iterator == list->tail)
    {
        list->tail = tmp_node;
    }

    tmp_node->data = iterator->data;
    tmp_node->next = iterator->next;

    iterator->data = data;
    iterator->next = tmp_node;

    return (iterator);
}

sll_iterator_t SLLRemove(sll_iterator_t iterator, sll_t* list)
{
    sll_iterator_t tmp_node = NULL;

    assert(NULL != iterator);
    assert(NULL != list);
    assert(list->tail != iterator);

    tmp_node = SLLNext(iterator);
    iterator->data = tmp_node->data;
    iterator->next = tmp_node->next;

    if (list->tail == tmp_node)
    {
        list->tail = iterator;
    }

    free(tmp_node);
    tmp_node = NULL;

    return (iterator);
}

void* SLLGetValue(sll_iterator_t iterator)
{
    assert(NULL != iterator);

    return (IterToNode(iterator->data));
}

void SLLSetValue(sll_iterator_t iterator, void* new_data)
{
    assert(NULL != iterator);

    iterator->data = new_data;
}

size_t SLLSize(const sll_t* list)
{
    node_t* runner = list->head;
    size_t count = 0;

    assert(NULL != list);

    while (runner != list->tail)
    {
        count++;
        runner = runner->next;
    }

    return (count);
}

int SLLIsEmpty(const sll_t* list)
{
    assert(NULL != list);

    return (list->tail == list->head);
}

sll_iterator_t SLLBegin(const sll_t* list)
{
    assert(NULL != list);

    return ((sll_iterator_t) (list->head));
}

sll_iterator_t SLLNext(sll_iterator_t iterator)
{
    return ((sll_iterator_t) (iterator->next));
}

sll_iterator_t SLLEnd(const sll_t* list)
{
    assert(NULL != list);

    return ((sll_iterator_t) (list->tail));
}

sll_iterator_t SLLForEach(sll_iterator_t from, sll_iterator_t to, action_t action,
                      void* args)
{
    assert(action);

    while (!SLLIsSameIterator(from, to))
    {
        if (0 != action(from->data, args))
        {
            return (from);
        }

        from = SLLNext(from);
    }

    return (to);
}

sll_iterator_t SLLFind(sll_iterator_t from, sll_iterator_t to, is_match_t is_match,
                   void* args)
{
    assert(is_match);

    while (!SLLIsSameIterator(from, to))
    {
        if (is_match(from->data, args))
        {
            return (from);
        }
        from = SLLNext(from);
    }

    return (to);
}

int SLLIsSameIterator(sll_iterator_t iter1, sll_iterator_t iter2)
{
    node_t* tmp1 = NULL;
    node_t* tmp2 = NULL;

    assert(NULL != iter1);
    assert(NULL != iter2);

    tmp1 = IterToNode(iter1);
    tmp2 = IterToNode(iter2);

    return (tmp1 == tmp2);
}

void SLLAppend(sll_t* dest, sll_t* src)
{
    assert(NULL != dest);
    assert(NULL != src);

    if (SLLIsEmpty(src))
    {
        return;
    }

    dest->tail->data = src->head->data;
    dest->tail->next = src->head->next;
    dest->tail = src->tail;

    src->head->next = NULL;
    src->head->data = NULL;
    src->tail = src->head;
}

static node_t* IterToNode(sll_iterator_t iterator)
{
    node_t* node = iterator;

    return (node);
}