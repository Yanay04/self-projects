/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Test file for validating
 * bit array utility functions.
 *
 *****************************/

#include "bit_array.h"
#define WORD_SIZE_BY_BIT (sizeof(size_t) * 8) /*Word Size by bits */
#define ULONG_MAX ((size_t) -1)               /* Max value size_t*/
#define ULONG_HIGHEST_BIT                                                      \
    (1UL << ((sizeof(unsigned long) * 8) -                                     \
             1)) /* Mask for msb set 1 and the other 0*/

/* =========================
          TEST PRINTER
   ========================= */

void PrintTest(const char* name, int condition, const char* msg)
{
    if (condition)
    {
        printf("\n");
        printf("\033[1;"
               "32m┌───────────────────────────────────────────────────────────"
               "─────┐\033[0m\n");
        printf("\033[1;32m     ✔️  %s CHECK: SUCCESSFUL TEST    \033[0m\n",
               name);
        printf("\033[1;"
               "32m└───────────────────────────────────────────────────────────"
               "─────┘\033[0m\n");
        printf("\n");
    }
    else
    {
        printf("\n");
        printf("\033[1;37;"
               "41m┌───────────────────────────────────────────────────────────"
               "──┐\033[0m\n");
        printf("\033[1;37;41m     ✘  %s CHECK: FAILED TEST         \033[0m\n",
               name);
        printf("\033[1;37;"
               "41m└───────────────────────────────────────────────────────────"
               "──┘\033[0m\n");
        printf("\n");
    }

    printf("array output: %s\n", msg);
}

/* =========================
        ORIGINAL TESTS
   ========================= */

void TestCreate(void)
{
    bit_arr_t arr;
    char str[128];

    arr = BitArrCreate();

    PrintTest("BitArrCreate", arr == 0, ToString(arr, str));
}

void TestSetAll(void)
{
    bit_arr_t arr;
    char str[128];

    arr = BitArrCreate();
    arr = SetAll(arr);

    PrintTest("SetAll", arr == ULONG_MAX, ToString(arr, str));
}

void TestResetAll(void)
{
    bit_arr_t arr;
    char str[128];

    arr = BitArrCreate();
    arr = SetAll(arr);
    arr = ResetAll(arr);

    PrintTest("ResetAll", arr == 0, ToString(arr, str));
}

void TestSetOn(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 0);
    arr = SetOn(arr, WORD_SIZE_BY_BIT - 1);

    expected = 0;
    expected |= 1UL;
    expected |= (1UL << (WORD_SIZE_BY_BIT - 1));

    PrintTest("SetOn", arr == expected, ToString(arr, str));
}

void TestSetOff(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();
    arr = SetAll(arr);

    arr = SetOff(arr, 0);
    arr = SetOff(arr, WORD_SIZE_BY_BIT - 1);

    expected = ULONG_MAX;
    expected &= ~(1UL);
    expected &= ~(1UL << (WORD_SIZE_BY_BIT - 1));

    PrintTest("SetOff", arr == expected, ToString(arr, str));
}

void TestSetBit(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    size_t i;
    char str[128];

    arr = BitArrCreate();

    for (i = 0; i < WORD_SIZE_BY_BIT; ++i)
    {
        arr = SetBit(arr, i, 1);
    }

    expected = ULONG_MAX;

    PrintTest("SetBit all ON", arr == expected, ToString(arr, str));

    for (i = 0; i < WORD_SIZE_BY_BIT; i += 2)
    {
        arr = SetBit(arr, i, 0);
    }

    expected = 0;

    for (i = 1; i < WORD_SIZE_BY_BIT; i += 2)
    {
        expected |= (1UL << i);
    }

    PrintTest("SetBit alternating", arr == expected, ToString(arr, str));
}

void TestFlip(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 1);
    arr = SetOn(arr, 3);

    arr = Flip(arr, 1);

    expected = 0;
    expected |= (1UL << 3);

    PrintTest("Flip", arr == expected, ToString(arr, str));
}

void TestMirror(void)
{
    bit_arr_t arr;
    bit_arr_t original;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 1);
    arr = SetOn(arr, WORD_SIZE_BY_BIT - 2);

    original = arr;

    arr = Mirror(arr);
    arr = Mirror(arr);

    PrintTest("Mirror involution", arr == original, ToString(arr, str));
}

