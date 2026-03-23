/*
 * generator.c
 *
 *  Created on: Mar 21, 2026
 *      Author: rthomlinson
 */

#include "FreeRTOS.h"
#include "task_scheduler.h"
#include "timers.h"
#include "generator.h"


void generator_timer_callback(TimerHandle_t timer) {
	TaskHandle_t generator_handle = (TaskHandle_t) pvTimerGetTimerID(timer);
	vTaskResume(generator_handle);
}

void generator_task(void *raw_params)
{
    generator_task_params_t *params = (generator_task_params_t *) raw_params;
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        TickType_t release_tick  = last_wake;
        TickType_t deadline_tick = release_tick + pdMS_TO_TICKS(params->period);

        create_dd_task(
            params->task_id,
            params->type,
            (uint32_t) release_tick,
            (uint32_t) deadline_tick,
            params->execution_time
        );

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(params->period));
    }
}
