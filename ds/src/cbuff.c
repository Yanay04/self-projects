/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: source file for circular buffer API
 * contains implemamtations to utility functions.
 *
 *****************************/

#include "cbuff.h" /* Header File */
#include <assert.h> /* assertion checking */
#include <stdlib.h> /* Memory allocation */
#include <string.h> /* memmove */

#define WRITE(buff) (((buff)->size + (buff)->read) % buff->capacity)
#define MIN_SIZE(a,b) (((a) < (b)) ? (a) : (b))

struct cbuff
{
    size_t capacity;
    size_t read;
    size_t size;
    char buff[1];
};

cbuff_t* CbuffCreate(size_t capacity)
{
    cbuff_t* cbuff = NULL;

    assert(0 != capacity);

    cbuff = (cbuff_t*)malloc(offsetof(cbuff_t, buff) + (capacity * sizeof(char)));

    if (NULL == cbuff)
    {
        return (NULL);
    }

    cbuff->capacity = capacity;
    cbuff->size = 0;
    cbuff->read = 0;

    return (cbuff);
}

void CbuffDestroy(cbuff_t* cbuff)
{
    free(cbuff);
    cbuff = NULL;
}

size_t CbuffWrite(cbuff_t* cbuff, const char* src, size_t n)
{
    size_t write_index = 0;
    size_t first_chunk = 0;

    assert(NULL != cbuff);
    assert(NULL != src);

    n = MIN_SIZE(n, CbuffFreeSpace(cbuff));

    write_index = WRITE(cbuff);
    first_chunk = MIN_SIZE(cbuff->capacity - write_index, n);

    memmove(cbuff->buff + write_index, src, first_chunk);
    memmove(cbuff->buff, src + first_chunk, n - first_chunk);

    cbuff->size += n;

    return (n);
}

size_t CbuffRead(cbuff_t* cbuff, char* dest, size_t n)
{
    size_t first_chunk = 0;

    assert(NULL != cbuff);
    assert(NULL != dest);

    n = MIN_SIZE(n, cbuff->size);

    first_chunk = MIN_SIZE(cbuff->capacity - cbuff->read, n);

    memmove(dest, cbuff->buff + cbuff->read, first_chunk);

    memmove(dest + first_chunk, cbuff->buff, n - first_chunk);

    cbuff->read = (cbuff->read + n) % cbuff->capacity;
    cbuff->size -= n;

    return (n);
}

size_t CbuffCapacity(const cbuff_t* cbuff)
{
    assert(NULL != cbuff);

    return (cbuff->capacity);
}

size_t CbuffFreeSpace(const cbuff_t* cbuff)
{
    assert(NULL != cbuff);

    return (CbuffCapacity(cbuff) - cbuff->size);
}

int CbuffIsEmpty(const cbuff_t* cbuff)
{
    assert(NULL != cbuff);

    return (0 == cbuff->size);
    
}