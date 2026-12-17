#include "FreeRTOS.h"
#include "task.h"

// FreeRTOS calls these when something goes wrong

void assert_failed(const char *file, int line)
{
    (void)file;
    (void)line;
    taskDISABLE_INTERRUPTS();
    __asm volatile("bkpt #0"); // look at file and line
    for (;;)
        (void)0;
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name; // the task that ran out of stack
    taskDISABLE_INTERRUPTS();
    __asm volatile("bkpt #0");
    for (;;)
        (void)0;
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    __asm volatile("bkpt #0"); // raise configTOTAL_HEAP_SIZE
    for (;;)
        (void)0;
}
