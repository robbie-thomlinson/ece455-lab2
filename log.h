/*
 * log.h
 *
 * In-memory circular event log for the Deadline-Driven Scheduler.
 * Events are recorded with zero blocking overhead during runtime.
 * The monitor task dumps the log via printf -> ITM/SWO for report data.
 */

#ifndef LOG_H_
#define LOG_H_

#include <stdint.h>

#define LOG_BUFFER_SIZE 128   /* Must be a power of 2 */

typedef enum {
    LOG_TASK_RELEASED,
    LOG_TASK_COMPLETED,
    LOG_TASK_OVERDUE
} log_event_type_t;

typedef struct {
    log_event_type_t event;
    uint32_t         task_id;
    uint32_t         timestamp_ms;     /* xTaskGetTickCount() at event time  */
    uint32_t         absolute_deadline;
    uint32_t         release_time;     /* populated for COMPLETED / OVERDUE  */
    uint32_t         completion_time;  /* populated for COMPLETED / OVERDUE  */
} log_entry_t;

/* Initialise the log (call once before the scheduler starts). */
void log_init(void);

/* Record a single event. Safe to call from any task context. */
void log_event(log_event_type_t event,
               uint32_t task_id,
               uint32_t timestamp_ms,
               uint32_t absolute_deadline,
               uint32_t release_time,
               uint32_t completion_time);

/*
 * Dump all unread entries to the ITM console via printf.
 * Call from the monitor task only. Returns the number of entries printed.
 */
uint32_t log_dump(void);

/* Return total number of entries recorded since init (wraps at UINT32_MAX). */
uint32_t log_total_count(void);

#endif /* LOG_H_ */
