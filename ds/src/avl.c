/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <stdlib.h> /* memory allocation */
#include <assert.h> /* assertion checking */

#include "avl.h" /* avl API */

#define TRUE (1)
#define FALSE (0)
#define SUCCESS (0)
#define FAIL (1)

#define MAX(a,b) (((a) > (b)) ? (a) : (b)) 

typedef struct avl_node avl_node_t;

struct avl
{
    avl_node_t* root;
    avl_compare_t compare;
    void* param;
};

struct avl_node
{
    void* key;
    void* value;
    avl_node_t* right;
    avl_node_t* left;
    size_t height;
};

/*========= Balance ==========*/
static int GetBalance(avl_node_t* node);
static void UpdateHeight(avl_node_t* root);
static avl_node_t* RotateLeft(avl_node_t* node);
static avl_node_t* RotateRight(avl_node_t* node);
static avl_node_t* BalanceNode(avl_node_t* node);

/*=============== Recursive & Helpers ==============*/
static avl_node_t* GetMin(avl_node_t* root);
static avl_node_t* CreateNode(void* value, void* key);
static void DestroyTree(avl_node_t* node);
static avl_node_t* InsertNode(avl_node_t* root,avl_node_t* new_node, avl_compare_t compare, void* param, insert_status_t* status);
static int GetHeight(avl_node_t* node);
static avl_node_t* RemoveNode(avl_node_t* root, const void* key, avl_compare_t compare, void* param);
static int PREForEach(avl_node_t* root, avl_action_t action, void* param);
static int InForEach(avl_node_t* root, avl_action_t action, void* param);
static int PostForEach(avl_node_t* root, avl_action_t action, void* param);
static avl_node_t* FindNode(avl_node_t* node,avl_compare_t compare, void* param, const void* key);
static size_t SizeNode(avl_node_t* node);
static int MultiFind(avl_node_t* node, avl_is_match_t is_match, void* is_match_param, dll_t* dest_list);

/*================== Helpers ===================*/
static avl_node_t* GetMin(avl_node_t* root)
{
    if (NULL == root->left) 
    {
        return (root);
    }

    return (GetMin(root->left));
}

static avl_node_t* CreateNode(void* value, void* key)
{
    avl_node_t* node = (avl_node_t*)malloc(sizeof(*node));
    if (NULL == node) 
    {
        return (NULL);
    }
    
    node->value = value;
    node->key = key;
    node->left = NULL;
    node->right = NULL;
    node->height = 0;

    return (node);
}

static void DestroyTree(avl_node_t* node)
{
    if (NULL == node) 
    {
        return;
    }

    DestroyTree(node->left);
    DestroyTree(node->right);

    free(node);
    node = NULL;
}

static avl_node_t* InsertNode(avl_node_t* root,avl_node_t* new_node, avl_compare_t compare, void* param, insert_status_t* status)
{
    int cmp_status = 0;

    if (NULL == root) 
    {
        return (new_node);
    }

    cmp_status = compare(new_node->key, root->key, param);

    if (0 > cmp_status) 
    {
        new_node = InsertNode(root->left, new_node, compare, param, status);

        if (SUCCESS != *status) 
        {
            return (root);
        }
        root->left = new_node;
    }

    else if (0 < cmp_status) 
    {
        root->right = InsertNode(root->right, new_node, compare, param, status);
    }

    else
    {
        *status = EXIST;
        return (root);
    }

    root = BalanceNode(root);
    UpdateHeight(root);
    
    return (root);
}

static int GetHeight(avl_node_t* node)
{
    if (NULL == node)
    {
        return (-1);
    }

    return (node->height);
}

static avl_node_t* RemoveNode(avl_node_t* root, const void* key, avl_compare_t compare, void* param)
{
    int cmp_status = 0;
    avl_node_t* tmp = NULL;

    if (NULL == root) 
    {
        return (NULL);
    }

    cmp_status = compare(key,root->key, param);

    if (0 > cmp_status)
    {
        root->left = RemoveNode(root->left, key, compare, param);
    }
    else if (0 < cmp_status)
    {
        root->right = RemoveNode(root->right, key, compare, param);
    }
    else
    {
        if (NULL == root->left) 
        {
            tmp = root->right;
            free(root);
            root = NULL;

            return (tmp);
        }

        else if (NULL == root->right) 
        {
            tmp = root->left;
            free(root);
            root = NULL;

            return (tmp);
        }

        else 
        {
            tmp = GetMin(root->right);

            root->value = tmp->value;
            root->key = tmp->key;

            root->right = RemoveNode(root->right, tmp->key, compare, param);
        }  
    }

    root = BalanceNode(root);
    UpdateHeight(root);

    return (root);
}

