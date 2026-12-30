/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <assert.h> /* assertion checking */
#include <stdlib.h> /* memory allocation,free */

#include "bst.h" /* bst API */

#define SUCCESS 0
#define FAIL 1

enum bool
{
    FALSE = 0,
    TRUE = 1
};

typedef struct bst_node bst_node_t;

struct bst_node
{
    void* data;
    bst_node_t* parent;
    bst_node_t* right;
    bst_node_t* left;
};

struct bst
{
    bst_node_t dummy;
    bst_compare_t compare;
    void* param;
};

/****************** Helper Functions *******************/

static bst_iterator_t AllTheWayLeft(bst_iterator_t iter)
{
    while (NULL != iter->left && iter != iter->left)
    {
        iter = iter->left;
    }

    return (iter);
}

static bst_iterator_t AllTheWayRight(bst_iterator_t iter)
{
    while (NULL != iter->right)
    {
        iter = iter->right;
    }

    return (iter);
}

static bst_node_t* CreateNode(void* data, bst_iterator_t head)
{
    bst_node_t* node = (bst_node_t*)malloc(sizeof(*node));
    if (NULL == node) 
    {
        return (NULL);
    }
    
    node->data = data;
    node->parent = head;
    node->left = NULL;
    node->right = NULL;

    return (node);
}

static int CountNodes(void* iter, void* param)
{
    (void)iter;

    *(size_t*)param += 1;

    return (SUCCESS);
}

static bst_node_t* IterToNode(bst_iterator_t iterator)
{
    bst_node_t* node = iterator;

    return (node);
}

static void DestroyNode(bst_node_t* node)
{
    if (NULL == node) 
    {
        return;
    }

    DestroyNode(node->left);
    DestroyNode(node->right);

    free(node);
    node = NULL;
}

/****************** API Functions *******************/

bst_t* BSTCreate(bst_compare_t compare, void* param)
{
    bst_t* tree = NULL;

    assert(NULL != compare);

    tree = (bst_t*)malloc(sizeof(*tree));
    if (NULL == tree) 
    {
        return (NULL);
    }

    tree->compare = compare;
    tree->param = param;
    tree->dummy.data = NULL;
    tree->dummy.parent = NULL;
    tree->dummy.left = &tree->dummy;
    tree->dummy.right = NULL;

    return (tree);
}

void BSTDestroy(bst_t* tree)
{
    assert(NULL != tree);

    if (FALSE == BSTIsEmpty(tree)) 
    {
        DestroyNode(tree->dummy.left);
    }
    
    free(tree);
    tree = NULL;
} 

bst_iterator_t BSTInsert(bst_t* tree, void* data)
{
    bst_node_t* curr = NULL;
    bst_node_t* parent = NULL;
    bst_node_t* new_node = NULL;
    int res = -1;

    assert(NULL != tree);
    assert(NULL != data);

    parent = &(tree->dummy);
    curr = tree->dummy.left;
    
    while (NULL != curr && FALSE == BSTIsSameIter(curr, BSTEnd(tree))) 
    {
        parent = curr;
        res = tree->compare(data, curr->data, tree->param);
        if (0 == res) 
        {
            return (curr);
        }
        else if (0 < res) 
        {
            curr = curr->right;
        }
        else 
        {
            curr = curr->left;
        }
    }

    new_node = CreateNode(data,parent);
    if (NULL == new_node) 
    {
        return (BSTEnd(tree));
    }

    if ((parent == &tree->dummy) || (0 > tree->compare(data, parent->data, tree->param))) 
    {
        parent->left = new_node;
    }
    else 
    {
        parent->right = new_node;
    } 

    return (new_node); 
} 

