/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <stdio.h> /* printf */

#include "scheduler.h" /* scheduler API */
#include "uid.h"       /* UID API */

#define SUCCESS 0
#define FAIL 1

typedef struct stop_action_param
{
    scheduler_t* scheduler;
    int* counter;
    int stop_after;
} stop_action_param_t;

typedef struct demo_param
{
    const char* message;
    int counter;
    int max_runs;
} demo_param_t;

typedef struct self_remove_param
{
    scheduler_t* scheduler;
    unique_id_t uid;
    int* counter;
    int remove_status;
} self_remove_param_t;

typedef struct add_while_running_param
{
    scheduler_t* scheduler;
    int* counter;
    int* cleanup_counter;
} add_while_running_param_t;

typedef struct count_stop_param
{
    scheduler_t* scheduler;
    int* counter;
    int stop_after;
} count_stop_param_t;

typedef struct remove_other_param
{
    scheduler_t* scheduler;
    unique_id_t uid_to_remove;
    int* action_counter;
} remove_other_param_t;

typedef struct clear_while_running_param
{
    scheduler_t* scheduler;
    int* action_counter;
} clear_while_running_param_t;

typedef struct add_short_task_param
{
    scheduler_t* scheduler;
    int* repeat_counter;
    int* short_counter;
    int* cleanup_counter;
} add_short_task_param_t;

/***************** Helpers ********************/

static void PrintResult(const char* test_name, int condition);

static int ActionDone(void* param);
static int ActionFail(void* param);
static int ActionRepeatAndStop(void* param);
static int DemoPrintRepeat(void* param);
static int DemoStop(void* param);
static void CleanupIncrement(void* param);
static void CleanupNoOp(void* param);
static int ActionSelfRemove(void* param);

/**************** Test Functions **************/

static int TestCreateDestroy(void);
static int TestAddTask(void);
static int TestRemoveTask(void);
static int TestRunSingleTask(void);
static int TestRunFailedTask(void);
static int TestRunRepeatAndStop(void);
static int TestClear(void);
static int TestSchedulerRealTiming(void);
static int TestSelfRemoveTask(void);

static int TestAddWhileRunningStress(void);
static int ActionAddMoreTasks(void* param);
static int ActionCountAndStop(void* param);

static int TestRemoveOtherTaskWhileRunning(void);
static int ActionRemoveOtherTask(void* param);
static int ActionShouldNotRun(void* param);

static int TestStopDoesNotRunRemainingReadyTasks(void);
static int ActionStopNow(void* param);

static int TestClearWhileRunningStress(void);
static int ActionClearWhileRunning(void* param);
static int ActionMustNotRun(void* param);

static int TestAddedTaskRunsBeforeRepeatingTask(void);
static int ActionAddShortTaskThenRepeat(void* param);
static int ActionShortTaskStop(void* param);

int main(void)
{
    int status = 0;

    status += TestCreateDestroy();
    status += TestAddTask();
    status += TestRemoveTask();
    status += TestRunSingleTask();
    status += TestRunFailedTask();
    status += TestRunRepeatAndStop();
    status += TestClear();
    status += TestSelfRemoveTask();
    status += TestAddWhileRunningStress();
    status += TestRemoveOtherTaskWhileRunning();
    status += TestStopDoesNotRunRemainingReadyTasks();
    status += TestClearWhileRunningStress();
    status += TestAddedTaskRunsBeforeRepeatingTask();
    status += TestSchedulerRealTiming();

    if (0 == status)
    {
        printf("\n\033[1;32mALL TESTS PASSED\033[0m\n\n");
    }
    else
    {
        printf("\n\033[1;31m%d TESTS FAILED\033[0m\n\n", status);
    }

    return (status);
}

/***************** Helpers ********************/

static void PrintResult(const char* test_name, int condition)
{
    if (condition)
    {
        printf("\033[1;32m[PASS]\033[0m %s\n", test_name);
    }
    else
    {
        printf("\033[1;31m[FAIL]\033[0m %s\n", test_name);
    }
}

static int ActionDone(void* param)
{
    ++(*(int*) param);

    return (ACTION_NOT_REPEAT);
}

static int ActionFail(void* param)
{
    ++(*(int*) param);

    return (ACTION_NOT_REPEAT);
}