static int PREForEach(avl_node_t* root, avl_action_t action, void* param)
{
    int status = 0;

    if (NULL == root) 
    {
        return (SUCCESS);
    }

    status = action(root->value, param);
    if (SUCCESS != status) 
    {
        return (status);
    }
    
    status = PREForEach(root->left, action, param);
    if (SUCCESS != status) 
    {
        return (status);
    }

    status = PREForEach(root->right, action, param);

    return (SUCCESS);
}

static int InForEach(avl_node_t* root, avl_action_t action, void* param)
{
    int status = 0;

    if (NULL == root) 
    {
        return (SUCCESS);
    }

    status = InForEach(root->left, action, param);
    if (SUCCESS != status) 
    {
        return (status);
    }

    status = action(root->value, param);
    if (SUCCESS != status) 
    {
        return (status);
    }

    status = InForEach(root->right, action, param);
    
    return (status);
}

static int PostForEach(avl_node_t* root, avl_action_t action, void* param)
{
    int status = 0;

    if (NULL == root) 
    {
        return (SUCCESS);
    }

    else 
    {
        status = PostForEach(root->left, action, param);
        if (SUCCESS != status) 
        {
            return (status);
        }

        status = PostForEach(root->right, action, param);
        if (SUCCESS != status) 
        {
            return (status);
        }
    }

    status = action(root->value, param);

    return (status);
}

static avl_node_t* FindNode(avl_node_t* node,avl_compare_t compare, void* param, const void* key)
{
    int cmp_status = 0;

    if (NULL == node)
    {
        return (NULL);
    }

    cmp_status = compare(key, node->key, param);

    if (0 < cmp_status) 
    {
        return (FindNode(node->right, compare, param, key));
    }
    
    else if (0 > cmp_status) 
    {
        return (FindNode(node->left, compare, param, key));
    }

    else 
    {
        return (node);
    }
}

static size_t SizeNode(avl_node_t* node)
{
    if (NULL == node) 
    {
        return (0);
    }

    return (SizeNode(node->left) + SizeNode(node->right) + 1);
}

static int MultiFind(avl_node_t* node, avl_is_match_t is_match, void* is_match_param, dll_t* dest_list)
{
    int status = 0;

    if (NULL == node) 
    {
        return (SUCCESS);
    }

    status = MultiFind(node->left, is_match, is_match_param, dest_list);
    if (SUCCESS != status) 
    {
        return (status);
    }

    if (TRUE == is_match(node->value, is_match_param)) 
    {
        status = DLLPushBack(dest_list, node->key);
        if (SUCCESS != status) 
        {
            return (status);
        }
    }

    status = MultiFind(node->right, is_match, is_match_param, dest_list);

    return (status);
}

/*=========== Balance Helpers =============*/
static int GetBalance(avl_node_t* node)
{
    return (GetHeight(node->left) - GetHeight(node->right));
}

static void UpdateHeight(avl_node_t* root)
{
    long left_height = 0;
    long right_height = 0;

    assert(NULL != root);

    left_height = GetHeight(root->left);
    right_height = GetHeight(root->right);

    root->height = ((size_t)1 + (MAX(left_height, right_height)));
}

static avl_node_t* RotateLeft(avl_node_t* node)
{
    avl_node_t* new_root = NULL;

    assert(NULL != node);
    assert(NULL != node->right);

    new_root = node->right;
    node->right = new_root->left;
    new_root->left = node;

    UpdateHeight(node);
    UpdateHeight(new_root);

    return (new_root);
}

static avl_node_t* RotateRight(avl_node_t* node)
{
    avl_node_t* new_root = NULL;

    assert(NULL != node);
    assert(NULL != node->left);

    new_root = node->left;
    node->left = new_root->right;
    new_root->right = node;

    UpdateHeight(node);
    UpdateHeight(new_root);

    return (new_root);
}

