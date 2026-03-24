/*
 * types.h
 *
 *  Created on: Mar 20, 2026
 *      Author: rthomlinson
 *
 *  Modified: Added SemaphoreHandle_t to dd_task_params_t to replace the
 *  task-notification "start gate" with a binary semaphore, satisfying
 *  Technical Requirement E (Task Notifications may not be used).
 */

#ifndef TYPES_H_
#define TYPES_H_

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

typedef enum {
    DD_PERIODIC,
    DD_APERIODIC
} dd_task_type_t;

typedef struct {
    TaskHandle_t      t_handle;            /* RTOS handle for this specific job instance */
    SemaphoreHandle_t start_sem;           /* semaphore for this specific job instance */

    uint32_t          job_id;              /* unique per released instance */
    uint32_t          task_id;             /* periodic task type: 1, 2, 3 */
    dd_task_type_t    type;

    uint32_t          release_time;        /* scheduled release time */
    uint32_t          absolute_deadline;
    uint32_t          completion_time;

    uint32_t          execution_time;      /* total required execution time */
    uint32_t          time_remaining;      /* remaining execution time */
} dd_task_t;

typedef struct dd_task_node {
    dd_task_t              *task;          /* pointer to heap-allocated job */
    struct dd_task_node    *next;
} dd_task_node_t;

typedef enum {
    RELEASE_TASK_REQUEST,
    COMPLETE_TASK_REQUEST,
    GET_ACTIVE_LIST_REQUEST,
    GET_COMPLETED_LIST_REQUEST,
    GET_OVERDUE_LIST_REQUEST,
    PRUNE_LISTS_REQUEST
} request_type_t;

typedef enum {
    OVERDUE_LIST_RESPONSE,
    ACTIVE_LIST_RESPONSE,
    COMPLETED_LIST_RESPONSE
} response_type_t;

typedef struct {
    request_type_t type;
    union {
        dd_task_t released_task;           /* release payload copied into DDS */
        uint32_t  completed_job_id;        /* identify completed job by job_id */
    } data;
} request_t;

typedef struct {
    response_type_t  type;
    dd_task_node_t  *head;
} response_t;

typedef struct {
    uint32_t        task_id;
    uint32_t        period;
    uint32_t        execution_time;
    dd_task_type_t  type;
} generator_task_params_t;

/*
 * Optional: only keep this if you still want a static table of periodic-task
 * templates in main.c. This is no longer "one RTOS task per user task".
 */
typedef struct {
    uint32_t task_id;
    uint32_t execution_time;
} dd_task_params_t;

typedef struct {
    uint32_t            task_id;
    SemaphoreHandle_t   start_sem;
    TaskHandle_t        t_handle;
    volatile dd_task_t *current_job;
    volatile uint32_t   abort_flag;
} user_task_context_t;

#endif /* TYPES_H_ */
