#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "../drivers/lis3dsh.h"
#include "mode.h"

// stack sizes in words so multiply by 4 for bytes
#define SENSOR_STACK 256
#define FILTER_STACK 256
#define SHELL_STACK  512
#define HEART_STACK  128

typedef struct
{
    accel_mg raw;      // straight from the chip
    accel_mg filtered; // after smoothing
} accel_sample;

typedef struct
{
    volatile uint32_t drdy_timeouts; // times the sensor went quiet for 50 ms
    volatile uint32_t raw_dropped;   // readings lost because the queue was full
    volatile uint32_t filter_cycles; // CPU cycles for one filter step
} app_stats;

extern app_stats g_stats;
extern QueueHandle_t q_latest;         // always holds the newest sample
extern SemaphoreHandle_t g_uart_mutex; // whoever holds it may print
extern TaskHandle_t g_sensor_task, g_filter_task, g_shell_task, g_heart_task;
extern volatile bool g_heartbeat_on;   // true while the blue blink should be lit

// these three live in the main file
extern volatile bool s_button_event;
void button_poll();
void show_tilt(const accel_mg *mg, tilt_mode mode);

int _write(int fd, char *buf, int len); // lives in the uart2 driver

void app_tasks_create(void);    // call before the scheduler starts
void shell_wake_from_isr(void); // call from the UART receive interrupts
