#include "app.h"

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim2;

#define DMA_LEN 40
static volatile uint16_t dma[DMA_LEN];

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *h) { osThreadFlagsSet(sensorTaskHandle, 1); }
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *h)     { osThreadFlagsSet(sensorTaskHandle, 2); }

void WarmupCallback(void *arg) { osEventFlagsSet(appEventsHandle, EV_WARM); }

void StartSensorTask(void *argument) {
    osTimerStart(warmupTimerHandle, 180000);      /* 3 min */
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)dma, DMA_LEN);
    HAL_TIM_Base_Start(&htim2);

    for (;;) {
        sample_t s = {0};
        uint32_t ev = osThreadFlagsWait(1 | 2, osFlagsWaitAny, 300);

        if (ev & osFlagsError) {                  /* DMA stalled */
            s.faults = FLT_ADC;
            HAL_ADC_Stop_DMA(&hadc1);
            HAL_ADC_Start_DMA(&hadc1, (uint32_t *)dma, DMA_LEN);
        } else {
            uint32_t base = (ev & 2) ? DMA_LEN / 2 : 0, g = 0, t = 0;
            for (int i = 0; i < DMA_LEN / 2; i += 2) {
                g += dma[base + i];
                t += dma[base + i + 1];
            }
            uint32_t g_mv = g * 3300 / (10 * 4095);
            uint32_t t_mv = t * 3300 / (10 * 4095);
            s.gas_mv  = g_mv;
            s.temp_dC = t_mv;                     /* 1 mV = 0.1 C */
            if (g_mv < 50 || g_mv > 3150) s.faults |= FLT_GAS;
            if (t_mv < 20 || t_mv > 1500) s.faults |= FLT_TEMP;
        }
        osMessageQueuePut(sampleQHandle, &s, 0, 0);
        osEventFlagsSet(appEventsHandle, ALIVE_SENSOR);
    }
}
