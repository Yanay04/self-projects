/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdio.h> /* printf */
#include <time.h> /* time stumpe */
#include "task.h" /* Header File */
#include "uid.h" /* uid API for using */

#define SUCCESS (0)
#define FAIL (1)
#define GREEN "\033[1;32m"
#define RED "\033[1;31m"
#define RESET "\033[0m"

static void PrintResult(const char* test_name, int condition);

static int TestCreate(void);
static int TestExecute(void);
static int TestReschedule(void);
static int TestDeschedule(void);
static int TestUpdateTime(void);
static int TestUID(void);
static int TestEdgeCases(void);

static int ActionReschedule(void *param);
static int ActionDeschedule(void *param);
static int ActionFail(void *param);

static int g_action_counter = 0;
static int g_cleanup_counter = 0;

int main(void)
{
    int status = 0;

    status += TestCreate();
    status += TestExecute();
    status += TestReschedule();
    status += TestDeschedule();
    status += TestUpdateTime();
    status += TestUID();
    status += TestEdgeCases();

    if (SUCCESS == status)
    {
        printf("\n" GREEN "ALL TASK TESTS PASSED\n" RESET);
    }
    else
    {
        printf("\n" RED "%d TASK TESTS FAILED\n" RESET, status);
    }

    return status;
}

static void PrintResult(const char* test_name, int condition)
{
    if (condition)
    {
        printf(GREEN "[PASS] %s\n" RESET, test_name);
    }
    else
    {
        printf(RED "[FAIL] %s\n" RESET, test_name);
    }
}

static int ActionReschedule(void *param)
{
    (void)param;
    ++g_action_counter;
    return 0;
}

static int ActionDeschedule(void *param)
{
    (void)param;
    ++g_action_counter;
    return 1;
}

static int ActionFail(void *param)
{
    (void)param;
    ++g_action_counter;
    return -1;
}

static void CleanupFunc(void *param)
{
    (void)param;
    ++g_cleanup_counter;
}

/* ---------- Tests ---------- */

static int TestCreate(void)
{
    task_t *task = TaskCreate(5, ActionReschedule, CleanupFunc, NULL, NULL);

    if (NULL == task)
    {
        PrintResult("TestCreate", 0);
        return FAIL;
    }

    TaskDestroy(task);

    PrintResult("TestCreate", 1);
    return SUCCESS;
}

static int TestExecute(void)
{
    task_t *task = TaskCreate(1, ActionReschedule, CleanupFunc, NULL, NULL);

    g_action_counter = 0;

    if (0 != TaskExecute(task))
    {
        TaskDestroy(task);
        PrintResult("TestExecute", 0);
        return (FAIL);
    }

    if (1 != g_action_counter)
    {
        TaskDestroy(task);
        PrintResult("TestExecute", 0);
        return FAIL;
    }

    TaskDestroy(task);

    PrintResult("TestExecute", 1);
    return (SUCCESS);
}

static int TestReschedule(void)
{
    task_t *task = TaskCreate(2, ActionReschedule, CleanupFunc, &g_action_counter, &g_cleanup_counter);

    time_t t1 = 0;
    
    TaskExecute(task);
    t1 = time(NULL);
    TaskUpdateExecutionTime(task);

    if (TaskGetTimeToRun(task) != t1 + 2)
    {
        TaskDestroy(task);
        PrintResult("TestReschedule", 0);
        return (FAIL);
    }

    TaskDestroy(task);

    PrintResult("TestReschedule", 1);
    return (SUCCESS);
}

static int TestDeschedule(void)
{
    task_t *task = TaskCreate(1, ActionDeschedule, CleanupFunc, NULL, NULL);

    if (1 != TaskExecute(task))
    {
        TaskDestroy(task);
        PrintResult("TestDeschedule", 0);
        return (FAIL);
    }

    TaskDestroy(task);

    PrintResult("TestDeschedule", 1);
    return (SUCCESS);
}

static int TestUpdateTime(void)
{
    time_t after = 0;
    task_t *task = TaskCreate(10, ActionReschedule, CleanupFunc, NULL, NULL);

    time_t before = TaskGetTimeToRun(task);

    TaskUpdateExecutionTime(task);

    after = TaskGetTimeToRun(task);

    if (after < before)
    {
        TaskDestroy(task);
        PrintResult("TestUpdateTime", 0);
        return (FAIL);
    }

    TaskDestroy(task);

    PrintResult("TestUpdateTime", 1);
    return (SUCCESS);
}

static int TestUID(void)
{
    task_t *t1 = TaskCreate(1, ActionReschedule, CleanupFunc, NULL, NULL);
    task_t *t2 = TaskCreate(1, ActionReschedule, CleanupFunc, NULL, NULL);

    if (UIDIsSame(TaskGetUID(t1), TaskGetUID(t2)))
    {
        TaskDestroy(t1);
        TaskDestroy(t2);
        PrintResult("TestUID", 0);
        return (FAIL);
    }

    TaskDestroy(t1);
    TaskDestroy(t2);

    PrintResult("TestUID", 1);
    return (SUCCESS);
}

static int TestEdgeCases(void)
{
    task_t *task = TaskCreate(1, ActionFail, CleanupFunc, NULL, NULL);

    if (NULL == task)
    {
        PrintResult("TestEdgeCases", 1);
        return (SUCCESS);
    }

    if (-1 != TaskExecute(task))
    {
        TaskDestroy(task);
        PrintResult("TestEdgeCases", 0);
        return (FAIL);
    }

    TaskDestroy(task);

    PrintResult("TestEdgeCases", 1);
    return (SUCCESS);
}



