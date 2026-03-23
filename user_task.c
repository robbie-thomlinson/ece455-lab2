/*
 * user_task.c
 *
 *  Created on: Mar 21, 2026
 *      Author: rthomlinson
 *
 *  Modified: Replaced ulTaskNotifyTake() with xSemaphoreTake() on the
 *  per-task binary semaphore stored in dd_task_params_t.start_sem.
 *  This satisfies Technical Requirement E (Task Notifications may not
 *  be used).
 *
 *  The user task now blocks on its semaphore at the top of every loop
 *  iteration.  The DDS gives the semaphore (via xSemaphoreGive) when
 *  the corresponding DD-Task is added to the active list.
 */

#include "user_task.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task_scheduler.h"

static void simulate_execution_time(uint32_t duration_ms)
{
    TickType_t remaining = pdMS_TO_TICKS(duration_ms);

    while (remaining > 0) {
        TickType_t start_tick = xTaskGetTickCount();

        while (xTaskGetTickCount() == start_tick) {
            __asm volatile ("nop");
        }

        remaining--;
    }
}

void user_task(void *raw_params)
{
    dd_task_t *job = (dd_task_t *) raw_params;

    xSemaphoreTake(job->start_sem, portMAX_DELAY);

    simulate_execution_time(job->execution_time);

    delete_dd_task(job->job_id);

    vSemaphoreDelete(job->start_sem);
    job->start_sem = NULL;
    vTaskDelete(NULL);
}
