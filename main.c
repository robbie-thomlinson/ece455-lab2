/*
 * main.c  (Test Bench #1 configuration)
 *
 *  Modified:
 *  1. Fixed duplicate task_id: dd_task_params[2] was task_id=2, now task_id=3.
 *  2. Each dd_task_params entry now holds a binary semaphore (start_sem).
 *     The semaphore is created in create_user_tasks() and registered with
 *     the DDS via register_user_task_sem() so the DDS can unblock user tasks
 *     without using task notifications (Technical Requirement E).
 *  3. Added #include "semphr.h".
 */

/* Standard includes */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "stm32f4_discovery.h"

/* Kernel includes */
#include "stm32f4xx.h"
#include "../FreeRTOS_Source/include/FreeRTOS.h"
#include "../FreeRTOS_Source/include/queue.h"
#include "../FreeRTOS_Source/include/semphr.h"
#include "../FreeRTOS_Source/include/task.h"
#include "../FreeRTOS_Source/include/timers.h"

#include "types.h"
#include "test.h"
#include "config.h"
#include "task_list.h"
#include "task_scheduler.h"
#include "generator.h"
#include "monitor.h"
#include "user_task.h"

/*-----------------------------------------------------------*/

static void prvSetupHardware(void);

/*-----------------------------------------------------------*/

TaskHandle_t dds_task_handle      = NULL;
TaskHandle_t monitor_task_handle  = NULL;
TaskHandle_t generator_handles[3] = {0};
static user_task_context_t user_task_contexts[3];

// Test bench 1
dd_task_params_t dd_task_params[3] = {
    { .task_id = 1, .execution_time =  95 },
    { .task_id = 2, .execution_time = 150 },
    { .task_id = 3, .execution_time = 250 }
};

uint32_t user_task_periods[3] = { 500, 500, 750 };

// Test bench 2
//dd_task_params_t dd_task_params[3] = {
//    { .task_id = 1, .execution_time =  95 },
//    { .task_id = 2, .execution_time = 150 },
//    { .task_id = 3, .execution_time = 250 }
//};
//
//uint32_t user_task_periods[3] = { 250, 500, 750 };


// Test bench 3
//dd_task_params_t dd_task_params[3] = {
//    { .task_id = 1, .execution_time =  100 },
//    { .task_id = 2, .execution_time = 200 },
//    { .task_id = 3, .execution_time = 200 }
//};
//
//uint32_t user_task_periods[3] = { 500, 500, 500 };

generator_task_params_t generator_task_params[3];
TimerHandle_t           generator_timers[3] = {0};

void init(void);

int main(void)
{
    /* Uncomment to run list unit tests before starting the scheduler: */
    /* prvSetupHardware(); */
    /* test_list(); */

    init();
    vTaskStartScheduler();

    for (;;);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Task / timer creation helpers                                       */
/* ------------------------------------------------------------------ */

void create_user_tasks(void)
{
    for (int i = 0; i < 3; i++) {
        user_task_contexts[i].task_id     = (uint32_t)(i + 1);
        user_task_contexts[i].start_sem   = xSemaphoreCreateBinary();
        user_task_contexts[i].current_job = NULL;
        user_task_contexts[i].abort_flag  = 0;

        char name[16];
        snprintf(name, sizeof(name), "usr-%d", i + 1);

        xTaskCreate(user_task, name, USER_TASK_STACK_SIZE,
                    &user_task_contexts[i], INACTIVE_USER_TASK_PRIORITY,
                    &user_task_contexts[i].t_handle);

        register_user_task((uint32_t)(i + 1), &user_task_contexts[i]);
    }
}

void create_generator_tasks(void)
{
    for (int i = 0; i < 3; i++) {
        generator_task_params[i].task_id          = (uint32_t)(i + 1);
        generator_task_params[i].period           = user_task_periods[i];
        generator_task_params[i].execution_time   = dd_task_params[i].execution_time;
        generator_task_params[i].type             = DD_PERIODIC;

        char task_name[16];
        snprintf(task_name, sizeof(task_name), "gen-%d", i + 1);

        xTaskCreate(generator_task, task_name, GENERATOR_STACK_SIZE,
                    &generator_task_params[i], GENERATOR_PRIORITY,
                    &generator_handles[i]);
    }
}

void create_system_tasks(void)
{
    xTaskCreate(dds_task, "dds", DDS_STACK_SIZE, NULL,
                DDS_PRIORITY, &dds_task_handle);

    xTaskCreate(monitor_task, "monitor", MONITOR_STACK_SIZE, NULL,
                MONITOR_PRIORITY, &monitor_task_handle);
}

void init(void)
{
    init_dds();

    create_system_tasks();
    create_user_tasks();
    create_generator_tasks();
}

/*-----------------------------------------------------------*/
/*  FreeRTOS hook functions                                   */
/*-----------------------------------------------------------*/

void vApplicationMallocFailedHook(void)
{
    for (;;);
}

void vApplicationStackOverflowHook(xTaskHandle pxTask, signed char *pcTaskName)
{
    (void) pcTaskName;
    (void) pxTask;
    for (;;);
}

void vApplicationIdleHook(void)
{
    volatile size_t xFreeStackSpace = xPortGetFreeHeapSize();
    (void) xFreeStackSpace;
}

static void prvSetupHardware(void)
{
    NVIC_SetPriorityGrouping(0);
}