static int ActionRepeatAndStop(void* param)
{
    stop_action_param_t* stop_param = (stop_action_param_t*) param;

    ++(*(stop_param->counter));

    if (*(stop_param->counter) == stop_param->stop_after)
    {
        SchedulerStop(stop_param->scheduler);
    }

    return (ACTION_REPEAT);
}

static int DemoPrintRepeat(void* param)
{
    demo_param_t* demo = (demo_param_t*) param;

    printf("%s\n", demo->message);

    ++demo->counter;

    if (demo->counter >= demo->max_runs)
    {
        return (ACTION_NOT_REPEAT);
    }

    return (ACTION_REPEAT);
}

static int DemoStop(void* param)
{
    scheduler_t* scheduler = (scheduler_t*) param;

    printf("closing scheduler!\n");

    SchedulerStop(scheduler);

    return (ACTION_NOT_REPEAT);
}

static void CleanupIncrement(void* param)
{
    ++(*(int*) param);
}

static void CleanupNoOp(void* param)
{
    (void) param;
}

static int ActionSelfRemove(void* param)
{
    self_remove_param_t* self_param = (self_remove_param_t*) param;

    ++(*(self_param->counter));

    self_param->remove_status = SchedulerRemoveTask(self_param->scheduler, self_param->uid);

    return (ACTION_REPEAT);
}

/**************** Test Functions **************/

static int TestCreateDestroy(void)
{
    scheduler_t* scheduler = NULL;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("SchedulerCreate / SchedulerDestroy", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);

    PrintResult("SchedulerCreate / SchedulerDestroy", 1);

    return (SUCCESS);
}

static int TestAddTask(void)
{
    scheduler_t* scheduler = NULL;
    unique_id_t uid;
    int action_counter = 0;
    int cleanup_counter = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("SchedulerAddTask", 0);

        return (FAIL);
    }

    uid = SchedulerAddTask(scheduler, 1, ActionDone, CleanupIncrement, &action_counter,
                           &cleanup_counter);

    if (UIDIsSame(uid, global_UID_Bad) || 1 != SchedulerSize(scheduler) ||
        0 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerAddTask", 0);

        return (FAIL);
    }

    uid = SchedulerAddTask(scheduler, 2, ActionFail, CleanupIncrement, &action_counter,
                           &cleanup_counter);

    if (UIDIsSame(uid, global_UID_Bad) || 2 != SchedulerSize(scheduler) ||
        0 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerAddTask", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("SchedulerAddTask", 1);

    return (SUCCESS);
}

static int TestRemoveTask(void)
{
    scheduler_t* scheduler = NULL;
    unique_id_t uid;
    unique_id_t uid2;
    int action_counter = 0;
    int cleanup_counter = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("SchedulerRemoveTask", 0);

        return (FAIL);
    }

    uid = SchedulerAddTask(scheduler, 1, ActionDone, CleanupIncrement,
                           &action_counter, &cleanup_counter);

    uid2 = SchedulerAddTask(scheduler, 1, ActionFail, CleanupIncrement,
                            &action_counter, &cleanup_counter);

    if (UIDIsSame(uid, global_UID_Bad) ||
        UIDIsSame(uid2, global_UID_Bad))
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerRemoveTask", 0);

        return (FAIL);
    }

    if (0 != SchedulerRemoveTask(scheduler, uid) ||
        0 != action_counter ||
        1 != cleanup_counter ||
        1 != SchedulerSize(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerRemoveTask", 0);

        return (FAIL);
    }

    if (0 != SchedulerRemoveTask(scheduler, uid2) || 0 != action_counter || 
     2 != cleanup_counter ||  1 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerRemoveTask", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("SchedulerRemoveTask", 1);

    return (SUCCESS);
}
static int TestRunSingleTask(void)
{
    scheduler_t* scheduler = NULL;
    int action_counter = 0;
    int cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("SchedulerRun Single Task", 0);

        return (FAIL);
    }

    SchedulerAddTask(scheduler, 1, ActionDone, CleanupIncrement, &action_counter, &cleanup_counter);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_SUCCESS != status || 1 != action_counter || 1 != cleanup_counter ||
        1 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerRun Single Task", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("SchedulerRun Single Task", 1);

    return (SUCCESS);
}

