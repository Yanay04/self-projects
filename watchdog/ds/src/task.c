/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <time.h> /* time stumpe */
#include <assert.h> /* assertion checking */
#include <stdlib.h> /* size_t, memory allocation */
#include "task.h" /* Header File */
#include "uid.h" /* uid API for using in task struct */

struct task
{
	time_t time_to_run;
	unique_id_t uid;
	size_t interval;
	task_action_t action;
	task_cleanup_t cleanup;
	void* action_param;
	void* cleanup_param;
};

task_t* TaskCreate(size_t interval, task_action_t action, task_cleanup_t cleanup, void* action_param, void* cleanup_param)
{
	task_t* task = NULL;

	assert(NULL != action);
	assert(NULL != cleanup);
	assert(0 < interval);

	task = (task_t*)malloc(sizeof(*task));
	if (NULL == task)
	{
		return (NULL);
	}

	task->uid = UIDCreate();
	if (UIDIsSame(global_UID_Bad, task->uid))
	{	
		free(task);
		task = NULL;

		return (NULL);
	}

	task->time_to_run = time(NULL);
	if ((time_t) - 1 == task->time_to_run)
	{
		free(task);
		task = NULL;
		return (NULL);
	}

	task->time_to_run += interval;
	task->interval = interval;
	task->action = action;
	task->cleanup = cleanup;
	task->action_param = action_param;
	task->cleanup_param = cleanup_param;

	return (task);
}

void TaskDestroy(task_t* task)
{
	assert(NULL != task);

	task->cleanup(task->cleanup_param);
	free(task);
	task = NULL;
}

int TaskExecute(task_t* task)
{
	assert(NULL != task);
	assert(NULL != task->action);

	return (task->action(task->action_param));
}

void TaskUpdateExecutionTime(task_t* task)
{
	time_t current = 0;

	assert(NULL != task);

	current = time(NULL);
	if ((time_t) - 1 != current) 
	{
		task->time_to_run = current + task->interval;
	}
}

time_t TaskGetTimeToRun(const task_t* task)
{
	assert(NULL != task);

	return (task->time_to_run);
}

unique_id_t TaskGetUID(const task_t* task)
{
	assert(NULL != task);

	return (task->uid);
}
