/*
 * list.h
 *
 *  Created on: Mar 20, 2026
 *      Author: rthomlinson
 */

#ifndef TASK_LIST_H_
#define TASK_LIST_H_

#include "types.h"

void insert_task_sorted(dd_task_node_t **head, dd_task_t *task);
int remove_task_by_job_id(dd_task_node_t **head, uint32_t job_id, dd_task_t **removed_task_out);
uint32_t length_of_list(dd_task_node_t *head);
void move_overdue_tasks(dd_task_node_t **active, dd_task_node_t **overdue, TickType_t cur_time);
void free_list(dd_task_node_t **head);

#endif /* TASK_LIST_H_ */
