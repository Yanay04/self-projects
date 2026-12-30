/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description: Test file for circular buffer API implemantation.
 *
 *****************************/

#include "cbuff.h" /* Header File */
#include <stdio.h> /* printf , size_t */
#include <string.h> /* memmove */

#define GREEN "\033[1;32m"
#define RED "\033[1;31m"
#define RESET "\033[0m"

static void PrintTest(const char* name, int result)
{
    if (result)
    {
        printf(GREEN "[PASS] %s\n" RESET, name);
    }
    else
    {
        printf(RED "[FAIL] %s\n" RESET, name);
    }
}

static int TestCreateAndEmpty();
static int TestSimpleWriteRead();
static int TestCapacityAndFreeSpace();
static int TestWriteMoreThanCapacity();
static int TestReadMoreThanSize();
static int TestWrapAround();
static int TestFullBuffer();
static int TestPartialReadWrite();
static int TestZeroReadWrite();
static int TestReuseAfterEmpty();
static int TestMultipleWrapAround();
static int TestFreeSpaceTracking();
static int TestReadFromEmpty();
static int TestWriteOnlyAvailableSpace();
static int TestWrapAroundWriteBoundary();

int main()
{
    printf("\n===== CBUFF TESTS =====\n\n");

    PrintTest("Create and empty", TestCreateAndEmpty());
    PrintTest("Simple write and read", TestSimpleWriteRead());
    PrintTest("Capacity and free space", TestCapacityAndFreeSpace());
    PrintTest("Write more than capacity", TestWriteMoreThanCapacity());
    PrintTest("Read more than current size", TestReadMoreThanSize());
    PrintTest("Wrap around", TestWrapAround());
    PrintTest("Full buffer", TestFullBuffer());
    PrintTest("Partial read and write", TestPartialReadWrite());

    PrintTest("Zero read/write", TestZeroReadWrite());
    PrintTest("Reuse after empty", TestReuseAfterEmpty());
    PrintTest("Multiple wrap around", TestMultipleWrapAround());
    PrintTest("Free space tracking", TestFreeSpaceTracking());
    PrintTest("Read from empty", TestReadFromEmpty());
    PrintTest("Write only available space", TestWriteOnlyAvailableSpace());
    PrintTest("Wrap around write boundary", TestWrapAroundWriteBoundary());

    printf("\n===== END TESTS =====\n\n");

    return 0;
}