static int TestRunFailedTask(void)
{
    scheduler_t* scheduler = NULL;
    int action_counter = 0;
    int cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("SchedulerRun Failed Task", 0);

        return (FAIL);
    }

    SchedulerAddTask(scheduler, 1, ActionFail, CleanupIncrement, &action_counter, &cleanup_counter);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_SUCCESS != status || 1 != action_counter || 1 != cleanup_counter ||
        1 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerRun Failed Task", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("SchedulerRun Failed Task", 1);

    return (SUCCESS);
}

static int TestRunRepeatAndStop(void)
{
    scheduler_t* scheduler = NULL;
    stop_action_param_t stop_param;
    int action_counter = 0;
    int cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();
    if (NULL == scheduler)
    {
        PrintResult("SchedulerRun Repeat And Stop", 0);

        return (FAIL);
    }

    stop_param.scheduler = scheduler;
    stop_param.counter = &action_counter;
    stop_param.stop_after = 3;

    SchedulerAddTask(scheduler, 1, ActionRepeatAndStop, CleanupIncrement, &stop_param,
                     &cleanup_counter);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_STOP != status || 3 != action_counter)
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerRun Repeat And Stop", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("SchedulerRun Repeat And Stop", 1);

    return (SUCCESS);
}

static int TestClear(void)
{
    scheduler_t* scheduler = NULL;
    int action_counter = 0;
    int cleanup_counter = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("SchedulerClear", 0);

        return (FAIL);
        
    }
    SchedulerAddTask(scheduler, 1, ActionDone, CleanupIncrement, &action_counter, &cleanup_counter);
    SchedulerAddTask(scheduler, 1, ActionFail, CleanupIncrement, &action_counter, &cleanup_counter);
    SchedulerClear(scheduler);

    if (0 != action_counter || 2 != cleanup_counter || 1 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("SchedulerClear", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);

    PrintResult("SchedulerClear", 1);

    return (SUCCESS);
}