bst_iterator_t BSTRemove(bst_iterator_t iter)
{
    bst_iterator_t next = NULL;
    bst_iterator_t parent = NULL;
    bst_iterator_t child = NULL;
    void* tmp_data = NULL;

    assert(NULL != iter);

    next = BSTNext(iter);
    
    if (NULL != iter->left && NULL != iter->right) 
    {
        tmp_data = iter->data;
        iter->data = next->data;
        next->data = tmp_data;

        iter = next;
    }

    if (NULL != iter->left) 
    {
        child = iter->left;
    }
    else 
    {
        child = iter->right;
    }

    parent = iter->parent;

    if (NULL != child) 
    {
        child->parent = parent;
    }

    if (iter == parent->left) 
    {
        parent->left = child;
    }
    else 
    {
        parent->right = child;
    }

    if (NULL == parent->parent && NULL == child)
    {
        parent->left = parent;
    }

    free(iter);
    iter = NULL;

    return (next);
}

bst_iterator_t BSTFind(const bst_t* tree, const void* data)
{
    bst_iterator_t runner = NULL;
    int res = 0;

    assert(NULL != tree);
    assert(NULL != data);

    runner = tree->dummy.left;

    while (NULL != runner) 
    {
        res = tree->compare(data,runner->data, tree->param);
        if (0 == res) 
        {
            return (runner);
        }
        else if (0 < res) 
        {
            runner = runner->right;   
        }
        else
        {
            runner = runner->left;
        }
    }

    return (BSTEnd(tree));
}

size_t BSTSize(const bst_t* tree)
{
    size_t count = 0;

    assert(NULL != tree);

    BSTForEach(BSTBegin(tree), BSTEnd(tree), CountNodes, &count);

    return (count);
}

int BSTIsEmpty(const bst_t* tree)
{
    assert(NULL != tree);

    return (&tree->dummy == tree->dummy.left);
}

int BSTForEach(bst_iterator_t from, bst_iterator_t to, bst_action_t action, void* param)
{
    int res = 0;

    assert(NULL != action);
    assert(NULL != from);
    assert(NULL != to);

    while (FALSE == BSTIsSameIter(from, to)) 
    {
        res = action(from->data, param);
        if (0 != res) 
        {
            return (res);
        }

        from = BSTNext(from);
    }

    return (SUCCESS); 
}

bst_iterator_t BSTBegin(const bst_t* tree)
{
    assert(NULL != tree);

    return(AllTheWayLeft(tree->dummy.left));
}

bst_iterator_t BSTEnd(const bst_t* tree)
{
    assert(NULL != tree);

    return ((bst_iterator_t)&tree->dummy);
}

bst_iterator_t BSTNext(bst_iterator_t iter)
{
    bst_iterator_t runner = NULL;

    assert(NULL != iter);

    if (NULL != iter->right) 
    {
        return (AllTheWayLeft(iter->right));
    }

    runner = iter->parent;

    while (NULL != runner->parent && iter == runner->right) 
    {
        iter = runner;
        runner = runner->parent;  
    }

    return (runner); 
}

bst_iterator_t BSTPrev(bst_iterator_t iter)
{
    bst_iterator_t parent = NULL;

    assert(NULL != iter);

    if (NULL == iter->parent) 
    {
        if (NULL == iter->left) 
        {
            return (iter);
        }

        return (AllTheWayRight(iter->left));
    }

    if (NULL != iter->left) 
    {
        return (AllTheWayRight(iter->left));
    }

    parent = iter->parent;
    
    while ((NULL != parent->parent) && (iter == parent->left)) 
    {
        iter = parent;
        parent = parent->parent;
    }

    return (parent);
}

void* BSTGetData(const bst_iterator_t iter)
{
    assert(NULL != iter);

    return (iter->data);
}

int BSTIsSameIter(const bst_iterator_t iter1, const bst_iterator_t iter2)
{
    bst_node_t* node1 = NULL;
    bst_node_t* node2 = NULL;

    assert(NULL != iter1);
    assert(NULL != iter2);

    node1 = IterToNode(iter1);
    node2 = IterToNode(iter2);

    return (node1 == node2);
}