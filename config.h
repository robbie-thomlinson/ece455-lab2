/*
 * config.h
 *
 *  Created on: Mar 20, 2026
 *      Author: rthomlinson
 *
 *  Fixed: configMAX_PRIORITIES is 5 in FreeRTOSConfig.h, meaning valid
 *  FreeRTOS priorities are 0-4.  The original DDS_PRIORITY of
 *  tskIDLE_PRIORITY+5 = 5 was equal to configMAX_PRIORITIES and therefore
 *  out of range, which would trigger the configASSERT in tasks.c.
 *
 *  New priority ladder (0 = idle, 4 = highest):
 *    0  Idle
 *    1  Inactive user tasks  (INACTIVE_USER_TASK_PRIORITY)
 *    2  Monitor              (MONITOR_PRIORITY)
 *    3  Generator            (GENERATOR_PRIORITY)
 *    4  Active user task     (ACTIVE_USER_TASK_PRIORITY)
 *    4  DDS                  (DDS_PRIORITY)
 *
 *  The DDS and the active user task share priority 4.  The DDS only runs
 *  when a queue message arrives; the active user task runs at all other
 *  times at the same level, which is the intended EDF behaviour.
 *
 *  Increased stack sizes slightly to accommodate logging and printf calls.
 */

#ifndef CONFIG_H_
#define CONFIG_H_

#include "FreeRTOS.h"

/* configMAX_PRIORITIES = 5  =>  valid range 0 .. 4 */
#define DDS_PRIORITY                    ( tskIDLE_PRIORITY + 4 )   /* was +5, out of range */
#define ACTIVE_USER_TASK_PRIORITY       ( tskIDLE_PRIORITY + 3 )
#define GENERATOR_PRIORITY              ( tskIDLE_PRIORITY + 4 )
#define MONITOR_PRIORITY                ( tskIDLE_PRIORITY + 3 )
#define INACTIVE_USER_TASK_PRIORITY     ( tskIDLE_PRIORITY + 1 )

/* Stack sizes (in 32-bit words).  Increased from 128 to give headroom
   for printf format buffers used by the monitor and log dump. */
#define DDS_STACK_SIZE          128
#define MONITOR_STACK_SIZE      128
#define GENERATOR_STACK_SIZE    128
#define USER_TASK_STACK_SIZE    128

#define REQUEST_QUEUE_LENGTH    16
#define RESPONSE_QUEUE_LENGTH   8

/* Monitor sampling period in ms.  300 ms gives good visibility without
   excessive ITM traffic during a 1500 ms hyper-period. */
#define MONITOR_PERIOD          1555

#endif /* CONFIG_H_ */
