# FreeRTOS Industrial Safety Monitoring System

Gas and temperature safety monitor on the STM32F722ZE (NUCLEO-F722ZE), using FreeRTOS. It classifies the risk, drives a buzzer, LEDs and an exhaust fan relay, and logs status over UART.

> **Warning:** This is an educational prototype, not a certified gas detector. Do not rely on it to protect life or property. An ordinary relay or fan can ignite flammable gas.

## Features

- MQ-2 gas and LM35 temperature sensing with ADC and DMA
- Normal, Warning, Critical and Fault states
- Latched critical alarm with push-button acknowledge
- Sensor disconnect and ADC stall detection
- Independent watchdog (IWDG) and stack overflow hook

## Hardware

- NUCLEO-F722ZE
- MQ-2 gas sensor module
- LM35 temperature sensor
- Passive buzzer with NPN transistor
- Active-high relay module and DC fan
- External 5 V supply (1 A or more)

## Connections

| Signal | Pin | Circuit |
|---|---|---|
| MQ-2 AO | PA3 (A0) | 10 kOhm series; 15 kOhm and 100 nF to GND |
| LM35 output | PC0 (A1) | 2 kOhm series; 100 nF and 1 MOhm to GND |
| Buzzer | PA6 (D12) | Through 1 kOhm to NPN base |
| Relay IN | PF13 (D7) | Fan wired through the NC contact |
| Warning LED | PB7 | Onboard blue |
| Critical LED | PB14 | Onboard red |
| Acknowledge | PC13 | Onboard button |
| UART | PD8 / PD9 | ST-LINK virtual COM port |

Power the MQ-2 and LM35 from 5 V and join all grounds. Check that PA3 stays below 3.3 V.

## Software design

| Task | Priority | Job |
|---|---|---|
| Sensor | High | Average ADC samples and check ranges |
| Safety | Above normal | Apply limits, select state, refresh watchdog |
| Alarm | Normal | Drive buzzer, LEDs and fan; read button |
| Telemetry | Low | Send status over UART |

Tasks communicate through queues, task notifications and event flags.

## Alarm limits

| Quantity | Warning on / off | Critical on / off |
|---|---|---|
| Gas input (mV) | 1200 / 1000 | 1800 / 1500 |
| Temperature (deg C) | 45 / 42 | 60 / 55 |

The gas limits are uncalibrated placeholders. Change limits in `Core/Src/safety_task.c`.

## Build and run

1. Open the project in STM32CubeIDE 1.16.1.
2. Build the project and flash the board over ST-LINK.
3. Open a serial terminal on the ST-LINK COM port at 115200 baud, 8N1.
4. Allow 3 minutes for the gas sensor warm-up.

If you regenerate code from the `.ioc` file, keep the four application tasks set to **As weak** (or **As external**).

Example output:

```
NORMAL gas=420mV temp=29.3C faults=0
```
## STM32CubeMX / STM32CubeIDE Configuration Guide

Follow these steps in the Device Configuration Tool (`.ioc`) to configure the clocks, peripherals, GPIOs, and FreeRTOS environment for the **NUCLEO-F722ZE**.

---

### 1. System Core, Cache & Watchdog
1. **System Core → RCC**
   * **High Speed Clock (HSE):** `BYPASS Clock Source` *(uses the 8 MHz clock from the onboard ST-Link)*
2. **System Core → SYS**
   * **Timebase Source:** `TIM6` *(leaves SysTick dedicated to FreeRTOS)*
3. **System Core → CORTEX_M7**
   * **CPU ICache:** `Enabled`
   * **CPU DCache:** `Disabled` *(avoids DMA cache coherency issues)*
4. **System Core → IWDG**
   * **Activated:** `Checked`
   * **IWDG counter clock prescaler:** `64`
   * **IWDG window value:** `4095` *(default)*
   * **IWDG down-counter reload value:** `999` *(~2 seconds timeout, subject to LSI tolerance)*

---

### 2. Clock Configuration
Open the **Clock Configuration** tab at the top and set the following parameters:
* **Input Frequency:** `8` MHz
* **PLL Source Mux:** `HSE`
* **PLL Dividers/Multipliers:**
  * **PLLM:** `/ 4`
  * **PLLN:** `X 216`
  * **PLLP:** `/ 2`
  * **PLLQ:** `/ 9`
* **System Clock Mux:** `PLLCLK` *(SYSCLK / HCLK = `216` MHz; Over-Drive and Flash Latency `7 WS` are enabled automatically)*
* **Bus Prescalers:**
  * **APB1 Prescaler:** `/ 4` *(54 MHz peripheral clock; 108 MHz timer clock)*
  * **APB2 Prescaler:** `/ 2` *(108 MHz peripheral clock; 216 MHz timer clock)*

---

### 3. Timers (TIM2 & TIM3)
1. **Timers → TIM2** *(100 Hz ADC Trigger)*
   * **Clock Source:** `Internal Clock`
   * **Prescaler (PSC):** `10799`
   * **Counter Period (ARR):** `99`
   * **Auto-Reload Preload:** `Disable` *(optional)*
   * **Trigger Event Selection TRGO:** `Update Event`
