/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: implements a stack data structure, supporting standard LIFO
 * operations. It manages memory and provides utility functions for safe and
 * efficient stack handling
 *
 *****************************/

#include "stack.h"

struct stack
{
    size_t element_size;
    size_t capacity;
    size_t size;
    char data[1];
};

stack_t* StackCreate(size_t capacity, size_t element_size)
{
    stack_t* stack = NULL;

    assert(capacity > 0);
    assert(element_size > 0);

    stack = (stack_t*) malloc(sizeof(stack_t) + (capacity * element_size) - sizeof(size_t));
    if (NULL == stack)
    {
        return (NULL);
    }

    stack->element_size = element_size;
    stack->capacity = capacity;
    stack->size = 0;

    return (stack);
}

void StackDestroy(stack_t* stack)
{
    free(stack);
    stack = NULL;
}

void StackPush(stack_t* stack, const void* data)
{
    assert(NULL != stack);

    memcpy(stack->data + (stack->size * stack->element_size), data,
           stack->element_size);

    stack->size++;
}

void StackPop(stack_t* stack)
{
    assert(NULL != stack);

    --stack->size;

}

int IsStackEmpty(const stack_t* stack)
{
    assert(NULL != stack);

    return (stack->size == 0 ? 1 : 0);
}

static int IsStackFull(const stack_t* stack)
{
    assert(NULL != stack);

    return (stack->size == stack->capacity ? 1 : 0);
}

void* StackPeek(const stack_t* stack)
{
    assert(NULL != stack);

    return (void*) (stack->data + (stack->element_size * (stack->size - 1)));
}

size_t StackSize(const stack_t* stack)
{
    assert(NULL != stack);

    return (stack->size);
}

size_t StackCapacity(const stack_t* stack)
{
    assert(NULL != stack);

    return (stack->capacity);
}