static avl_node_t* BalanceNode(avl_node_t* node)
{
    int balance = 0;

    assert(NULL != node);

    balance = GetBalance(node);

    if (1 < balance) 
    {
        if (0 <= GetBalance(node->left)) 
        {
            return (RotateRight(node));
        }
        else 
        {
            node->left = RotateLeft(node->left);

            return (RotateRight(node));
        }
    }
    else if (-1 > balance) 
    {
        if (0 >= GetBalance(node->right)) 
        {
            return (RotateLeft(node));
        }
        else 
        {
            node->right = RotateRight(node->right);

            return (RotateLeft(node));
        }
    } 

    return (node);
}

/*=============== API Functions =================*/
avl_t* AVLCreate(avl_compare_t compare, void* param)
{
    avl_t* avl = NULL;

    assert(NULL != compare);

    avl = (avl_t*)malloc(sizeof(*avl));
    if (NULL == avl) 
    {
        return (NULL);
    }

    avl->compare = compare;
    avl->param = param;
    avl->root = NULL;

    return (avl);
}

void AVLDestroy(avl_t* avl)
{
    if(NULL == avl)
    {
        return;
    }

    DestroyTree(avl->root); 
    
    free(avl);
    avl = NULL;
}

int AVLInsert(avl_t* avl, void* key, void* value)
{
    insert_status_t status = SUCCESS;
    avl_node_t* new_node = NULL;

    assert(NULL != avl);
    assert(NULL != key);
    assert(NULL != value);

    new_node = CreateNode(value, key);
    if (NULL == new_node) 
    {
        return (FAIL);
    }

    avl->root = InsertNode(avl->root, new_node, avl->compare, avl->param, &status);

    if (EXIST == status) 
    {
        free(new_node);
        new_node = NULL;
    }

    return (status);
}

void AVLRemove(avl_t* avl, const void* key)
{
    assert(NULL != avl);
    assert(NULL != key);

   avl->root = RemoveNode(avl->root, key, avl->compare, avl->param);
}

void* AVLFind(const avl_t* avl, const void* key)
{
    avl_node_t* node = NULL;

    assert(NULL != avl);
    assert(NULL != key);

    node = FindNode(avl->root, avl->compare, avl->param, key);

    return (NULL == node ? NULL : node->value);
}

size_t AVLSize(const avl_t* avl)
{
    assert(NULL != avl);

    return (SizeNode(avl->root));
}

int AVLIsEmpty(const avl_t* avl)
{
    assert(NULL != avl);

   return (NULL == avl->root);
}

size_t AVLHeight(const avl_t* avl)
{
    assert(NULL != avl);

    if (NULL == avl->root) 
    {
        return (0);
    }

    return ((size_t)avl->root->height);
}

int AVLForEach(avl_t* avl, avl_action_t action, void* param, traverse_order_t traverse_order)
{
    int status = 0;

    assert(NULL != avl);
    assert(NULL != action);

    switch (traverse_order) 
    {
        case (PRE_ORDER):
            status = PREForEach(avl->root, action, param);
            break;

        case (POST_ORDER):
            status = PostForEach(avl->root, action, param);
            break;

        case (IN_ORDER):
            status = InForEach(avl->root, action, param);
            break;

        default:
            return (FAIL);      
    }    

    return (status);
}

int AVLMultiFind(const avl_t* avl, avl_is_match_t is_match, void* is_match_param, dll_t* dest_list)
{
    assert(NULL != avl);
    assert(NULL != is_match);
    assert(NULL != dest_list);

    return (MultiFind(avl->root, is_match, is_match_param, dest_list));
}

int AVLMultiRemove(avl_t* avl, avl_is_match_t is_match, void* is_match_param)
{
    dll_iterator_t iter_idx = NULL;
    dll_t* list = NULL;
    int status = 0;
    void* tmp_key = NULL;

    assert(NULL != avl);
    assert(NULL != is_match);

    list = DLLCreate();
    if (NULL == list) 
    {
        return (FAIL);
    }

    status = AVLMultiFind(avl, is_match, is_match_param, list);
    if (SUCCESS != status) 
    {
        DLLDestroy(list);
        return (status);
    }

    iter_idx = DLLBegin(list);

    while (FALSE == DLLIsSameIter(iter_idx, DLLEnd(list))) 
    {
        tmp_key = DLLGetData(iter_idx);

        AVLRemove(avl, tmp_key);

        iter_idx = DLLNext(iter_idx);
    }

    DLLDestroy(list);

    return (SUCCESS);
}
