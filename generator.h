/*
 * generator.h
 *
 *  Created on: Mar 21, 2026
 *      Author: rthomlinson
 */

#ifndef GENERATOR_H_
#define GENERATOR_H_

#include "FreeRTOS.h"
#include "task_scheduler.h"
#include "timers.h"

void generator_timer_callback(TimerHandle_t timer);
void generator_task(void *params);

#endif /* GENERATOR_H_ */
