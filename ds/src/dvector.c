/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Source file for dynamic vector API
 * contains implementation of vector functions
 * grows accordinglly to space needs.
 *****************************/

#include "dvector.h" /* Header File */

#define GROWTH_FACTOR (2)
#define SHRINK_FACTOR (0.25)
#define SUCCESS (0)
#define FAIL (1)

struct dvector
{
    size_t element_size;
    size_t size;
    size_t capacity;
    char* data;
};

dvector_t* DvectorCreate(size_t capacity, size_t element_size)
{
    dvector_t* dvector = NULL;

    assert(capacity > 0);
    assert(element_size > 0);

    dvector = (dvector_t*)malloc(sizeof(*dvector));
    if (NULL == dvector)
    {
        return (NULL);
    }

    dvector->data = (char*)malloc(capacity * element_size);

    if (NULL == dvector->data)
    {
        free(dvector);
        dvector = NULL;

        return (NULL);
    }

    dvector->element_size = element_size;
    dvector->capacity = capacity;
    dvector->size = 0;

    return (dvector);
}

void DvectorDestroy(dvector_t* dvector)
{
    assert(NULL != dvector);

    free(dvector->data);
    dvector->data = NULL;

    free(dvector);
    dvector = NULL;
}

void* DvectorGetAccess(dvector_t* dvector, size_t index)
{
    assert(NULL != dvector);
    assert(index <= dvector->size);

    return (dvector->data + (index * dvector->element_size));
}

int DvectorReserve(dvector_t* dvector, size_t new_capacity)
{
    char* tmp = NULL;

    assert(NULL != dvector);

    tmp = (char*) realloc(dvector->data, (new_capacity * dvector->element_size));
    if (NULL == tmp)
    {
        return (FAIL);
    }

    dvector->data = tmp;
    dvector->capacity = new_capacity;

    return (SUCCESS);
}

int DvectorPushEnd(dvector_t* dvector, void* data)
{
    assert(NULL != dvector);
    assert(NULL != data);

    if (dvector->size == dvector->capacity)
    {
        if (DvectorReserve(dvector, dvector->capacity * GROWTH_FACTOR))
        {
            return (FAIL);
        }
    }

    memcpy(DvectorGetAccess(dvector, dvector->size), data, dvector->element_size);

    dvector->size++;

    return (SUCCESS);
}

int DvectorPopEnd(dvector_t* dvector)
{
    assert(NULL != dvector);

    dvector->size--;

    if (dvector->size <= (dvector->capacity * SHRINK_FACTOR) && dvector->size > 0 )
    {
        if (DvectorReserve(dvector, (dvector->size * GROWTH_FACTOR)))
        {
            return (FAIL);
        }
    }

    return (SUCCESS);
}

size_t DvectorSize(dvector_t* dvector)
{
    assert(NULL != dvector);

    return (dvector->size);
}

size_t DvectorCapacity(dvector_t* dvector)
{
    assert(NULL != dvector);

    return (dvector->capacity);
}

int DvectorShrinkToFit(dvector_t* dvector)
{
    assert(NULL != dvector);

    if (DvectorReserve(dvector, dvector->size * GROWTH_FACTOR))
    {
        return (FAIL);
    }

    return (SUCCESS);
}
