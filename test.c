///*
// * test.c
// *
// *  Created on: Mar 20, 2026
// *      Author: rthomlinson
// */
//
//#include <stdio.h>
//
//#include "task_list.h"
//#include "FreeRTOS.h"
//
//
//dd_task_t make_task(uint32_t id, uint32_t deadline) {
//	dd_task_t task = {0};
//	task.task_id = id;
//	task.absolute_deadline = deadline;
//	return task;
//}
//
//void assert_list_order(dd_task_node_t *head, uint32_t* task_ids, uint32_t length) {
//	uint32_t i = 0;
//	dd_task_node_t *cur = head;
//
//	while (cur != NULL && i < length) {
//		configASSERT(cur->task.task_id == task_ids[i]);
//		cur = cur->next;
//		i++;
//	}
//
//	configASSERT(i == length);
//	configASSERT(cur == NULL);
//}
//
//void test_single() {
//	dd_task_node_t *head = NULL;
//
//	dd_task_t t = make_task(1, 25);
//	insert_task_sorted(&head, &t);
//
//	configASSERT(head != NULL);
//	configASSERT(head->task.task_id == 1);
//	configASSERT(head->task.absolute_deadline == 25);
//	configASSERT(head->next == NULL);
//
//	free_list(&head);
//	printf("PASSED: Single list test.\n");
//}
//
//void test_multiple() {
//	dd_task_node_t* head = NULL;
//
//	dd_task_t t1 = make_task(1, 30);
//	dd_task_t t2 = make_task(2, 10);
//	dd_task_t t3 = make_task(3, 20);
//
//	insert_task_sorted(&head, &t1);
//	insert_task_sorted(&head, &t2);
//	insert_task_sorted(&head, &t3);
//
//	uint32_t expected_ids[] = {2, 3, 1};
//	assert_list_order(head, expected_ids, 3);
//
//	free_list(&head);
//	printf("PASSED: Multiple sorted insertions into list\n");
//}
//
//void test_list() {
//	test_single();
//	test_multiple();
//}
//
