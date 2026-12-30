/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <assert.h> /* assertion checking*/
#include <unistd.h> /*sleep function */
#include <stdlib.h> /* size_t*/
#include <time.h> /* time_t */

#include "scheduler.h" /* Header File*/
#include "priority_queue.h" /* priority queue API */
#include "task.h" /* task API */

#define SUCCESS 0
#define FAIL 1

enum bool_status
{
   FALSE = 0,
   TRUE = 1
};

struct scheduler
{
    priority_queue_t* priority_queue;
    task_t* current_running_task;
    int to_remove;
    int is_running;
};

static int CompareTasks(const void* data1, const void* data2, void* param)
{
    const task_t* task1 = data1;
    const task_t* task2 = data2;
    double diff = difftime(TaskGetTimeToRun(task1), TaskGetTimeToRun(task2));

    (void) param;

    if (0 < diff)
    {
        return (1);
    }

    if (0 > diff)
    {
        return (-1);
    }

    return (0);
}

static int IsMatchUid(const void* data, const void* param)
{
    const task_t* task = data;
    const unique_id_t* uid = param;

    return (UIDIsSame(*uid,TaskGetUID(task)));
}

static int ReschedualTask(scheduler_t* scheduler, task_t* task)
{
    assert(NULL != scheduler);
    assert(NULL != scheduler->priority_queue);
    assert(NULL != task);

    TaskUpdateExecutionTime(task);

    return (PriorityQueueEnqueue(scheduler->priority_queue, task));
}

scheduler_t* SchedulerCreate(void)
{
    scheduler_t* scheduler = (scheduler_t*)malloc(sizeof(*scheduler));
    if (NULL == scheduler)
    {
        return (NULL);
    }

    scheduler->priority_queue = PriorityQueueCreate(CompareTasks, NULL);
    if (NULL == scheduler->priority_queue) 
    {
        free(scheduler);
        scheduler = NULL;

        return (NULL);
    }

    scheduler->current_running_task = NULL;
    scheduler->is_running = FALSE;
    scheduler->to_remove = FALSE;
    
    return (scheduler);
}

void SchedulerDestroy(scheduler_t* scheduler)
{
    assert(NULL != scheduler);
    assert(NULL == scheduler->current_running_task);

    SchedulerClear(scheduler);
    PriorityQueueDestroy(scheduler->priority_queue);
    scheduler->priority_queue = NULL;

    free(scheduler);
    scheduler = NULL;
}

unique_id_t SchedulerAddTask(scheduler_t* scheduler, size_t interval, action_func_t action,clean_up_func_t clean, void* action_param, void* clean_up_params)
{
    task_t* task = NULL;

    assert(NULL != scheduler);
    assert(NULL != scheduler->priority_queue);
    assert(NULL != action);
    assert(NULL != clean);
    assert(0 < interval);

    task = TaskCreate(interval, action, clean, action_param, clean_up_params);
    if(NULL == task)
    {
        return (global_UID_Bad);
    }

    if (SUCCESS != PriorityQueueEnqueue(scheduler->priority_queue, task)) 
    {
        TaskDestroy(task);
        task = NULL;
        return (global_UID_Bad);
    }

    return (TaskGetUID(task));
}
                            
int SchedulerRemoveTask(scheduler_t* scheduler, unique_id_t uid)
{
    task_t* task = NULL;

    assert(NULL != scheduler);
    assert(NULL != scheduler->priority_queue);
    assert(FALSE == UIDIsSame(global_UID_Bad, uid));

    if (NULL != scheduler->current_running_task && UIDIsSame(TaskGetUID(scheduler->current_running_task), uid))
    {
        scheduler->to_remove = TRUE;

        return (SUCCESS);
    }

    task = (task_t*)PriorityQueueErase(scheduler->priority_queue, IsMatchUid, &uid);
    if (NULL == task)
    {
        return (FAIL);
    }

    TaskDestroy(task);
    task = NULL;

    return (SUCCESS);
}

int SchedulerRun(scheduler_t* scheduler)
{
    task_t* current_task = NULL;
    time_t current_time = 0;
    time_t sleep_time = 0;
    int status = 0;

    assert(NULL != scheduler);
    assert(NULL != scheduler->priority_queue);
    assert(FALSE == scheduler->is_running);

    scheduler->is_running = TRUE;

    while (TRUE == scheduler->is_running && FALSE == SchedulerIsEmpty(scheduler)) 
    {
        current_task = (task_t*)PriorityQueuePeek(scheduler->priority_queue);
        scheduler->current_running_task = current_task;

        current_time = time(NULL);
        if( (time_t) - 1 == current_time) 
        {
            scheduler->current_running_task = NULL;
            scheduler->is_running = FALSE;
            return (SCHEDULER_FAIL);
        }

        sleep_time = difftime(TaskGetTimeToRun(current_task) ,current_time);
        if (0 < sleep_time) 
        {
            while (SUCCESS != (sleep(sleep_time)));
        }
        
        PriorityQueueDequeue(scheduler->priority_queue);

        status = TaskExecute(current_task);

        if (TRUE == scheduler->to_remove || ACTION_REPEAT != status) 
        {
            scheduler->to_remove = FALSE;
            TaskDestroy(current_task);
            current_task = NULL;
        }
        else
        {
            if (SUCCESS != ReschedualTask(scheduler, current_task)) 
            {
                TaskDestroy(current_task);
                scheduler->is_running = FALSE;

                return (SCHEDULER_FAIL);
            }
        }

         scheduler->current_running_task = NULL; 
    }

    current_task = NULL;

    if (FALSE == scheduler->is_running) 
    {
        scheduler->to_remove = FALSE;
        scheduler->current_running_task = NULL;

        return (SCHEDULER_STOP);
    }

    scheduler->is_running = FALSE;
    scheduler->to_remove = FALSE;
    scheduler->current_running_task = NULL;

    return (SCHEDULER_SUCCESS);
}

void SchedulerStop(scheduler_t* scheduler)
{
    assert(NULL != scheduler);

    scheduler->is_running = FALSE;
}

size_t SchedulerSize(const scheduler_t* scheduler)
{
    assert(NULL != scheduler);
    assert(NULL != scheduler->priority_queue);

    if (((NULL != scheduler->current_running_task) && (TRUE == scheduler->is_running)) && (FALSE == scheduler->to_remove)) 
    {
        return (PriorityQueueSize(scheduler->priority_queue) + 1);
    }

    return (PriorityQueueSize(scheduler->priority_queue));
}

int SchedulerIsEmpty(const scheduler_t* scheduler)
{
    assert(NULL != scheduler);

    if ((NULL != scheduler->current_running_task && TRUE == scheduler->is_running) && (FALSE == scheduler->to_remove))
    {
        return (FALSE);
    }

    return (PriorityQueueIsEmpty(scheduler->priority_queue));
}

void SchedulerClear(scheduler_t* scheduler)
{
    task_t* task = NULL;

    assert(NULL != scheduler);
    assert(NULL != scheduler->priority_queue);
    
    if (NULL != scheduler->current_running_task) 
    {
        scheduler->to_remove = TRUE;
    }
    while (0 == PriorityQueueIsEmpty(scheduler->priority_queue))
    {
        task =(task_t*)PriorityQueuePeek(scheduler->priority_queue);
        PriorityQueueDequeue(scheduler->priority_queue);

        TaskDestroy(task);
    }
    task = NULL;
}
