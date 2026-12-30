/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description:
 * Simulates and tests a real-time alarm system
 * using a scheduler.
 ***********************************************/

#include <assert.h> /* assert */
#include <stddef.h> /* size_t */
#include <stdio.h>  /* printf */
#include <time.h>   /* time_t */

#include "scheduler.h" /* Scheduler API */

#define SUCCESS (0)
#define FAIL (1)

#define TRUE (1)
#define FALSE (0)

#define SMOKE_INTERVAL (1)
#define EMERGENCY_INTERVAL (10)
#define TEST_INTERVAL (1)

#define TEST_DURATION (12)

#define GREEN ("\033[0;32m")
#define RED ("\033[0;31m")
#define RESET ("\033[0m")

/***************** Types **********************/

typedef enum
{
    ALARM_NONE = 0,
    ALARM_SMOKE,
    ALARM_BUTTON
} alarm_source_t;

typedef enum
{
    SENSOR_SMOKE_1 = 0,
    SENSOR_SMOKE_2,
    SENSOR_EMERGENCY
} sensor_type_t;

typedef struct sensor
{
    sensor_type_t type;
    int is_active;
    int is_triggered;
} sensor_t;

typedef struct alarm_system alarm_system_t;

typedef struct
{
    alarm_system_t* system;
    sensor_t* sensor;
} sensor_handler_param_t;

struct alarm_system
{
    sensor_t smoke1;
    sensor_t smoke2;
    sensor_t emergency;

    sensor_handler_param_t smoke1_param;
    sensor_handler_param_t smoke2_param;
    sensor_handler_param_t emergency_param;

    scheduler_t* scheduler;
    time_t timer;

    int is_alarm_active;
    alarm_source_t alarm_source;
};

typedef struct general_test
{
    alarm_system_t* system;

    size_t elapsed_seconds;
    size_t tests_passed;
    size_t tests_failed;
} general_test_t;

/***************** Helpers ********************/

static int AlarmSystemInit(alarm_system_t* system);
static void AlarmSystemDestroy(alarm_system_t* system);
static int AlarmSystemStart(alarm_system_t* system);

static int IsSensorTriggered(sensor_t* sensor);
static int HandleSmoke(void* param);
static int HandleEmergency(void* param);

static void ActivateAlarm(alarm_system_t* system, alarm_source_t source);
static void DeactivateAlarm(alarm_system_t* system);

static int InitializeTest(alarm_system_t* system, general_test_t* test);
static int GeneralTestTask(void* param);

static void TriggerSensor(sensor_t* sensor, const char* sensor_name);
static void CheckAlarm(general_test_t* test, alarm_source_t expected_source, const char* test_name);

static void PrintSummary(const general_test_t* test);
static void CleanUp(void* param);

/***************** Main ***********************/

int main(void)
{
    alarm_system_t system = {0};
    general_test_t test = {0};

    if (SUCCESS != AlarmSystemInit(&system))
    {
        return (FAIL);
    }

    if (SUCCESS != InitializeTest(&system, &test))
    {
        AlarmSystemDestroy(&system);

        return (FAIL);
    }

    printf("\n");
    printf("============================================\n");
    printf("      Real-Time Alarm System Test\n");
    printf("============================================\n\n");

    SchedulerRun(system.scheduler);

    PrintSummary(&test);

    AlarmSystemDestroy(&system);

    if (0 != test.tests_failed)
    {
        return (FAIL);
    }

    return (SUCCESS);
}

/***************** Initialization *************/

static int AlarmSystemInit(alarm_system_t* system)
{
    assert(NULL != system);

    system->smoke1.type = SENSOR_SMOKE_1;
    system->smoke1.is_active = FALSE;
    system->smoke1.is_triggered = FALSE;

    system->smoke2.type = SENSOR_SMOKE_2;
    system->smoke2.is_active = FALSE;
    system->smoke2.is_triggered = FALSE;

    system->emergency.type = SENSOR_EMERGENCY;
    system->emergency.is_active = FALSE;
    system->emergency.is_triggered = FALSE;

    system->smoke1_param.sensor = &system->smoke1;
    system->smoke1_param.system = system;

    system->smoke2_param.sensor = &system->smoke2;
    system->smoke2_param.system = system;

    system->emergency_param.sensor = &system->emergency;
    system->emergency_param.system = system;

    system->is_alarm_active = FALSE;
    system->alarm_source = ALARM_NONE;

    system->scheduler = SchedulerCreate();
    if (NULL == system->scheduler)
    {
        return (FAIL);
    }

    return (SUCCESS);
}

void AlarmSystemDestroy(alarm_system_t* system)
{
    if (NULL == system)
    {
        return;
    }

    SchedulerDestroy(system->scheduler);
    system->scheduler = NULL;
}

static int AlarmSystemStart(alarm_system_t* system)
{
    unique_id_t uid = {0};

    uid = SchedulerAddTask(system->scheduler, SMOKE_INTERVAL, HandleSmoke, CleanUp, &system->smoke1_param, NULL);

    if (TRUE == UIDIsSame(global_UID_Bad, uid))
    {
        return (FAIL);
    }

    uid = SchedulerAddTask(system->scheduler, SMOKE_INTERVAL, HandleSmoke, CleanUp, &system->smoke2_param, NULL);

    if (TRUE == UIDIsSame(global_UID_Bad, uid))
    {
        return (FAIL);
    }

    uid = SchedulerAddTask(system->scheduler, EMERGENCY_INTERVAL, HandleEmergency, CleanUp, &system->emergency_param, NULL);

    if (TRUE == UIDIsSame(global_UID_Bad, uid))
    {
        return (FAIL);
    }

    return (SUCCESS);
}

