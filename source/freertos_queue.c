/* Kernel includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* Freescale / NXP includes */
#include "fsl_device_registers.h"
#include "fsl_debug_console.h"
#include "board.h"
#include "pin_mux.h"
#include <stdbool.h>

/* Estructura de datos enviada por la Queue */
typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} AccelData_t;

QueueHandle_t xAccelQueue = NULL;

/* Registros y dirección del acelerómetro MMA8451Q */
#define MMA8451_I2C_ADDR    0x1DU
#define REG_OUT_X_MSB       0x01U
#define REG_WHO_AM_I        0x0DU
#define REG_CTRL_REG1       0x2AU

/* Umbral de inclinación (~0.5g en escala de 14 bits donde 1g ≈ 4096) */
#define UMBRAL_INCLINACION  2000

/* Prototipos */
static void TareaSensor_Productor(void *pvParameters);
static void TareaSensor_Consumidor(void *pvParameters);
static void I2C0_Init(void);
static void I2C0_WriteReg(uint8_t devAddr, uint8_t regAddr, uint8_t data);
static uint8_t I2C0_ReadReg(uint8_t devAddr, uint8_t regAddr);
static bool I2C0_WaitFlag(void);
static void MMA8451_Init(void);

int main(void)
{
    BOARD_InitPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();

    /* 1. Habilitar relojes de PORTB (LEDs Rojo/Verde), PORTD (LED Azul), PORTE e I2C0 */
    SIM->SCGC5 |= (SIM_SCGC5_PORTB_MASK | SIM_SCGC5_PORTD_MASK | SIM_SCGC5_PORTE_MASK);
    SIM->SCGC4 |= SIM_SCGC4_I2C0_MASK;

    /* 2. Configurar pines de los 3 LEDs RGB integrados */
    PORTB->PCR[18] = PORT_PCR_MUX(1); /* LED Rojo */
    PORTB->PCR[19] = PORT_PCR_MUX(1); /* LED Verde */
    PORTD->PCR[1]  = PORT_PCR_MUX(1); /* LED Azul */

    LED_RED_INIT(LOGIC_LED_OFF);
    LED_GREEN_INIT(LOGIC_LED_OFF);
    LED_BLUE_INIT(LOGIC_LED_OFF);

    /* 3. Configurar pines I2C0 (PTE24 = SCL, PTE25 = SDA -> Alt 5) */
    PORTE->PCR[24] = PORT_PCR_MUX(5);
    PORTE->PCR[25] = PORT_PCR_MUX(5);

    /* 4. Inicializar I2C0 y acelerómetro MMA8451Q */
    I2C0_Init();
    MMA8451_Init();

    /* 5. Crear Cola y Tareas Productor / Consumidor */
    xAccelQueue = xQueueCreate(5, sizeof(AccelData_t));

    if (xAccelQueue != NULL)
    {
        xTaskCreate(TareaSensor_Productor,  "Productor",  configMINIMAL_STACK_SIZE + 100, NULL, tskIDLE_PRIORITY + 1, NULL);
        xTaskCreate(TareaSensor_Consumidor, "Consumidor", configMINIMAL_STACK_SIZE + 100, NULL, tskIDLE_PRIORITY + 2, NULL);

        vTaskStartScheduler();
    }

    for (;;);
}

/* --- PRODUCTOR: Lee ejes cada 100 ms con vTaskDelayUntil y envía a la Queue --- */
static void TareaSensor_Productor(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriodo = pdMS_TO_TICKS(100);
    AccelData_t ProductorData;

    while (1)
    {
        uint8_t x_msb = I2C0_ReadReg(MMA8451_I2C_ADDR, REG_OUT_X_MSB);
        uint8_t x_lsb = I2C0_ReadReg(MMA8451_I2C_ADDR, REG_OUT_X_MSB + 1);

        uint8_t y_msb = I2C0_ReadReg(MMA8451_I2C_ADDR, REG_OUT_X_MSB + 2);
        uint8_t y_lsb = I2C0_ReadReg(MMA8451_I2C_ADDR, REG_OUT_X_MSB + 3);

        uint8_t z_msb = I2C0_ReadReg(MMA8451_I2C_ADDR, REG_OUT_X_MSB + 4);
        uint8_t z_lsb = I2C0_ReadReg(MMA8451_I2C_ADDR, REG_OUT_X_MSB + 5);

        /* Combinar 16 bits y desplazar >> 2 para conservar signo en 14 bits */
        ProductorData.x = ((int16_t)(((uint16_t)x_msb << 8) | (uint16_t)x_lsb)) >> 2;
        ProductorData.y = ((int16_t)(((uint16_t)y_msb << 8) | (uint16_t)y_lsb)) >> 2;
        ProductorData.z = ((int16_t)(((uint16_t)z_msb << 8) | (uint16_t)z_lsb)) >> 2;

        xQueueSend(xAccelQueue, &ProductorData, portMAX_DELAY);

        vTaskDelayUntil(&xLastWakeTime, xPeriodo);
    }
}

