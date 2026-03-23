/*
 * list.c
 *
 *  Created on: Mar 20, 2026
 *      Author: rthomlinson
 */


#include <stdlib.h>
#include "task_list.h"

void insert_task_sorted(dd_task_node_t **head, dd_task_t *task) {
    dd_task_node_t *node = (dd_task_node_t *) pvPortMalloc(sizeof(dd_task_node_t));
    configASSERT(node != NULL);

    node->task = task;
    node->next = NULL;

    if (*head == NULL || task->absolute_deadline < (*head)->task->absolute_deadline) {
        node->next = *head;
        *head = node;
        return;
    }

    dd_task_node_t *cur = *head;
    while (cur->next != NULL &&
           cur->next->task->absolute_deadline <= task->absolute_deadline) {
        cur = cur->next;
    }

    node->next = cur->next;
    cur->next = node;
}

int remove_task_by_job_id(dd_task_node_t **head, uint32_t job_id, dd_task_t **removed_task_out) {
    dd_task_node_t *prev = NULL;
    dd_task_node_t *cur = *head;

    while (cur != NULL) {
        if (cur->task->job_id == job_id) {
            if (removed_task_out != NULL) {
                *removed_task_out = cur->task;
            }

            if (prev == NULL) {
                *head = cur->next;
            } else {
                prev->next = cur->next;
            }

            vPortFree(cur);
            return 1;
        }

        prev = cur;
        cur = cur->next;
    }

    return 0;
}

uint32_t length_of_list(dd_task_node_t *head) {
    uint32_t length = 0;
    while (head != NULL) {
        length++;
        head = head->next;
    }
    return length;
}

void move_overdue_tasks(dd_task_node_t **active, dd_task_node_t **overdue, TickType_t cur_time) {
    dd_task_node_t *prev = NULL;
    dd_task_node_t *cur = *active;

    while (cur != NULL) {
        if (cur->task->absolute_deadline < (uint32_t) cur_time) {
            dd_task_node_t *to_move = cur;

            if (prev == NULL) {
                *active = cur->next;
                cur = *active;
            } else {
                prev->next = cur->next;
                cur = prev->next;
            }

            if (to_move->task->t_handle != NULL) {
                vTaskDelete(to_move->task->t_handle);
                to_move->task->t_handle = NULL;
            }
            if (to_move->task->start_sem != NULL) {
                vSemaphoreDelete(to_move->task->start_sem);
                to_move->task->start_sem = NULL;
            }

            insert_task_sorted(overdue, to_move->task);
            vPortFree(to_move);
        } else {
            prev = cur;
            cur = cur->next;
        }
    }
}

void free_list(dd_task_node_t **head) {
    dd_task_node_t *cur = *head;
    while (cur != NULL) {
        dd_task_node_t *next = cur->next;

        if (cur->task != NULL) {
            if (cur->task->start_sem != NULL) {
                vSemaphoreDelete(cur->task->start_sem);
            }
            vPortFree(cur->task);
        }

        vPortFree(cur);
        cur = next;
    }
    *head = NULL;
}
