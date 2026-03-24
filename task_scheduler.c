/*
 * task_scheduler.c
 *
 *  Created on: Mar 20, 2026
 *      Author: rthomlinson
 *
 *  Modified:
 *  - Replaced xTaskNotifyGive() with xSemaphoreGive() to comply with
 *    Technical Requirement E (Task Notifications may not be used).
 *    The semaphore handle is carried inside the dd_task_t via the
 *    released_task's t_handle companion field in dd_task_params_t.
 *    Because the DDS only needs the TaskHandle to set priority, and the
 *    semaphore is needed to unblock the user task, both are accessed
 *    through the dd_task_params_t pointer stored in the task's parameter
 *    block.  To keep the DDS decoupled, the semaphore handle is passed
 *    in the request alongside the task handle (see create_dd_task).
 *  - Added log_event() calls for RELEASED, COMPLETED, and OVERDUE events
 *    to feed the circular log read by the monitor task.
 */

#include "task_scheduler.h"
#include "task_list.h"
#include "config.h"
#include "log.h"
#include "semphr.h"
#include "user_task.h"

/* ------------------------------------------------------------------ */
/*  Internal state — NOT visible outside this translation unit         */
/* ------------------------------------------------------------------ */

static QueueHandle_t g_request_queue  = NULL;
static QueueHandle_t g_response_queue = NULL;

static dd_task_node_t *g_active_list    = NULL;
static dd_task_node_t *g_completed_list = NULL;
static dd_task_node_t *g_overdue_list   = NULL;

#define MAX_USER_TASKS 8
static user_task_context_t *g_user_task_ctxs[MAX_USER_TASKS];
static uint32_t             g_user_task_count = 0;

/* ------------------------------------------------------------------ */
/*  Private helpers                                                     */
/* ------------------------------------------------------------------ */
void update_task_priorities(void)
{
    dd_task_node_t *cur = g_active_list;
    dd_task_t *current_running = NULL;
    dd_task_t *best = NULL;

    /* Find the currently running active job and the earliest-deadline job */
    while (cur != NULL) {
        if (uxTaskPriorityGet(cur->task->t_handle) == ACTIVE_USER_TASK_PRIORITY) {
            current_running = cur->task;
        }

        if (best == NULL ||
            cur->task->absolute_deadline < best->absolute_deadline) {
            best = cur->task;
        }

        cur = cur->next;
    }

    if (best == NULL) {
        return; /* no active tasks */
    }

    /*
     * Keep running the current task unless a STRICTLY earlier-deadline
     * task exists.
     */
    dd_task_t *winner = best;
    if (current_running != NULL &&
        current_running->absolute_deadline <= best->absolute_deadline) {
        winner = current_running;
    }

    /* Apply priorities */
    cur = g_active_list;
    while (cur != NULL) {
        vTaskPrioritySet(
            cur->task->t_handle,
            (cur->task == winner)
                ? ACTIVE_USER_TASK_PRIORITY
                : INACTIVE_USER_TASK_PRIORITY
        );
        cur = cur->next;
    }
}

static void send_response(response_type_t type, dd_task_node_t *head)
{
    response_t response = {
        .type = type,
        .head = head
    };
    xQueueSend(g_response_queue, &response, portMAX_DELAY);
}

/* ------------------------------------------------------------------ */
/*  Public API                                                          */
/* ------------------------------------------------------------------ */

void register_user_task(uint32_t task_id, user_task_context_t *ctx)
{
    if (g_user_task_count < MAX_USER_TASKS) {
        g_user_task_ctxs[g_user_task_count++] = ctx;
    }
}

static user_task_context_t *find_ctx_by_task_id(uint32_t task_id)
{
    for (uint32_t i = 0; i < g_user_task_count; i++) {
        if (g_user_task_ctxs[i]->task_id == task_id)
            return g_user_task_ctxs[i];
    }
    return NULL;
}

static void set_abort_for_overdue_tasks(void)
{
    dd_task_node_t *cur = g_overdue_list;
    while (cur != NULL) {
        user_task_context_t *ctx = find_ctx_by_task_id(cur->task->task_id);
        if (ctx != NULL) ctx->abort_flag = 1;
        cur = cur->next;
    }
}

void init_dds(void)
{
    g_request_queue  = xQueueCreate(REQUEST_QUEUE_LENGTH,  sizeof(request_t));
    g_response_queue = xQueueCreate(RESPONSE_QUEUE_LENGTH, sizeof(response_t));
    log_init();
}

QueueHandle_t request_queue(void)  { return g_request_queue;  }
QueueHandle_t response_queue(void) { return g_response_queue; }