2. **Timers → TIM3** *(~2.7 kHz Fan PWM)*
   * **Clock Source:** `Internal Clock`
   * **Channel1:** `PWM Generation CH1` *(verify pin mapping, e.g., `PA6`)*
   * **Prescaler (PSC):** `107`
   * **Counter Period (ARR):** `369`
   * **Auto-Reload Preload:** `Enable` *(prevents duty-cycle update glitches)*
   * **Pulse (CCR1):** `0`

---

### 4. Analog & DMA (ADC1)
1. **Analog → ADC1**
   * Enable **IN3** and **IN10**.
   * **Parameter Settings:**
     * **Clock Prescaler:** `PCLK2 divided by 4`
     * **Resolution:** `12 bits`
     * **Scan Conversion Mode:** `Enabled`
     * **Continuous Conversion Mode:** `Disabled`
     * **DMA Continuous Requests:** `Enabled`
     * **External Trigger Conversion Source:** `Timer 2 Trigger Out event`
     * **External Trigger Conversion Edge:** `Trigger detection on the rising edge`
   * **ADC_Regular_ConversionMode:** *(Leave Injected Conversions set to `0`)*
     * **Number Of Conversion:** `2`
     * **Rank 1:** Channel `Channel 3`, Sampling Time `144 Cycles`
     * **Rank 2:** Channel `Channel 10`, Sampling Time `144 Cycles`
2. **ADC1 → DMA Settings**
   * Click **Add** and select **ADC1**.
   * **Mode:** `Circular`
   * **Data Width:** `Half Word` *(both Peripheral and Memory)*

---

### 5. Connectivity (USART3 & I2C1)
1. **Connectivity → USART3**
   * **Mode:** `Asynchronous` *(verify `PD8` TX / `PD9` RX for ST-Link Virtual COM Port)*
   * **Baud Rate:** `115200` Bits/s
   * **Word Length:** `8 Bits`, **Parity:** `None`, **Stop Bits:** `1`
2. **Connectivity → I2C1**
   * **I2C:** `I2C` *(verify `PB8` SCL / `PB9` SDA)*
   * **I2C Speed Mode:** `Standard Mode` (`100000` Hz / 100 kHz)

---

### 6. GPIO Pinout & Labels
Configure the following pins in the **Pinout View** (or **System Core → GPIO**) and assign their **User Labels**:

| Pin | Mode | User Label | Notes |
| :--- | :--- | :--- | :--- |
| **PF13** | `GPIO_Output` | `FAN` | Fan control / enable output |
| **PB7** | `GPIO_Output` | `LED_WARN` | Onboard Blue User LED |
| **PB14** | `GPIO_Output` | `LED_CRIT` | Onboard Red User LED |
| **PC13** | `GPIO_Input` | `BTN_ACK` | Onboard User Button *(use plain `GPIO_Input`, **not** EXTI)* |

---

### 7. FreeRTOS (CMSIS_V2) & NVIC
1. **Middleware and Software Packs → FREERTOS**
   * **Interface:** `CMSIS_V2`
   * **Config parameters:**
     * `MEMORY_ALLOCATION`: `Dynamic`
     * `TOTAL_HEAP_SIZE`: `32768` *(32 KB)*
     * `CHECK_FOR_STACK_OVERFLOW`: `Option2`
     * `USE_MALLOC_FAILED_HOOK`: `Enabled`
     * `USE_TIMERS` *(Software timers)*: `Enabled`
     * `USE_NEWLIB_REENTRANT`: `Enabled`
   * **Advanced settings:**
     * **Memory Management Scheme:** `heap_4`

2. **Tasks and Queues**
   * Leave `defaultTask` as-is.
   * For all new tasks below, set **Code Generation** to `As external` *(stack sizes are in words)*:

   | Task Name | Priority | Stack Size | Entry Function | Code Generation |
   | :--- | :--- | :--- | :--- | :--- |
   | `sensorTask` | `osPriorityHigh` | `256` | `StartSensorTask` | `As external` |
   | `safetyTask` | `osPriorityAboveNormal` | `384` | `StartSafetyTask` | `As external` |
   | `alarmTask` | `osPriorityNormal` | `256` | `StartAlarmTask` | `As external` |
   | `telemetryTask` | `osPriorityLow` | `512` | `StartTelemetryTask` | `As external` |

   * Add the following **Queues** *(ensure `sample_t` and `status_t` typedefs are included in `freertos.c` / user headers)*:

   | Queue Name | Queue Size | Item Size |
   | :--- | :--- | :--- |
   | `sampleQ` | `4` | `sample_t` |
   | `statusQ` | `1` | `status_t` |

3. **Timers and Semaphores / Events**
   * **Mutexes:** Add `uartMutex`
   * **Events:** Add `appEvents`
   * **Timers:** Add `warmupTimer`
     * **Callback:** `WarmupCallback`
     * **Type:** `osTimerOnce` *(One-shot)*
     * **Code Generation:** `As external`

4. **System Core → NVIC**
   * Locate the **ADC1 DMA global interrupt** (e.g., `DMA2 stream0 global interrupt`).
   * Ensure **Enabled** is checked and set **Preemption Priority** to `6` *(must be `>= 5` so `FromISR` FreeRTOS calls comply with `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`)*.

---

### 8. Generate Code
Save the `.ioc` file (`Ctrl + S`) and generate the C initialization code.


Gas sensor response (using a lighter) and temperature sensor response have been verified. Full system tests, including fault handling and watchdog recovery, are still pending.

## Author

Aswin Ashok
