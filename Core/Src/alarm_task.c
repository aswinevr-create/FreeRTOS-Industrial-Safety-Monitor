#include "app.h"

extern TIM_HandleTypeDef htim3;

void StartAlarmTask(void *argument) {
    uint32_t state = ST_FAULT, v, n = 0, held = 0;
    uint32_t next = osKernelGetTickCount();
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

    for (;;) {
        if (xTaskNotifyWait(0, 0, &v, 0) == pdTRUE) state = v;
        bool warm = !(osEventFlagsGet(appEventsHandle) & EV_WARM);
        bool blink = (n % 10) < 5;
        bool beep = (state == ST_CRITICAL && n % 4 < 2) ||
                    (state == ST_WARNING  && n % 20 < 2) ||
                    (state == ST_FAULT    && n % 40 < 2);

        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, beep ? 185 : 0);
        HAL_GPIO_WritePin(LED_CRIT_GPIO_Port, LED_CRIT_Pin,
                          (GPIO_PinState)(state == ST_CRITICAL));
        HAL_GPIO_WritePin(LED_WARN_GPIO_Port, LED_WARN_Pin,
                          (GPIO_PinState)(state == ST_WARNING ||
                          ((state == ST_FAULT || warm) && blink)));
        HAL_GPIO_WritePin(FAN_GPIO_Port, FAN_Pin,
                          (GPIO_PinState)(state == ST_NORMAL));  /* NC wiring */

        if (HAL_GPIO_ReadPin(BTN_ACK_GPIO_Port, BTN_ACK_Pin)) {
            if (held < 4 && ++held == 3) osEventFlagsSet(appEventsHandle, EV_ACK);
        } else held = 0;

        n++;
        osEventFlagsSet(appEventsHandle, ALIVE_ALARM);
        next += 50;
        osDelayUntil(next);
    }
}
