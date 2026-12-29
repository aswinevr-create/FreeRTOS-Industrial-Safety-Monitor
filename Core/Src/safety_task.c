#include "app.h"

extern IWDG_HandleTypeDef hiwdg;

typedef struct { int warn_on, warn_off, crit_on, crit_off; } limits_t;
typedef struct { uint8_t level, up, down; } channel_t;

/* Placeholders: calibrate on your own sensor */
static const limits_t GAS  = {1200, 1000, 1800, 1500};   /* mV */
static const limits_t TEMP = { 450,  420,  600,  550};   /* 0.1 C */

static void evaluate(channel_t *c, int v, const limits_t *l) {
    int t = 0;
    if (v >= l->crit_on || (c->level == 2 && v > l->crit_off)) t = 2;
    else if (v >= l->warn_on || (c->level >= 1 && v > l->warn_off)) t = 1;

    c->up   = (t > c->level) ? c->up + 1 : 0;
    c->down = (t < c->level) ? c->down + 1 : 0;
    if (c->up >= 3 || c->down >= 20) { c->level = t; c->up = c->down = 0; }
}

void StartSafetyTask(void *argument) {
    channel_t gas = {0}, temp = {0};
    int bad = 0, good = 0;
    bool fault = false, latched = false;
    status_t st = {0};

    for (;;) {
        if (osMessageQueueGet(sampleQHandle, &st.s, NULL, 500) != osOK)
            st.s.faults = FLT_ADC;
        uint32_t ev = osEventFlagsGet(appEventsHandle);
        st.warming = !(ev & EV_WARM);
        uint8_t f = st.s.faults;

        if (!st.warming && !(f & FLT_ADC) &&
            (!(f & FLT_GAS) || st.s.gas_mv > 3150))
            evaluate(&gas, st.s.gas_mv, &GAS);
        if (!(f & FLT_ADC) && (!(f & FLT_TEMP) || st.s.temp_dC > 1500))
            evaluate(&temp, st.s.temp_dC, &TEMP);

        if (f) { good = 0; if (bad < 5 && ++bad == 5) fault = true; }
        else   { bad = 0;  if (good < 20 && ++good == 20) fault = false; }

        if (gas.level == 2 || temp.level == 2) latched = true;
        else if (ev & EV_ACK) latched = false;
        osEventFlagsClear(appEventsHandle, EV_ACK);

        st.state = latched ? ST_CRITICAL
                 : fault ? ST_FAULT
                 : (gas.level || temp.level) ? ST_WARNING : ST_NORMAL;

        xTaskNotify((TaskHandle_t)alarmTaskHandle, st.state, eSetValueWithOverwrite);
        xQueueOverwrite((QueueHandle_t)statusQHandle, &st);

        if ((osEventFlagsGet(appEventsHandle) & ALIVE_ALL) == ALIVE_ALL) {
            HAL_IWDG_Refresh(&hiwdg);
            osEventFlagsClear(appEventsHandle, ALIVE_ALL);
        }
    }
}
