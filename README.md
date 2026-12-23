# FRDM-KL25Z-FreeRTOS-Accelerometer
Description:  Designed and implemented a multi-threaded embedded firmware in C on the NXP FRDM-KL25Z board (ARM Cortex-M0+, 16 KB SRAM) using FreeRTOS and MCUXpresso IDE.
Designed and implemented a multi-threaded embedded firmware in C on the NXP FRDM-KL25Z board (ARM Cortex-M0+, 16 KB SRAM) using FreeRTOS and MCUXpresso IDE.

Key Technical Achievements:

Bare-Metal I2C0 Driver: Configured hardware registers (SIM, PORT, I2C0) directly from the KL25 Reference Manual to communicate at 100 kHz with the onboard MMA8451Q accelerometer (14-bit signed X, Y, Z axes), including Repeated START framing and bus-timeout recovery.

Producer-Consumer Architecture: Built concurrent tasks synchronized via message queues (xQueueCreate) for zero-loss structured data transfer and deterministic periodic sampling (vTaskDelayUntil).

Resource & Memory Management: Protected shared peripherals using Mutexes with Priority Inheritance and audited Heap/Stack usage (uxTaskGetStackHighWaterMark) within strict 16 KB SRAM constraints.