void TestRotateLeft(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 0);
    arr = RotateLeft(arr, 1);

    expected = (1UL << 1);

    PrintTest("RotateLeft", arr == expected, ToString(arr, str));
}

void TestRotateRight(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 2);
    arr = RotateRight(arr, 3);

    expected = (1UL << (WORD_SIZE_BY_BIT - 1));

    PrintTest("RotateRight", arr == expected, ToString(arr, str));
}

void TestCount(void)
{
    bit_arr_t arr;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 0);
    arr = SetOn(arr, 5);

    PrintTest("Count exact", CountOn(arr) == 2, ToString(arr, str));

    arr = SetAll(arr);

    PrintTest("Count full", CountOn(arr) == WORD_SIZE_BY_BIT,
              ToString(arr, str));
}

/* =========================
      EXTRA TESTS
   ========================= */

void TestSetBitIdempotent(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetBit(arr, 5, 1);
    arr = SetBit(arr, 5, 1);

    expected = (1UL << 5);

    PrintTest("SetBit idempotent", arr == expected, ToString(arr, str));
}

void TestStressPattern(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    size_t i;
    char str[128];

    arr = BitArrCreate();

    for (i = 0; i < WORD_SIZE_BY_BIT; ++i)
    {
        arr = SetBit(arr, i, i % 2);
    }

    expected = 0;

    for (i = 1; i < WORD_SIZE_BY_BIT; i += 2)
    {
        expected |= (1UL << i);
    }

    PrintTest("Stress pattern", arr == expected, ToString(arr, str));
}

void TestFlipPattern(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();
    arr = SetAll(arr);

    arr = Flip(arr, 0);
    arr = Flip(arr, 1);
    arr = Flip(arr, 2);

    expected = ULONG_MAX;
    expected ^= (1UL << 0);
    expected ^= (1UL << 1);
    expected ^= (1UL << 2);

    PrintTest("Flip pattern", arr == expected, ToString(arr, str));
}

void TestMirrorExact(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 0);
    arr = SetOn(arr, 1);

    arr = Mirror(arr);

    expected = 0;
    expected |= (1UL << (WORD_SIZE_BY_BIT - 1));
    expected |= (1UL << (WORD_SIZE_BY_BIT - 2));

    PrintTest("Mirror exact", arr == expected, ToString(arr, str));
}

void TestRotateWrap(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, WORD_SIZE_BY_BIT - 1);
    arr = RotateLeft(arr, 1);

    expected = 1UL;

    PrintTest("Rotate wrap", arr == expected, ToString(arr, str));
}

void TestRotateFullSize(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 7);
    arr = RotateLeft(arr, WORD_SIZE_BY_BIT);

    expected = (1UL << 7);

    PrintTest("Rotate full size", arr == expected, ToString(arr, str));
}

void TestRotateOverflowTimes(void)
{
    bit_arr_t arr;
    bit_arr_t expected;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 0);
    arr = RotateLeft(arr, WORD_SIZE_BY_BIT + 3);

    expected = (1UL << 3);

    PrintTest("Rotate overflow", arr == expected, ToString(arr, str));
}

void TestCountExact(void)
{
    bit_arr_t arr;
    char str[128];

    arr = BitArrCreate();

    arr = SetOn(arr, 0);
    arr = SetOn(arr, 4);
    arr = SetOn(arr, 10);

    PrintTest("Count exact", CountOn(arr) == 3, ToString(arr, str));
}

/* =========================
            MAIN
   ========================= */

int main(void)
{
    TestCreate();
    TestSetAll();
    TestResetAll();

    TestSetOn();
    TestSetOff();

    TestSetBit();
    TestSetBitIdempotent();
    TestStressPattern();

    TestFlip();
    TestFlipPattern();

    TestMirror();
    TestMirrorExact();

    TestRotateLeft();
    TestRotateRight();
    TestRotateWrap();
    TestRotateFullSize();
    TestRotateOverflowTimes();

    TestCount();
    TestCountExact();

    return 0;
}