static int TestSchedulerRealTiming(void)
{
    scheduler_t* scheduler = NULL;
    demo_param_t first = {"first", 0, 4};
    demo_param_t second = {"second", 0, 3};
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("Scheduler Real Timing Demo", 0);

        return (FAIL);
    }

    printf("\nScheduler demo started\n");
    printf("first prints every 1 second, 3 times\n");
    printf("second prints every 2 seconds, 3 times\n");
    printf("closing scheduler prints after 7 seconds and stops the scheduler\n\n");

    SchedulerAddTask(scheduler, 1, DemoPrintRepeat, CleanupNoOp, &first, NULL);
    SchedulerAddTask(scheduler, 2, DemoPrintRepeat, CleanupNoOp, &second, NULL);
    SchedulerAddTask(scheduler, 7, DemoStop, CleanupNoOp, scheduler, NULL);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_STOP != status || 4 != first.counter || 3 != second.counter)
    {
        SchedulerDestroy(scheduler);
        PrintResult("Scheduler Real Timing Demo", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("Scheduler Real Timing Demo", 1);

    return (SUCCESS);
}

static int TestSelfRemoveTask(void)
{
    scheduler_t* scheduler = NULL;
    self_remove_param_t self_param;
    unique_id_t uid;
    int action_counter = 0;
    int cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("Scheduler Self Remove Task", 0);

        return (FAIL);
    }

    self_param.scheduler = scheduler;
    self_param.uid = global_UID_Bad;
    self_param.counter = &action_counter;
    self_param.remove_status = FAIL;

    uid = SchedulerAddTask(scheduler, 1, ActionSelfRemove, CleanupIncrement, &self_param,
                           &cleanup_counter);

    if (UIDIsSame(uid, global_UID_Bad))
    {
        SchedulerDestroy(scheduler);
        PrintResult("Scheduler Self Remove Task", 0);

        return (FAIL);
    }

    self_param.uid = uid;
    status = SchedulerRun(scheduler);

    if (SCHEDULER_SUCCESS != status || 0 != self_param.remove_status || 1 != action_counter ||
        1 != cleanup_counter || 1 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("Scheduler Self Remove Task", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("Scheduler Self Remove Task", 1);

    return (SUCCESS);
}

/****************************************************/
static int ActionCountAndStop(void* param)
{
    count_stop_param_t* stop_param = (count_stop_param_t*) param;

    ++(*(stop_param->counter));

    if (*(stop_param->counter) >= stop_param->stop_after)
    {
        SchedulerStop(stop_param->scheduler);
    }

    return (ACTION_NOT_REPEAT);
}

static int ActionAddMoreTasks(void* param)
{
    add_while_running_param_t* add_param = (add_while_running_param_t*) param;
    count_stop_param_t* stop_param = NULL;
    unique_id_t uid;
    static count_stop_param_t stop_params[20];
    static int index = 0;

    stop_param = &stop_params[index];

    stop_param->scheduler = add_param->scheduler;
    stop_param->counter = add_param->counter;
    stop_param->stop_after = 10;

    uid = SchedulerAddTask(add_param->scheduler, 1, ActionCountAndStop, CleanupIncrement,
                           stop_param, add_param->cleanup_counter);

    ++index;

    if (UIDIsSame(uid, global_UID_Bad))
    {
        return (ACTION_NOT_REPEAT);
    }

    if (index >= 10)
    {
        return (ACTION_NOT_REPEAT);
    }

    return (ACTION_REPEAT);
}

static int TestAddWhileRunningStress(void)
{
    scheduler_t* scheduler = NULL;
    add_while_running_param_t add_param;
    int action_counter = 0;
    int cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("Scheduler Add While Running Stress", 0);

        return (FAIL);
    }

    add_param.scheduler = scheduler;
    add_param.counter = &action_counter;
    add_param.cleanup_counter = &cleanup_counter;

    SchedulerAddTask(scheduler, 1, ActionAddMoreTasks, CleanupIncrement, &add_param,
                     &cleanup_counter);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_STOP != status || action_counter < 10 || cleanup_counter < 10)
    {
        SchedulerDestroy(scheduler);
        PrintResult("Scheduler Add While Running Stress", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("Scheduler Add While Running Stress", 1);

    return (SUCCESS);
}

/*******************************************************/

static int ActionShouldNotRun(void* param)
{
    ++(*(int*) param);

    return (ACTION_NOT_REPEAT);
}

static int ActionRemoveOtherTask(void* param)
{
    remove_other_param_t* remove_param = (remove_other_param_t*) param;

    ++(*(remove_param->action_counter));

    SchedulerRemoveTask(remove_param->scheduler, remove_param->uid_to_remove);

    return (ACTION_NOT_REPEAT);
}

static int TestRemoveOtherTaskWhileRunning(void)
{
    scheduler_t* scheduler = NULL;
    remove_other_param_t remove_param;
    unique_id_t victim_uid;
    int remover_counter = 0;
    int victim_counter = 0;
    int victim_cleanup_counter = 0;
    int remover_cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("Scheduler Remove Other While Running", 0);

        return (FAIL);
    }

    victim_uid = SchedulerAddTask(scheduler, 2, ActionShouldNotRun, CleanupIncrement,
                                  &victim_counter, &victim_cleanup_counter);

    remove_param.scheduler = scheduler;
    remove_param.uid_to_remove = victim_uid;
    remove_param.action_counter = &remover_counter;

    SchedulerAddTask(scheduler, 1, ActionRemoveOtherTask, CleanupIncrement, &remove_param,
                     &remover_cleanup_counter);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_SUCCESS != status || 1 != remover_counter || 0 != victim_counter ||
        1 != victim_cleanup_counter || 1 != remover_cleanup_counter ||
        1 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("Scheduler Remove Other While Running", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("Scheduler Remove Other While Running", 1);

    return (SUCCESS);
}

/***************************************************/

static int ActionStopNow(void* param)
{
    SchedulerStop((scheduler_t*) param);

    return (ACTION_NOT_REPEAT);
}

static int TestStopDoesNotRunRemainingReadyTasks(void)
{
    scheduler_t* scheduler = NULL;
    int action_counter = 0;
    int cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("Scheduler Stop Does Not Run Ready Tasks", 0);

        return (FAIL);
    }

    SchedulerAddTask(scheduler, 1, ActionStopNow, CleanupNoOp, scheduler, NULL);
    SchedulerAddTask(scheduler, 1, ActionDone, CleanupIncrement, &action_counter, &cleanup_counter);
    SchedulerAddTask(scheduler, 1, ActionDone, CleanupIncrement, &action_counter, &cleanup_counter);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_STOP != status || 0 != action_counter)
    {
        SchedulerDestroy(scheduler);
        PrintResult("Scheduler Stop Does Not Run Ready Tasks", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("Scheduler Stop Does Not Run Ready Tasks", 1);

    return (SUCCESS);
}

/***************************************************/

static int ActionMustNotRun(void* param)
{
    ++(*(int*) param);

    return (ACTION_NOT_REPEAT);
}

static int ActionClearWhileRunning(void* param)
{
    clear_while_running_param_t* clear_param = NULL;

    clear_param = (clear_while_running_param_t*) param;

    ++(*(clear_param->action_counter));

    SchedulerClear(clear_param->scheduler);

    return (ACTION_REPEAT);
}

static int TestClearWhileRunningStress(void)
{
    scheduler_t* scheduler = NULL;
    clear_while_running_param_t clear_param;
    int clear_action_counter = 0;
    int must_not_run_counter = 0;
    int clear_cleanup_counter = 0;
    int future_cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("Scheduler Clear While Running Stress", 0);

        return (FAIL);
    }

    clear_param.scheduler = scheduler;
    clear_param.action_counter = &clear_action_counter;

    SchedulerAddTask(scheduler, 1, ActionClearWhileRunning, CleanupIncrement, &clear_param,
                     &clear_cleanup_counter);

    SchedulerAddTask(scheduler, 2, ActionMustNotRun, CleanupIncrement, &must_not_run_counter,
                     &future_cleanup_counter);

    SchedulerAddTask(scheduler, 3, ActionMustNotRun, CleanupIncrement, &must_not_run_counter,
                     &future_cleanup_counter);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_SUCCESS != status || 1 != clear_action_counter || 0 != must_not_run_counter ||
        1 != clear_cleanup_counter || 2 != future_cleanup_counter ||
        1 != SchedulerIsEmpty(scheduler))
    {
        SchedulerDestroy(scheduler);
        PrintResult("Scheduler Clear While Running Stress", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("Scheduler Clear While Running Stress", 1);

    return (SUCCESS);
}

/***************************************************/

static int ActionShortTaskStop(void* param)
{
    add_short_task_param_t* add_param = NULL;

    add_param = (add_short_task_param_t*) param;

    ++(*(add_param->short_counter));

    SchedulerStop(add_param->scheduler);

    return (ACTION_NOT_REPEAT);
}

static int ActionAddShortTaskThenRepeat(void* param)
{
    add_short_task_param_t* add_param = NULL;

    add_param = (add_short_task_param_t*) param;

    ++(*(add_param->repeat_counter));

    if (1 == *(add_param->repeat_counter))
    {
        SchedulerAddTask(add_param->scheduler, 1, ActionShortTaskStop, CleanupIncrement, add_param,
                         add_param->cleanup_counter);
    }

    return (ACTION_REPEAT);
}

static int TestAddedTaskRunsBeforeRepeatingTask(void)
{
    scheduler_t* scheduler = NULL;
    add_short_task_param_t add_param;
    int repeat_counter = 0;
    int short_counter = 0;
    int cleanup_counter = 0;
    int status = 0;

    scheduler = SchedulerCreate();

    if (NULL == scheduler)
    {
        PrintResult("Scheduler Added Task Runs Before Repeating Task", 0);

        return (FAIL);
    }

    add_param.scheduler = scheduler;
    add_param.repeat_counter = &repeat_counter;
    add_param.short_counter = &short_counter;
    add_param.cleanup_counter = &cleanup_counter;

    SchedulerAddTask(scheduler, 3, ActionAddShortTaskThenRepeat, CleanupIncrement, &add_param,
                     &cleanup_counter);

    status = SchedulerRun(scheduler);

    if (SCHEDULER_STOP != status || 1 != repeat_counter || 1 != short_counter ||
        1 != cleanup_counter)
    {
        SchedulerDestroy(scheduler);
        PrintResult("Scheduler Added Task Runs Before Repeating Task", 0);

        return (FAIL);
    }

    SchedulerDestroy(scheduler);
    PrintResult("Scheduler Added Task Runs Before Repeating Task", 1);

    return (SUCCESS);
}



