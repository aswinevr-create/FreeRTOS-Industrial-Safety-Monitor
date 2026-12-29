#include <stdio.h>
#include <string.h>
#include "app.h"

extern UART_HandleTypeDef huart3;

static void log_line(const char *s) {
    if (osMutexAcquire(uartMutexHandle, 100) == osOK) {
        HAL_UART_Transmit(&huart3, (uint8_t *)s, strlen(s), 100);
        osMutexRelease(uartMutexHandle);
    }
}

void StartTelemetryTask(void *argument) {
    static const char *name[] = {"NORMAL", "WARNING", "CRITICAL", "FAULT"};
    char buf[100];
    status_t st;

    if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST)) log_line("Reset by watchdog\r\n");
    __HAL_RCC_CLEAR_RESET_FLAGS();

    for (;;) {
        if (xQueuePeek((QueueHandle_t)statusQHandle, &st, portMAX_DELAY) == pdTRUE) {
            snprintf(buf, sizeof buf, "%s gas=%umV temp=%d.%dC faults=%u%s\r\n",
                     name[st.state], (unsigned)st.s.gas_mv,
                     st.s.temp_dC / 10, st.s.temp_dC % 10,
                     (unsigned)st.s.faults, st.warming ? " WARMUP" : "");
            log_line(buf);
        }
        osDelay(500);
    }
}
