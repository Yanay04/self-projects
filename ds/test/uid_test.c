#include <stdio.h> /* printf */
#include <unistd.h> /* sleep */
#include <string.h> /* strlen */
#include "../include/uid.h" /* Header File for uid */

#define SUCCESS (0)
#define FAIL    (1)

static void PrintResult(const char* test_name, int condition);

/* ---------------- TESTS ---------------- */

static int TestUIDCreateBasic(void)
{
    unique_id_t uid = UIDCreate();

    int ok = 1;

    ok &= (uid.time > 0);
    ok &= (uid.counter > 0);
    ok &= (uid.pid == getpid());
    ok &= (strlen(uid.ip) > 0);

    PrintResult("TestUIDCreateBasic", ok);

    return (ok ? SUCCESS : FAIL);
}

static int TestUIDUniqueness(void)
{
    unique_id_t uid1 = UIDCreate();
    unique_id_t uid2 = UIDCreate();

    int ok = 1;

    ok &= (!UIDIsSame(uid1, uid2));
    ok &= (uid2.counter == uid1.counter + 1);

    PrintResult("TestUIDUniqueness", ok);

    return (ok ? SUCCESS : FAIL);
}

static int TestUIDCopySame(void)
{
    unique_id_t uid1 = UIDCreate();
    unique_id_t uid2 = uid1;

    int ok = 1;

    ok &= UIDIsSame(uid1, uid2);

    PrintResult("TestUIDCopySame", ok);

    return (ok ? SUCCESS : FAIL);
}

static int TestUIDIsSameNegative(void)
{
    unique_id_t uid1 = UIDCreate();
    unique_id_t uid2 = UIDCreate();

    int ok = 1;

    ok &= (!UIDIsSame(uid1, uid2));

    PrintResult("TestUIDIsSameNegative", ok);

    return (ok ? SUCCESS : FAIL);
}

/* ---------------- MAIN ---------------- */

int main(void)
{
    int status = 0;

    status += TestUIDCreateBasic();
    status += TestUIDUniqueness();
    status += TestUIDCopySame();
    status += TestUIDIsSameNegative();

    if (SUCCESS == status)
    {
        printf("\n\033[1;32mALL TESTS PASSED\033[0m\n\n");
    }
    else
    {
        printf("\n\033[1;31m%d TESTS FAILED\033[0m\n\n", status);
    }

    return status;
}

/* ---------------- PRINT ---------------- */

static void PrintResult(const char* test_name, int condition)
{
    if (1 == condition)
    {
        printf("\033[1;32m[PASS]\033[0m %s\n", test_name);
    }
    else
    {
        printf("\033[1;31m[FAIL]\033[0m %s\n", test_name);
    }
}