static int TestCreateAndEmpty()
{
    cbuff_t* cbuff = CbuffCreate(10);
    int result = 1;

    result = result && (NULL != cbuff);
    result = result && (1 == CbuffIsEmpty(cbuff));
    result = result && (10 == CbuffFreeSpace(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestSimpleWriteRead()
{
    cbuff_t* cbuff = CbuffCreate(10);
    char src[] = "abcd";
    char dest[10] = {0};
    size_t written = 0;
    size_t read = 0;
    int result = 1;

    written = CbuffWrite(cbuff, src, 4);
    read = CbuffRead(cbuff, dest, 4);

    result = result && (4 == written);
    result = result && (4 == read);
    result = result && (0 == strcmp(dest, "abcd"));
    result = result && (1 == CbuffIsEmpty(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestCapacityAndFreeSpace()
{
    cbuff_t* cbuff = CbuffCreate(8);
    int result = 1;

    result = result && (8 == CbuffCapacity(cbuff));
    result = result && (8 == CbuffFreeSpace(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestWriteMoreThanCapacity()
{
    cbuff_t* cbuff = CbuffCreate(5);
    char src[] = "abcdefg";
    size_t written = 0;
    int result = 1;

    written = CbuffWrite(cbuff, src, 7);

    result = result && (5 == written);
    result = result && (0 == CbuffFreeSpace(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestReadMoreThanSize()
{
    cbuff_t* cbuff = CbuffCreate(10);
    char src[] = "abc";
    char dest[10] = {0};
    size_t read = 0;
    int result = 1;

    CbuffWrite(cbuff, src, 3);
    read = CbuffRead(cbuff, dest, 8);

    result = result && (3 == read);
    result = result && (0 == strcmp(dest, "abc"));
    result = result && (1 == CbuffIsEmpty(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestWrapAround()
{
    cbuff_t* cbuff = CbuffCreate(5);
    char src1[] = "abcde";
    char src2[] = "XY";
    char temp[10] = {0};
    char dest[10] = {0};
    int result = 1;

    CbuffWrite(cbuff, src1, 5);
    CbuffRead(cbuff, temp, 3);
    CbuffWrite(cbuff, src2, 2);
    CbuffRead(cbuff, dest, 4);

    result = result && (0 == strcmp(dest, "deXY"));

    CbuffDestroy(cbuff);

    return result;
}

static int TestFullBuffer()
{
    cbuff_t* cbuff = CbuffCreate(4);
    char src1[] = "abcd";
    char src2[] = "e";
    size_t written1 = 0;
    size_t written2 = 0;
    int result = 1;

    written1 = CbuffWrite(cbuff, src1, 4);
    written2 = CbuffWrite(cbuff, src2, 1);

    result = result && (4 == written1);
    result = result && (0 == written2);
    result = result && (0 == CbuffFreeSpace(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestPartialReadWrite()
{
    cbuff_t* cbuff = CbuffCreate(6);
    char src1[] = "abcd";
    char src2[] = "efg";
    char temp[10] = {0};
    char dest[10] = {0};
    int result = 1;

    CbuffWrite(cbuff, src1, 4);
    CbuffRead(cbuff, temp, 2);
    CbuffWrite(cbuff, src2, 3);
    CbuffRead(cbuff, dest, 5);

    result = result && (0 == strcmp(temp, "ab"));
    result = result && (0 == strcmp(dest, "cdefg"));
    result = result && (1 == CbuffIsEmpty(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestZeroReadWrite()
{
    cbuff_t* cbuff = CbuffCreate(10);
    char src[] = "abc";
    char dest[10] = {0};
    int result = 1;

    result = result && (0 == CbuffWrite(cbuff, src, 0));
    result = result && (0 == CbuffRead(cbuff, dest, 0));
    result = result && (1 == CbuffIsEmpty(cbuff));
    result = result && (10 == CbuffFreeSpace(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestReuseAfterEmpty()
{
    cbuff_t* cbuff = CbuffCreate(5);
    char src[] = "abcde";
    char dest[10] = {0};
    int result = 1;

    CbuffWrite(cbuff, src, 5);
    CbuffRead(cbuff, dest, 5);

    result = result && (1 == CbuffIsEmpty(cbuff));

    memset(dest, 0, sizeof(dest));

    CbuffWrite(cbuff, src, 5);
    CbuffRead(cbuff, dest, 5);

    result = result && (0 == strcmp(dest, "abcde"));

    CbuffDestroy(cbuff);

    return result;
}

static int TestMultipleWrapAround()
{
    cbuff_t* cbuff = CbuffCreate(4);
    char dest[10] = {0};
    int result = 1;

    CbuffWrite(cbuff, "abcd", 4);
    CbuffRead(cbuff, dest, 2);
    CbuffWrite(cbuff, "ef", 2);

    memset(dest, 0, sizeof(dest));

    CbuffRead(cbuff, dest, 4);

    result = result && (0 == strcmp(dest, "cdef"));

    CbuffDestroy(cbuff);

    return result;
}

static int TestFreeSpaceTracking()
{
    cbuff_t* cbuff = CbuffCreate(10);
    char tmp[10] = {0};
    int result = 1;

    result = result && (10 == CbuffFreeSpace(cbuff));

    CbuffWrite(cbuff, "abcd", 4);
    result = result && (6 == CbuffFreeSpace(cbuff));

    CbuffRead(cbuff, tmp, 2);
    result = result && (8 == CbuffFreeSpace(cbuff));

    CbuffWrite(cbuff, "xyz", 3);
    result = result && (5 == CbuffFreeSpace(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestReadFromEmpty()
{
    cbuff_t* cbuff = CbuffCreate(10);
    char dest[10] = {0};
    int result = 1;

    result = result && (0 == CbuffRead(cbuff, dest, 5));
    result = result && (1 == CbuffIsEmpty(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestWriteOnlyAvailableSpace()
{
    cbuff_t* cbuff = CbuffCreate(5);
    int result = 1;

    CbuffWrite(cbuff, "abcd", 4);

    result = result && (1 == CbuffWrite(cbuff, "xyz", 3));
    result = result && (0 == CbuffFreeSpace(cbuff));

    CbuffDestroy(cbuff);

    return result;
}

static int TestWrapAroundWriteBoundary()
{
    cbuff_t* cbuff = CbuffCreate(5);
    char tmp[10] = {0};
    char dest[10] = {0};
    int result = 1;

    CbuffWrite(cbuff, "abcd", 4);
    CbuffRead(cbuff, tmp, 3);

    CbuffWrite(cbuff, "XYZ", 3);

    CbuffRead(cbuff, dest, 4);

    result = result && (0 == strcmp(dest, "dXYZ"));

    CbuffDestroy(cbuff);

    return result;
}