/* --- CONSUMIDOR: Recibe estructura y enciende LEDs según inclinación --- */
static void TareaSensor_Consumidor(void *pvParameters)
{
    AccelData_t ConsumidorData;

    while (1)
    {
        if (xQueueReceive(xAccelQueue, &ConsumidorData, portMAX_DELAY) == pdTRUE)
        {
            PRINTF("X: %6d | Y: %6d | Z: %6d\r\n",
                   ConsumidorData.x, ConsumidorData.y, ConsumidorData.z);

            /* Apagar todos antes de evaluar el ángulo actual */
            LED_RED_OFF();
            LED_GREEN_OFF();
            LED_BLUE_OFF();

            /* Evaluar inclinación por ejes (1g ≈ 4096, ~30° ≈ 2000) */
            if (ConsumidorData.x > UMBRAL_INCLINACION || ConsumidorData.x < -UMBRAL_INCLINACION)
            {
                /* Inclinada lateralmente (Eje X) -> Enciende LED Rojo */
                LED_RED_ON();
            }
            else if (ConsumidorData.y > UMBRAL_INCLINACION || ConsumidorData.y < -UMBRAL_INCLINACION)
            {
                /* Inclinada hacia adelante/atrás (Eje Y) -> Enciende LED Verde */
                LED_GREEN_ON();
            }
            else if (ConsumidorData.z < 0)
            {
                /* Volteada boca abajo (Z negativo) -> Enciende LED Azul */
                LED_BLUE_ON();
            }
        }
    }
}

