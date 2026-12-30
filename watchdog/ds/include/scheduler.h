/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: scheduler API. used to schedule tasks by its time priority.
 * 
 *****************************/

#ifndef WD_SCHEDULER_H_
#define WD_SCHEDULER_H_

#include <stddef.h> /* size_t */

#include "uid.h" /* UID API */

/* return status for shcedular*/
enum scheduler_status
{
SCHEDULER_SUCCESS = 0,
SCHEDULER_STOP = 1,
SCHEDULER_FAIL = -1
};

/* return status of actione done in the scheduler */
enum action_status
{
   ACTION_REPEAT = 0,
   ACTION_NOT_REPEAT = 1
};

typedef struct scheduler scheduler_t;

/*
   Description:
   action function given by user.

   Return: 0 on repeat schedueling, non-zero for non repeat. 
   Complexity: O(t) time | O(s) space
   t - time of the given action.
   s - space of the given action.
   Args: params
*/
typedef int (*action_func_t)(void* params);

/*
   Description:
   function that intended to be implemented by the user to clean task action resources.

   Return: 0 on success, non-zero on fail
   Complexity: O(t) time | O(s)  space
   t - time of the given cleanup action.
   s - space of the given cleanup action.
   Args: params
*/
typedef void (*clean_up_func_t)(void* params);

/*
   Description:
   creates a scheduler.

   Return: reference to the new scheduler, NULL if it fails.
   Complexity:  O(1) time | O(1) space
*/
scheduler_t* SchedulerCreate(void);

/*
    Description:
    destroy the scheduler
    Complexity: O(n) time | O(1) space
    n - number of tasks
    Args: scheduler to destroy
    Special Cases: can not be executed while scheduler in running.
*/
void SchedulerDestroy(scheduler_t* scheduler);

/*
   Description:
   create a new task and add it to the scheduler.
   Return: uid of the new task, if task creation has failed - it will return bad uid.
   Complexity: O(n) time | O(1) space
   n - number of tasks in the scheduler.
   Args:
   scheduler- to add task
   interval - relative time from run, and repeats.
   action - function to execute
   params - params for function
*/
unique_id_t SchedulerAddTask(scheduler_t* scheduler, size_t interval, action_func_t action,
                            clean_up_func_t clean, void* action_param, void* clean_up_params);

/*
   Description:
   remove task by its uid.
   Return: 0 if removed successflly ,non zero if fail - no task found.
   Complexity: O(n) time | O(1) space
   n - number of tasks
   Args: scheduler and uid.
*/
int SchedulerRemoveTask(scheduler_t* scheduler, unique_id_t uid);

/*
   Description:
   running the scheduler.

   Return: SCHEDULER SUCCESS = 0
           SCHEDULER STOP = 1
           SCHEDULER FAIL = -1
   Complexity: O(n * t) time | O(s) space
   n - number of tasks
   t - time complexity of the task
   s - space complexity of the task

   Args: scheduler reference
   Special Cases: can not be executed while scheduler in running.
*/
int SchedulerRun(scheduler_t* scheduler);

/*
   Description:
   stops current execution of tasks.

   Complexity: O(1) time | O(1) space

   Args: scheduler reference
*/
void SchedulerStop(scheduler_t* scheduler);

/*
   Description:
   return the number of tasks in scheduler.

   Return: number of tasks.
   Complexity: O(n) time | O(1) space
   n - number of tasks
   Args: reference to scheduler.
*/
size_t SchedulerSize(const scheduler_t* scheduler);

/*
   Description:
   checks if your scheduler is empty.

   Return: 1 for empty, 0 otherwise
   Complexity: O(1) time | O(1) space
   Args: reference to scheduler
*/
int SchedulerIsEmpty(const scheduler_t* scheduler);

/*
   Description:
   removes all tasks in scheduler.

   Return:
   Complexity: O(n) time | O(1) space
   n - number of tasks

   Args: scheduler reference
*/
void SchedulerClear(scheduler_t* scheduler);

#endif /* WD_SCHEDULER_H_ */

