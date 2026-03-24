/*
 * user_task.c
 *
 *  Created on: Mar 21, 2026
 *      Author: rthomlinson
 *
 *  Persistent user task implementation. Each user task is created once
 *  at startup and loops forever. The DDS dispatches jobs by writing a
 *  pointer to user_task_context_t.current_job and giving the semaphore.
 *  An abort flag checked each tick allows the DDS to stop overdue work.
 */

#include "user_task.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task_scheduler.h"
#include "types.h"

static void simulate_execution_time(uint32_t duration_ms,
                                    volatile uint32_t *abort_flag)
{
    TickType_t remaining = pdMS_TO_TICKS(duration_ms);

    while (remaining > 0) {
        if (*abort_flag) return;

        TickType_t start_tick = xTaskGetTickCount();

        while (xTaskGetTickCount() == start_tick) {
            __asm volatile ("nop");
        }

        remaining--;
    }
}

void user_task(void *raw_params)
{
    user_task_context_t *ctx = (user_task_context_t *)raw_params;

    for (;;) {
        xSemaphoreTake(ctx->start_sem, portMAX_DELAY);

        uint32_t job_id    = ctx->current_job->job_id;
        uint32_t exec_time = ctx->current_job->execution_time;

        simulate_execution_time(exec_time, &ctx->abort_flag);

        if (!ctx->abort_flag) {
            delete_dd_task(job_id);
        }
    }
}