static int InitializeTest(alarm_system_t* system, general_test_t* test)
{
    unique_id_t uid = {0};

    if (NULL == system || NULL == test)
    {
        return (FAIL);
    }

    system->smoke1.is_active = TRUE;
    system->smoke2.is_active = TRUE;
    system->emergency.is_active = TRUE;

    test->system = system;

    if (SUCCESS != AlarmSystemStart(system))
    {
        return (FAIL);
    }

    uid = SchedulerAddTask(system->scheduler, TEST_INTERVAL, GeneralTestTask, CleanUp, test, NULL);

    if (TRUE == UIDIsSame(global_UID_Bad, uid))
    {
        return (FAIL);
    }

    return (SUCCESS);
}

/***************** Sensor Handling ************/

static int IsSensorTriggered(sensor_t* sensor)
{
    assert(NULL != sensor);

    if (FALSE == sensor->is_active || FALSE == sensor->is_triggered)
    {
        return (FALSE);
    }

    return (TRUE);
}

static int HandleSmoke(void* param)
{
    sensor_handler_param_t* handler_param = NULL;

    handler_param = (sensor_handler_param_t*)param;

    if (TRUE == IsSensorTriggered(handler_param->sensor))
    {
        ActivateAlarm(handler_param->system, ALARM_SMOKE);
    }

    return (ACTION_REPEAT);
}

static int HandleEmergency(void* param)
{
    sensor_handler_param_t* handler_param = NULL;

    handler_param = (sensor_handler_param_t*)param;

    if (TRUE == IsSensorTriggered(handler_param->sensor))
    {
        ActivateAlarm(handler_param->system, ALARM_BUTTON);
    }

    return (ACTION_REPEAT);
}

static void ActivateAlarm(alarm_system_t* system, alarm_source_t source)
{
    if (TRUE == system->is_alarm_active)
    {
        return;
    }

    system->is_alarm_active = TRUE;
    system->alarm_source = source;
}

static void DeactivateAlarm(alarm_system_t* system)
{
    if (FALSE == system->is_alarm_active)
    {
        return;
    }

    system->is_alarm_active = FALSE;
    system->alarm_source = ALARM_NONE;
}

/***************** General Test ***************/

static int GeneralTestTask(void* param)
{
    general_test_t* test = NULL;
    alarm_system_t* system = NULL;

    test = (general_test_t*)param;
    system = test->system;

    ++test->elapsed_seconds;

    if (1 == test->elapsed_seconds)
    {
        TriggerSensor(&system->smoke1, "Smoke sensor 1");
    }
    else if (3 == test->elapsed_seconds)
    {
        CheckAlarm(test, ALARM_SMOKE, "Smoke sensor 1");

        system->smoke1.is_triggered = FALSE;
        DeactivateAlarm(system);
    }
    else if (4 == test->elapsed_seconds)
    {
        TriggerSensor(&system->smoke2, "Smoke sensor 2");
    }
    else if (6 == test->elapsed_seconds)
    {
        CheckAlarm(test, ALARM_SMOKE, "Smoke sensor 2");

        system->smoke2.is_triggered = FALSE;
        DeactivateAlarm(system);
    }
    else if (7 == test->elapsed_seconds)
    {
        TriggerSensor(&system->emergency, "Emergency button");
    }
    else if (11 == test->elapsed_seconds)
    {
        CheckAlarm(test, ALARM_BUTTON, "Emergency button");

        system->emergency.is_triggered = FALSE;
        DeactivateAlarm(system);
    }

    if (TEST_DURATION <= test->elapsed_seconds)
    {
        SchedulerStop(system->scheduler);

        return (ACTION_NOT_REPEAT);
    }

    return (ACTION_REPEAT);
}

static void TriggerSensor(sensor_t* sensor, const char* sensor_name)
{
    if (NULL == sensor)
    {
        return;
    }

    sensor->is_triggered = TRUE;

    printf("[TRIGGER] %s\n", sensor_name);
}

static void CheckAlarm(general_test_t* test, alarm_source_t expected_source, const char* test_name)
{
    alarm_system_t* system = NULL;

    system = test->system;

    if (TRUE == system->is_alarm_active && expected_source == system->alarm_source)
    {
        ++test->tests_passed;

        printf("[%s] %sPASS%s\n\n", test_name, GREEN, RESET);
    }
    else
    {
        ++test->tests_failed;

        printf("[%s] %sFAIL%s\n\n", test_name, RED, RESET);
    }
}

/***************** Printing *******************/

static void PrintSummary(const general_test_t* test)
{
    size_t total_tests = 0;

    if (NULL == test)
    {
        return;
    }

    total_tests = test->tests_passed + test->tests_failed;

    printf("\n");
    printf("============================================\n");
    printf("              Test Summary\n");
    printf("============================================\n");
    printf("Test duration:   %lu seconds\n", (unsigned long)test->elapsed_seconds);

    printf("Total tests:     %lu\n", (unsigned long)total_tests);

    printf("Passed:          %s%lu%s\n", GREEN, (unsigned long)test->tests_passed, RESET);

    printf("Failed:          %s%lu%s\n", RED, (unsigned long)test->tests_failed, RESET);

    printf("============================================\n\n");
}

/***************** Helpers ********************/

static void CleanUp(void* param)
{
    (void)param;
}