static void I2C0_WriteReg(uint8_t devAddr, uint8_t regAddr, uint8_t data)
{
    /* 1. Esperar a que el bus termine el STOP anterior antes de lanzar nuevo START */
    uint32_t busTimeout = 50000U;
    while ((I2C0->S & I2C_S_BUSY_MASK) && (--busTimeout > 0U));

    /* 2. Limpiar banderas previas */
    I2C0->S |= (I2C_S_IICIF_MASK | I2C_S_ARBL_MASK);

    /* 3. Iniciar transmisión como Maestro */
    I2C0->C1 |= I2C_C1_TX_MASK;      /* Modo transmisión */
    I2C0->C1 |= I2C_C1_MST_MASK;     /* Señal START */

    /* 4. Enviar dirección del esclavo (0x1D) + bit Write (0) */
    I2C0->D = (devAddr << 1) | 0U;
    if (!I2C0_WaitFlag()) { I2C0->C1 &= ~I2C_C1_MST_MASK; return; }

    /* 5. Enviar dirección del registro destino (ej. 0x2A = CTRL_REG1) */
    I2C0->D = regAddr;
    if (!I2C0_WaitFlag()) { I2C0->C1 &= ~I2C_C1_MST_MASK; return; }

    /* 6. Enviar el byte de dato (ej. 0x01 = Modo Activo) */
    I2C0->D = data;
    if (!I2C0_WaitFlag()) { I2C0->C1 &= ~I2C_C1_MST_MASK; return; }

    /* 7. Generar señal STOP para liberar el bus */
    I2C0->C1 &= ~I2C_C1_MST_MASK;
}
static void MMA8451_Init(void)
{
    /* 1. Asegurar modo Standby para poder configurar registros */
    I2C0_WriteReg(MMA8451_I2C_ADDR, REG_CTRL_REG1, 0x00U);
    for (volatile uint32_t i = 0; i < 20000U; i++);

    /* 2. Pasar a modo Activo (0x01 = 800 Hz, modo normal, resolución de 14 bits) */
    I2C0_WriteReg(MMA8451_I2C_ADDR, REG_CTRL_REG1, 0x01U);
    for (volatile uint32_t i = 0; i < 20000U; i++);

    /* 3. Verificar lectura real de CTRL_REG1 */
    uint8_t initialization = I2C0_ReadReg(MMA8451_I2C_ADDR, REG_CTRL_REG1);
    PRINTF("CTRL_REG1 leido = 0x%02X (Esperado: 0x01)\r\n", initialization);
    if (initialization != 0x01U) {
        PRINTF("Init Failed!\r\n");
    }
}
static uint8_t I2C0_ReadReg(uint8_t devAddr, uint8_t regAddr)
{
    uint8_t result;

    /* 1. Esperar a que el bus quede libre antes de iniciar */
    uint32_t busTimeout = 50000U;
    while ((I2C0->S & I2C_S_BUSY_MASK) && (--busTimeout > 0U));

    /* 2. Limpiar banderas previas  arbitration and interruption flag i2c*/
    I2C0->S |= (I2C_S_IICIF_MASK | I2C_S_ARBL_MASK);

    /* 3. Fase de escritura: apuntar al registro interno que queremos leer */
    I2C0->C1 |= I2C_C1_TX_MASK;      /* Modo transmisión */
    I2C0->C1 |= I2C_C1_MST_MASK;     /* Señal START */

    I2C0->D = (devAddr << 1) | 0U;   /* Dirección 7-bit (0x1D) + bit Write (0) */
    if (!I2C0_WaitFlag()) { I2C0->C1 &= ~I2C_C1_MST_MASK; return 0xFF; }

    I2C0->D = regAddr;               /* Registro a leer */
    if (!I2C0_WaitFlag()) { I2C0->C1 &= ~I2C_C1_MST_MASK; return 0xFF; }

    /* 4. Fase de lectura: reiniciar trama sin soltar el bus */
    I2C0->C1 |= I2C_C1_RSTA_MASK;    /* Repeated START */
    I2C0->D = (devAddr << 1) | 1U;   /* Dirección 7-bit (0x1D) + bit Read (1) */
    if (!I2C0_WaitFlag()) { I2C0->C1 &= ~I2C_C1_MST_MASK; return 0xFF; }

    /* 5. Cambiar a recepción y preparar NACK para pedir solo 1 byte */
    I2C0->C1 &= ~I2C_C1_TX_MASK;     /* Modo recepción */
    I2C0->C1 |= I2C_C1_TXAK_MASK;    /* Enviar NACK tras recibir el byte */

    result = I2C0->D;                /* Lectura dummy para disparar pulsos de reloj SCL */
    if (!I2C0_WaitFlag()) { I2C0->C1 &= ~I2C_C1_MST_MASK; return 0xFF; }

    /* 6. Cerrar comunicación y extraer dato real */
    I2C0->C1 &= ~I2C_C1_MST_MASK;    /* Señal STOP */
    I2C0->C1 &= ~I2C_C1_TXAK_MASK;   /* Limpiar bit TXAK */

    result = I2C0->D;                /* Leer el dato real del registro de recepción */
    return result;
}

/* Espera con timeout a que se complete una transferencia I2C (bandera IICIF) */
static bool I2C0_WaitFlag(void)
{
    uint32_t timeout = 50000U;

    /* Espera mientras el bit IICIF (Interrupt Flag) siga en 0 */
    while (!(I2C0->S & I2C_S_IICIF_MASK))
    {
        if (--timeout == 0U)
        {
            return false; /* Timeout: el sensor no respondió y evitamos colgar el RTOS */
        }
    }

    /* Limpia la bandera escribiendo un 1 lógico (write-1-to-clear) */
    I2C0->S |= I2C_S_IICIF_MASK;
    return true;
}
/* --- FUNCIÓN DE INICIALIZACIÓN DEL MÓDULO I2C0 --- */
static void I2C0_Init(void)
{
    /* Configura la velocidad del reloj SCL (~100 kHz) mediante el divisor ICR/MULT */
    I2C0->F = 0x14U;

    /* Habilita el periférico I2C0 encendiendo el bit IICEN (Bit 7) */
    I2C0->C1 = I2C_C1_IICEN_MASK;
}
