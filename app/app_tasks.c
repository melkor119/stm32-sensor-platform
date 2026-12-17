#include "app_tasks.h"

#include <stdio.h>

#include "register.h"
#include "shell.h"
#include "../drivers/uart_rx.h"

#define FILTER_ALPHA 0.2f  // smaller is smoother but slower
#define MG_PER_COUNT 0.06f // chip setting for the 2 g range

app_stats g_stats;
QueueHandle_t q_latest;
SemaphoreHandle_t g_uart_mutex;
TaskHandle_t g_sensor_task, g_filter_task, g_shell_task, g_heart_task;
volatile bool g_heartbeat_on;

static QueueHandle_t q_raw; // sensor task to filter task

// turn on the CPU cycle counter
static void cycles_init(void)
{
    *(volatile uint32_t *)0xE000EDFC |= BIT(24);
    *(volatile uint32_t *)0xE0001004 = 0;
    *(volatile uint32_t *)0xE0001000 |= BIT(0);
}

static inline uint32_t cycles(void)
{
    return *(volatile uint32_t *)0xE0001004;
}

// the accelerometer has a new reading so wake the sensor task
void EXTI0_IRQHandler(void)
{
    EXTI->PR = BIT(0);
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(g_sensor_task, &woken);
    portYIELD_FROM_ISR(woken); // switch right away if it is more urgent
}

void shell_wake_from_isr(void)
{
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(g_shell_task, &woken);
    portYIELD_FROM_ISR(woken);
}

// the only task that uses SPI
static void sensor_task(void *arg)
{
    (void)arg;
    accel_raw raw;
    for (;;)
    {
        if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(50)) == 0)
        {
            g_stats.drdy_timeouts++;
            accel_read_raw(&raw); // reading clears a stuck data ready pin
            continue;
        }
        accel_read_raw(&raw);
        if (xQueueSend(q_raw, &raw, 0) != pdPASS)
            g_stats.raw_dropped++;
    }
}

// smooths the readings and is the only task that drives the LEDs outside manual mode
static void filter_task(void *arg)
{
    (void)arg;
    accel_raw raw;
    accel_sample s;
    float y[3] = {0.0f, 0.0f, 0.0f};
    bool first = true;
    for (;;)
    {
        xQueueReceive(q_raw, &raw, portMAX_DELAY);

        uint32_t t0 = cycles();
        const float x[3] = {raw.x * MG_PER_COUNT, raw.y * MG_PER_COUNT, raw.z * MG_PER_COUNT};
        for (int i = 0; i < 3; i++)
        {
            if (first)
                y[i] = x[i]; // start at the first reading instead of zero
            else
                y[i] += FILTER_ALPHA * (x[i] - y[i]);
        }
        first = false;
        g_stats.filter_cycles = cycles() - t0;

        s.raw = (accel_mg){(int32_t)x[0], (int32_t)x[1], (int32_t)x[2]};
        s.filtered = (accel_mg){(int32_t)y[0], (int32_t)y[1], (int32_t)y[2]};
        xQueueOverwrite(q_latest, &s);

        // samples arrive every 10 ms which is also the right pace for the button
        button_poll();
        if (s_button_event)
        {
            s_button_event = false;
            if (g_mode == MODE_COMPASS)
                g_mode = MODE_LEVEL;
            else if (g_mode == MODE_LEVEL)
                g_mode = MODE_COMPASS;
        }

        if (g_mode != MODE_MANUAL)
            show_tilt(&s.filtered, g_mode);
    }
}

// the only task that uses printf
static void shell_task(void *arg)
{
    (void)arg;
    TickType_t last_print = 0;
    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(50)); // wait for typing or 50 ms

        uint8_t b;
        while (rb_get(&rx_rb, &b))
            shell_feed((char)b);

        TickType_t now = xTaskGetTickCount();
        accel_sample s;
        if (g_stream && now - last_print >= pdMS_TO_TICKS(500) && xQueuePeek(q_latest, &s, 0) == pdPASS)
        {
            last_print = now;
            printf("raw X:%ld Y:%ld Z:%ld    filtered X:%ld Y:%ld Z:%ld\n",
                   s.raw.x, s.raw.y, s.raw.z, s.filtered.x, s.filtered.y, s.filtered.z);
        }
    }
}

static void heartbeat_task(void *arg)
{
    (void)arg;
    static char msg[] = "[hb]\n";
    TickType_t last = xTaskGetTickCount();
    for (;;)
    {
        g_heartbeat_on = true; // the filter task does the actual LED write
        vTaskDelayUntil(&last, pdMS_TO_TICKS(100));
        g_heartbeat_on = false;
        if (g_stream)
            _write(1, msg, sizeof(msg) - 1); // shares the UART with the shell task
        vTaskDelayUntil(&last, pdMS_TO_TICKS(900));
    }
}

static void create(TaskFunction_t fn, const char *name, configSTACK_DEPTH_TYPE words,
                   UBaseType_t prio, TaskHandle_t *handle)
{
    BaseType_t ok = xTaskCreate(fn, name, words, NULL, prio, handle);
    configASSERT(ok == pdPASS);
}

void app_tasks_create(void)
{
    cycles_init();

    q_raw = xQueueCreate(16, sizeof(accel_raw));
    q_latest = xQueueCreate(1, sizeof(accel_sample)); // length 1 so it can be overwritten
    g_uart_mutex = xSemaphoreCreateMutex();
    configASSERT(q_raw != NULL && q_latest != NULL && g_uart_mutex != NULL);

    // a higher number is more urgent
    create(sensor_task, "sensor", SENSOR_STACK, 3, &g_sensor_task);
    create(filter_task, "filter", FILTER_STACK, 2, &g_filter_task);
    create(shell_task, "shell", SHELL_STACK, 1, &g_shell_task);
    create(heartbeat_task, "heart", HEART_STACK, 1, &g_heart_task);
}
