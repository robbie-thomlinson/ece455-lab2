/*
 * monitor.c
 *
 *  Created on: Mar 21, 2026
 *      Author: rthomlinson
 *
 */

#include <stdio.h>
#include "monitor.h"
#include "task_list.h"
#include "task_scheduler.h"
#include "config.h"
#include "types.h"
#include "log.h"

void monitor_task(void *params)
{
    (void) params;

    static uint32_t last_completed = 0;
    static uint32_t last_overdue   = 0;
    static uint32_t last_active    = 0;

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(MONITOR_PERIOD));

        dd_task_node_t *active    = get_active_dd_task_list();
        dd_task_node_t *completed = get_complete_dd_task_list();
        dd_task_node_t *overdue   = get_overdue_dd_task_list();

        uint32_t num_active    = length_of_list(active);
        uint32_t num_completed = length_of_list(completed);
        uint32_t num_overdue   = length_of_list(overdue);

        printf("\n--- Monitor [%u ms] ---\n",
               (unsigned) xTaskGetTickCount());

        printf("Active: %u  Completed: %u  Overdue: %u\n",
               (unsigned) num_active,
               (unsigned) num_completed,
               (unsigned) num_overdue);

        /* ---------------- NEW COMPLETED ---------------- */
        if (num_completed > last_completed) {
            uint32_t to_skip = num_completed - last_completed;

            dd_task_node_t *cur = completed;

            /* skip old ones */
            for (uint32_t i = 0; i < last_completed && cur != NULL; i++) {
                cur = cur->next;
            }

            printf("New COMPLETED:\n");
            while (cur != NULL) {
                dd_task_t *t = cur->task;

                printf("  T%u (job %u) rel=%u dl=%u comp=%u\n",
                       t->task_id,
                       t->job_id,
                       t->release_time,
                       t->absolute_deadline,
                       t->completion_time);

                cur = cur->next;
            }
        }

        /* ---------------- NEW OVERDUE ---------------- */
        if (num_overdue > last_overdue) {
            dd_task_node_t *cur = overdue;

            for (uint32_t i = 0; i < last_overdue && cur != NULL; i++) {
                cur = cur->next;
            }

            printf("New OVERDUE:\n");
            while (cur != NULL) {
                dd_task_t *t = cur->task;

                printf("  T%u (job %u) rel=%u dl=%u comp=%u\n",
                       t->task_id,
                       t->job_id,
                       t->release_time,
                       t->absolute_deadline,
                       t->completion_time);

                cur = cur->next;
            }
        }

        /* ---------------- ACTIVE SNAPSHOT (optional) ---------------- */
        if (num_active != last_active) {
            printf("Active jobs:\n");

            dd_task_node_t *cur = active;
            while (cur != NULL) {
                dd_task_t *t = cur->task;

                printf("  T%u (job %u) rel=%u dl=%u rem=%u\n",
                       t->task_id,
                       t->job_id,
                       t->release_time,
                       t->absolute_deadline,
                       t->time_remaining);

                cur = cur->next;
            }
        }

        /* update trackers */
        last_completed = num_completed;
        last_overdue   = num_overdue;
        last_active    = num_active;
    }
}
