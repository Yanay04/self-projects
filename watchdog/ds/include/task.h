/*****************************
 * Written by: Yanay Shem Tov
 * 
 * Description: task module provides an abstraction for a scheduled task.
 * 
 *****************************/

#ifndef WD_TASK_H_
#define WD_TASK_H_

#include <stddef.h> /* size_t */
#include "uid.h" /* uid api for using */

typedef struct task task_t;

    /*
       Description: action func provided by user, used in task execute
       Complexity: O(t) time | O(s)
       t - time complexity of task's action
       s - space complexity of task's action
       Return: return function's exit status
       Args: param
    */
typedef int (*task_action_t) (void* params);

    /*
       Description: cleans the action's side effects
       Complexity: O(t) time | O(s)
       t - time complexity of task's action
       s - space complexity of task's action
       Args: paramers for the function.
    */
typedef void (*task_cleanup_t) (void* param);

    /*
       Description: Creates a new task.
       
       Return: reference to new task.
       Complexity: O(1) time | O(1) space

       Args: interval, action function , action parameters , cleanup function, cleanup parameters.
    */
task_t* TaskCreate(size_t interval, task_action_t action, task_cleanup_t cleanup, void* action_param, void* cleanup_param);

    /*
       Description: Destroy the task.
       
       Complexity: O(1) time | O(1) space
       Args: reference to task.
    */
void TaskDestroy(task_t* task);

    /*
       Description:
       Execute the function of the task.
        Return: -1 for fail, otherwise success.
       Complexity: O(t) time | O(s)
       t - time complexity of task's action
       s - space complexity of task's action
       Args: reference to task.
    */
int TaskExecute(task_t* task);

    /*
       Description: update the task time to run according to its interval.
       
       Complexity: O(1) time | O(1) space
       Args: reference to task , new interval
    */
void TaskUpdateExecutionTime(task_t* task);

    /*
       Description: Gets the time to run task.
       
       Return: time to run.
       Complexity: O(1) time | O(1) space
       Args: reference to task
    */
time_t TaskGetTimeToRun(const task_t* task);

    /*
       Description: Gets UID of task.
       
       Return: uid of the task.
       Complexity: O(1) time | O(1) space
       Args: reference to task.
    */
unique_id_t TaskGetUID(const task_t* task);

#endif /* WD_TASK_H_ */

