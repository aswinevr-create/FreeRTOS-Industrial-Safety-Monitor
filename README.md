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

## Testing status

Gas sensor response (using a lighter) and temperature sensor response have been verified. Full system tests, including fault handling and watchdog recovery, are still pending.

## Author

Aswin Ashok
