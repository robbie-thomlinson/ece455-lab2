/*
 * task_scheduler.h
 *
 *  Created on: Mar 20, 2026
 *      Author: rthomlinson
 *
 *  Modified: Added register_user_task_sem() to support the semaphore-based
 *  unblock mechanism that replaces task notifications.
 */

#ifndef TASK_SCHEDULER_H_
#define TASK_SCHEDULER_H_

#include "types.h"
#include "queue.h"
#include "semphr.h"

/*
 * Call once per user task (before vTaskStartScheduler) to register the
 * binary semaphore that the DDS will give when that task's DD-Task is released.
 */
void register_user_task_sem(uint32_t task_id, SemaphoreHandle_t sem);

void init_dds(void);
void dds_task(void *params);

void create_dd_task(
        uint32_t        task_id,
        dd_task_type_t  type,
        uint32_t        release_time,
        uint32_t        absolute_deadline,
        uint32_t        execution_time);

void delete_dd_task(uint32_t task_id);

dd_task_node_t *get_active_dd_task_list(void);
dd_task_node_t *get_complete_dd_task_list(void);
dd_task_node_t *get_overdue_dd_task_list(void);
void prune_dd_task_lists(void);

QueueHandle_t request_queue(void);
QueueHandle_t response_queue(void);

#endif /* TASK_SCHEDULER_H_ */
