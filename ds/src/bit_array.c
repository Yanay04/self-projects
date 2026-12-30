/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Implementation file for
 * bit array utility functions.
 *
 *****************************/

#include "bit_array.h"

#define WORD_SIZE_BY_BIT (sizeof(size_t) * 8) /*Word Size by bits */
#define ULONG_MAX ((size_t) -1)               /* Max value size_t*/
#define ULONG_HIGHEST_BIT                                                                          \
    (1UL << ((sizeof(unsigned long) * 8) - 1)) /* Mask for msb set 1 and the other 0*/

bit_arr_t BitArrCreate(void)
{
    bit_arr_t arr = 0ul;

    return (arr);
}

bit_arr_t SetAll(bit_arr_t arr)
{
    return (arr |= ULONG_MAX);
}

bit_arr_t ResetAll(bit_arr_t arr)
{
    unsigned long array = (unsigned long) arr;

    return (array &= 0);
}

bit_arr_t SetOn(bit_arr_t arr, unsigned int index)
{
    bit_arr_t mask = 1;
    unsigned long tmp = (unsigned long) arr;

    assert(index < WORD_SIZE_BY_BIT);

    return (arr | (mask << index));
}

bit_arr_t SetOff(bit_arr_t arr, unsigned int index)
{
    bit_arr_t mask = 1;

    assert(index < WORD_SIZE_BY_BIT);

    mask <<= index;

    return (arr &= ~mask);
}

bit_arr_t SetBit(bit_arr_t arr, unsigned int index, int value)
{
    assert(index < WORD_SIZE_BY_BIT);

    return (value == 1) ? SetOn(arr, index) : SetOff(arr, index);
}

int GetVal(bit_arr_t arr, unsigned int index)
{
    bit_arr_t mask = 1;

    assert(index < WORD_SIZE_BY_BIT);

    mask <<= index;

    return (!!(arr & mask));
}

bit_arr_t Flip(bit_arr_t arr, unsigned int index)
{
    bit_arr_t mask = 1;

    assert(index < WORD_SIZE_BY_BIT);

    mask <<= index;

    return (arr ^= mask);
}

bit_arr_t Mirror(bit_arr_t arr)
{
    bit_arr_t mirror = BitArrCreate();
    size_t i = 0;

    for (; i < WORD_SIZE_BY_BIT; i++)
    {
        mirror = mirror << 1;
        mirror |= (arr & 1);
        arr >>= 1;
    }

    return (mirror);
}

bit_arr_t RotateLeft(bit_arr_t arr, unsigned int times)
{

    return (arr >> (WORD_SIZE_BY_BIT - (times % WORD_SIZE_BY_BIT)) |
            (arr << (times % WORD_SIZE_BY_BIT)));
}

bit_arr_t RotateRight(bit_arr_t arr, unsigned int times)
{
    return RotateLeft(arr, (WORD_SIZE_BY_BIT - times));
}

unsigned int CountOn(bit_arr_t arr)
{
    bit_arr_t mask = 1;
    int count = 0;

    for (; mask != 0; mask <<= 1)
    {
        if ((arr & mask) > 0)
        {
            count++;
        }
    }

    return (count);
}

unsigned int CountOff(bit_arr_t arr)
{
    return (WORD_SIZE_BY_BIT - CountOn(arr));
}

char* ToString(bit_arr_t arr, char* target)
{
    size_t i = 0;
    bit_arr_t mask = ULONG_HIGHEST_BIT;

    while (0 != mask)
    {
        target[i] = (mask & arr) ? '1' : '0';
        mask >>= 1;
        i++;
    }

    target[i] = '\0';

    return (target);
}