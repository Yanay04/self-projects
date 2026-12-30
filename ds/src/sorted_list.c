/*****************************
 * Written by: Yanay Shem Tov

 *****************************/
 #include <assert.h> /* assertion checking */
#include <stdlib.h> /* memory allocation */

#include "dll.h" /* dll API for reuse */
#include "sorted_list.h" /* Header file */


typedef struct Compare_args
{
    const void* data;
    sorted_compare compare;
    void* param;
}compare_args_t;

struct sortedlist
{
    dll_t* dll;
    sorted_compare compare;
    void* param;
};

sortedlist_t* SortedListCreate(sorted_compare compare, void* param)
{
    sortedlist_t* list = NULL; 

    assert(NULL != compare);

    list = (sortedlist_t*)malloc(sizeof(sortedlist_t));

    if (NULL == list)
    {
        return (NULL);
    }
    
    list->dll = DLLCreate();

    if (NULL == list->dll)
    {
        free(list);
        list = NULL;
        return (NULL);
    }

    list->compare = compare;
    list->param = param;

    return (list);
}

static sortedlist_iterator_t CreateIter(dll_iterator_t dll_iter, sortedlist_t* origin_list)
{
    sortedlist_iterator_t iter;

    iter.dll_iter = dll_iter;

    #ifndef NDEBUG
    iter.origin_list = origin_list;
    #else
    (void)origin_list;
    #endif

    return (iter);
}

void SortedListDestroy(sortedlist_t* list)
{
    assert(NULL != list);

    DLLDestroy(list->dll);

    free(list);
    list = NULL;

}

sortedlist_iterator_t SortedListInsert(sortedlist_t* list, void* data)
{
    sortedlist_iterator_t where;
    sortedlist_iterator_t result;
    sortedlist_iterator_t end;

    assert(NULL != list);

    where = SortedListBegin(list);
    end = SortedListEnd(list);

    while (0 == SortedListIterIsEqual(where, end))
    {
        if (0 > list->compare(data,SortedListGetData(where), list->param)) 
        {
            break;
        }
        where = SortedListNext(where);
    }

    result = CreateIter(DLLInsert(where.dll_iter, data),list);

    if (SortedListIterIsEqual(result, where))
    {
        return (end);
    }

    return (result);
}

sortedlist_iterator_t SortedListBegin(const sortedlist_t* list)
{
    assert(NULL != list);

    return (CreateIter(DLLBegin(list->dll), (sortedlist_t*)list));

}

sortedlist_iterator_t SortedListEnd(const sortedlist_t* list)
{
    assert(NULL != list);

    return (CreateIter(DLLEnd(list->dll), (sortedlist_t*)list));

}

sortedlist_iterator_t SortedListNext(sortedlist_iterator_t iter)
{
    iter.dll_iter = DLLNext(iter.dll_iter);

    return (iter);

}

sortedlist_iterator_t SortedListPrev(sortedlist_iterator_t iter)
{
    iter.dll_iter = DLLPrev(iter.dll_iter);
    
    return (iter);
}

sortedlist_iterator_t SortedListRemove(sortedlist_iterator_t iter)
{
    return (CreateIter(DLLRemove(iter.dll_iter),  
    #ifndef NDEBUG 
        iter.origin_list
    #else
        NULL
    #endif
            ));
}

int SortedListIterIsEqual(sortedlist_iterator_t iter1, sortedlist_iterator_t iter2)
{
    assert(NULL != iter1.dll_iter);
    assert(NULL != iter2.dll_iter);
    assert(NULL != iter1.origin_list);
    assert(NULL != iter2.origin_list);

    return (DLLIsSameIter(iter1.dll_iter, iter2.dll_iter));
}

void* SortedListGetData(sortedlist_iterator_t iter)
{
    assert(NULL != iter.dll_iter);
    assert(NULL != iter.origin_list);

    return (DLLGetData(iter.dll_iter));

}

size_t SortedListSize(const sortedlist_t* list)
{
    assert(NULL != list);

    return (DLLSize(list->dll));

}

int SortedListIsEmpty(const sortedlist_t* list)
{
    assert(NULL != list);

    return(DLLIsEmpty(list->dll));

}

void* SortedListPopFront(sortedlist_t* list)
{
    assert(NULL != list);

    return(DLLPopFront(list->dll));

}

void* SortedListPopBack(sortedlist_t* list)
{
    assert(NULL != list);

    return (DLLPopBack(list->dll));

}

int SortedListForEach(sortedlist_iterator_t from, sortedlist_iterator_t to, sorted_action_t action, void* args)
{
    assert(NULL != action);
    assert(to.origin_list == from.origin_list);

    return (DLLForEach(from.dll_iter, to.dll_iter, action, args));

}

sortedlist_iterator_t SortedListFindIf(sortedlist_iterator_t from, sortedlist_iterator_t to, sorted_is_match_t is_match,
                             const void* args)
{
    assert(NULL != from.dll_iter);
    assert(NULL != to.dll_iter);
    assert(NULL != is_match);
    assert(to.origin_list == from.origin_list);

    return (CreateIter(DLLFind(from.dll_iter, to.dll_iter, is_match, args),   
     #ifndef NDEBUG 
                    from.origin_list
    #else
                    NULL
    #endif 
                        ));

}

sortedlist_iterator_t SortedListFind(sortedlist_t* list, sortedlist_iterator_t from, sortedlist_iterator_t to, const void* data)
{
    int compare_res = 0;
    
    assert(NULL != data);
    assert(NULL != list);
    assert(list == to.origin_list);
    assert(list == from.origin_list);
    
    while (0 == SortedListIterIsEqual(from, to))
    {
        compare_res = list->compare(data, SortedListGetData(from),list->param);

        if (0 == compare_res)
        {
            return (from);
        }

        if (0 > compare_res) 
        {
            return (to);
        }

        from = SortedListNext(from);

    }

    return (to);
}

static int IsBefore(const void* dest_data, const void* args)
{
    compare_args_t* compare_args = (compare_args_t*)args;

    return (0 > compare_args->compare(compare_args->data, dest_data, compare_args->param));
}

void SortedListMerge(sortedlist_t* dest, sortedlist_t* src)
{
    sortedlist_iterator_t where;
    sortedlist_iterator_t tmp_src;
    sortedlist_iterator_t src_next;
    compare_args_t compare_args;

    assert(NULL != dest);
    assert(NULL != src);

    tmp_src = SortedListBegin(src);
    where = SortedListBegin(dest);
    compare_args.compare = dest->compare;
    compare_args.param = dest->param;

    while (0 == SortedListIterIsEqual(tmp_src, SortedListEnd(src)))
    {
        src_next = SortedListNext(tmp_src);

        compare_args.data = SortedListGetData(tmp_src);
        
        where.dll_iter = DLLFind(where.dll_iter, SortedListEnd(dest).dll_iter, IsBefore, &compare_args);

        DLLSplice(where.dll_iter, tmp_src.dll_iter, src_next.dll_iter);

        #ifndef NDEBUG
            tmp_src.origin_list = dest;
        #endif

        tmp_src = src_next;
    }
   
}
