/*
 * log.c
 *
 * Circular in-memory event log. Writing is a simple array store + index bump,
 * so it adds negligible overhead to the DDS task. The monitor task drains the
 * log periodically and prints formatted lines via printf -> ITM/SWO.
 *
 * Thread-safety note: log_event() is called only from dds_task (single writer).
 * log_dump() is called only from monitor_task (single reader). Because the STM32
 * Cortex-M4 performs 32-bit aligned stores atomically, and the two index
 * variables are only mutated by their respective owners, no mutex is required.
 */

#include <stdio.h>
#include "log.h"

/* ------------------------------------------------------------------ */
/*  Internal state                                                      */
/* ------------------------------------------------------------------ */

static log_entry_t  g_log[LOG_BUFFER_SIZE];
static volatile uint32_t g_write_idx = 0;   /* next slot to write  */
static          uint32_t g_read_idx  = 0;   /* next slot to read   */
static volatile uint32_t g_total     = 0;   /* lifetime event count */

/* ------------------------------------------------------------------ */
/*  Public API                                                          */
/* ------------------------------------------------------------------ */

void log_init(void)
{
    g_write_idx = 0;
    g_read_idx  = 0;
    g_total     = 0;
}

void log_event(log_event_type_t event,
               uint32_t task_id,
               uint32_t timestamp_ms,
               uint32_t absolute_deadline,
               uint32_t release_time,
               uint32_t completion_time)
{
    uint32_t idx = g_write_idx & (LOG_BUFFER_SIZE - 1);

    g_log[idx].event             = event;
    g_log[idx].task_id           = task_id;
    g_log[idx].timestamp_ms      = timestamp_ms;
    g_log[idx].absolute_deadline = absolute_deadline;
    g_log[idx].release_time      = release_time;
    g_log[idx].completion_time   = completion_time;

    g_write_idx++;
    g_total++;
}

uint32_t log_dump(void)
{
    uint32_t printed = 0;

    while (g_read_idx != g_write_idx)
    {
        uint32_t idx = g_read_idx & (LOG_BUFFER_SIZE - 1);
        log_entry_t *e = &g_log[idx];

        const char *event_str;
        switch (e->event)
        {
            case LOG_TASK_RELEASED:  event_str = "RELEASED";  break;
            case LOG_TASK_COMPLETED: event_str = "COMPLETED"; break;
            case LOG_TASK_OVERDUE:   event_str = "OVERDUE";   break;
            default:                 event_str = "UNKNOWN";   break;
        }

        /*
         * Format: [<time_ms>] T<id> <EVENT>  dl=<deadline>  rel=<release>  comp=<completion>
         * Completion / release fields are 0 for RELEASED events (not yet known).
         *
         * This single printf call gives you every row you need for Table 4.
         */
        printf("[%u] T%u %s  dl=%u  rel=%u  comp=%u\n",
               (unsigned) e->timestamp_ms,
               (unsigned) e->task_id,
               event_str,
               (unsigned) e->absolute_deadline,
               (unsigned) e->release_time,
               (unsigned) e->completion_time);

        g_read_idx++;
        printed++;
    }

    return printed;
}

uint32_t log_total_count(void)
{
    return g_total;
}