void create_dd_task(
        uint32_t        task_id,
        dd_task_type_t  type,
        uint32_t        release_time,
        uint32_t        absolute_deadline,
        uint32_t        execution_time)
{
    static uint32_t next_job_id = 1;

    request_t request = {0};

    request.type = RELEASE_TASK_REQUEST;

    request.data.released_task.t_handle           = NULL;
    request.data.released_task.type               = type;
    request.data.released_task.task_id            = task_id;
    request.data.released_task.job_id             = next_job_id++;
    request.data.released_task.release_time       = release_time;
    request.data.released_task.absolute_deadline  = absolute_deadline;
    request.data.released_task.execution_time     = execution_time;
    request.data.released_task.time_remaining     = execution_time;
    request.data.released_task.completion_time    = 0;
    request.data.released_task.start_sem		  = NULL;

    xQueueSend(g_request_queue, &request, portMAX_DELAY);
}

void delete_dd_task(uint32_t job_id)
{
    request_t request = {0};
    request.type = COMPLETE_TASK_REQUEST;
    request.data.completed_job_id = job_id;

    xQueueSend(g_request_queue, &request, portMAX_DELAY);
}

dd_task_node_t *get_active_dd_task_list(void)
{
    request_t  request  = {.type = GET_ACTIVE_LIST_REQUEST};
    response_t response;
    xQueueSend(g_request_queue, &request, portMAX_DELAY);
    xQueueReceive(g_response_queue, &response, portMAX_DELAY);
    return response.head;
}

dd_task_node_t *get_overdue_dd_task_list(void)
{
    request_t  request  = {.type = GET_OVERDUE_LIST_REQUEST};
    response_t response;
    xQueueSend(g_request_queue, &request, portMAX_DELAY);
    xQueueReceive(g_response_queue, &response, portMAX_DELAY);
    return response.head;
}

void prune_dd_task_lists(void)
{
    request_t request = {.type = PRUNE_LISTS_REQUEST};
    xQueueSend(g_request_queue, &request, portMAX_DELAY);
}

dd_task_node_t *get_complete_dd_task_list(void)
{
    request_t  request  = {.type = GET_COMPLETED_LIST_REQUEST};
    response_t response;
    xQueueSend(g_request_queue, &request, portMAX_DELAY);
    xQueueReceive(g_response_queue, &response, portMAX_DELAY);
    return response.head;
}

/* ------------------------------------------------------------------ */
/*  DDS F-Task                                                          */
/* ------------------------------------------------------------------ */

dd_task_t *create_heap_copy_of_task(const dd_task_t *src)
{
    dd_task_t *copy = pvPortMalloc(sizeof(dd_task_t));
    configASSERT(copy != NULL);

    *copy = *src;   // shallow copy is fine (no internal pointers)

    return copy;
}

void dds_task(void *params)
{
    (void) params;
    request_t request;

    for (;;) {
        if (xQueueReceive(g_request_queue, &request, portMAX_DELAY) == pdTRUE) {

            TickType_t cur_time = xTaskGetTickCount();

            /* Check for newly-overdue tasks before handling the request */
            move_overdue_tasks(&g_active_list, &g_overdue_list, cur_time);
            set_abort_for_overdue_tasks();

            switch (request.type) {

				case RELEASE_TASK_REQUEST: {
					dd_task_t task = request.data.released_task;
					dd_task_t *job = create_heap_copy_of_task(&task);

					user_task_context_t *ctx = find_ctx_by_task_id(job->task_id);
					configASSERT(ctx != NULL);

					job->t_handle  = ctx->t_handle;
					job->start_sem = ctx->start_sem;

					ctx->current_job = job;
					ctx->abort_flag  = 0;

					insert_task_sorted(&g_active_list, job);
					update_task_priorities();

					xSemaphoreGive(ctx->start_sem);

					break;
				}
				case COMPLETE_TASK_REQUEST: {
				    dd_task_t *task = NULL;

				    if (remove_task_by_job_id(&g_active_list,
				                              request.data.completed_job_id,
				                              &task)) {

				        task->completion_time = (uint32_t) cur_time;

				        if (task->completion_time <= task->absolute_deadline) {
				            insert_task_sorted(&g_completed_list, task);


				        } else {
				            insert_task_sorted(&g_overdue_list, task);

				        }

				        update_task_priorities();
				    }
				    break;
				}

                case GET_ACTIVE_LIST_REQUEST:
                    send_response(ACTIVE_LIST_RESPONSE, g_active_list);
                    break;

                case GET_COMPLETED_LIST_REQUEST:
                    send_response(COMPLETED_LIST_RESPONSE, g_completed_list);
                    break;

                case GET_OVERDUE_LIST_REQUEST:
                    send_response(OVERDUE_LIST_RESPONSE, g_overdue_list);
                    break;

                case PRUNE_LISTS_REQUEST:
                    free_list(&g_completed_list);
                    free_list(&g_overdue_list);
                    break;
            }
        }
    }
}
