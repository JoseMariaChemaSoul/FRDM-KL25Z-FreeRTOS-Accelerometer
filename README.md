# FRDM-KL25Z-FreeRTOS-Accelerometer
Description:  Designed and implemented a multi-threaded embedded firmware in C on the NXP FRDM-KL25Z board (ARM Cortex-M0+, 16 KB SRAM) using FreeRTOS and MCUXpresso IDE.Designed and implemented multi-threaded embedded firmware in C on the NXP FRDM-KL25Z board (ARM Cortex-M0+, 16 KB SRAM) using FreeRTOS and MCUXpresso IDE.

Key Technical Achievements:

Bare-Metal I2C0 Driver: Configured hardware registers (SIM, PORT, I2C0) directly from the KL25 Reference Manual and FreeRTOS Book ("Mastering the FreeRTOS™ Real Time Kernel") to communicate at 100 kHz with the onboard MMA8451Q accelerometer (14-bit signed X, Y, Z axes), including Repeated START framing and bus-timeout recovery.

Producer-Consumer Architecture: Built concurrent tasks synchronized via message queues (xQueueCreate) for zero-loss structured data transfer and deterministic periodic sampling (vTaskDelayUntil).

Resource & Memory Management: Protected shared peripherals using Mutexes with Priority Inheritance and audited Heap/Stack usage (uxTaskGetStackHighWaterMark) within strict 16 KB SRAM constraints.


# FRDM-KL25Z FreeRTOS Real-Time Accelerometer System

Multi-threaded embedded firmware developed in C on the **NXP FRDM-KL25Z** board (**MKL25Z128VLK4** MCU, ARM Cortex-M0+ @ 48 MHz, 16 KB SRAM) combining **FreeRTOS** with a register-level (*bare-metal*) **I2C0** driver.

## System Architecture


+------------------------+       xAccelQueue        +------------------------+
|  Producer Task         |   (AccelData_t: X,Y,Z)   |  Consumer Task         |
|  - Polls MMA8451Q (I2C)| -----------------------> |  - Reads from Queue    |
|  - Deterministic period|                          |  - Logs via UART0      |
+------------------------+                          +------------------------+
            |
            v
+------------------------+
| Bare-Metal I2C0 Driver |
| PTE24 (SCL) / PTE25    |
+------------------------+


Technical Highlights
Register-Level Hardware Control: Direct configuration of clock gating (SIM->SCGC4, SIM->SCGC5), pin multiplexing (PORTE->PCR[24/25]), and I2C0 control/status registers (~100 kHz Standard Mode).

MMA8451Q Driver: Active-mode initialization, device ID verification (WHO_AM_I = 0x1A), Repeated START register reads, and 14-bit two's-complement conversion.

RTOS Synchronization & Safety:

Inter-task communication via xQueueCreate() passing AccelData_t structs by copy.
Mutual exclusion via xSemaphoreCreateMutex() with Priority Inheritance support.
Bus hang prevention via I2C0_WaitFlag() timeouts and automatic STOP recovery.
Memory Optimization: Heap and per-task stack sizing tuned and verified using uxTaskGetStackHighWaterMark() inside a 16 KB SRAM footprint.

Hardware & Toolchain
Board: NXP FRDM-KL25Z (MKL25Z128VLK4)
Sensor: NXP MMA8451Q 3-Axis Digital Accelerometer (7-bit I2C Address: 0x1D)
IDE & Compiler: MCUXpresso IDE + ARM GCC (arm-none-eabi-gcc)
RTOS: FreeRTOS Kernel
