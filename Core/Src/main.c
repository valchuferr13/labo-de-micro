#include "main.h"
#include "common_def.h"
#include "adc_mod.h"
#include "bmp280.h"
#include "uart_mod.h"
#include "protocol.h"
#include "led_handler.h"
#include <string.h>

typedef enum { SYS_CONTINUOUS, SYS_DEMAND } SystemMode_t;

static SystemMode_t   sys_mode     = SYS_CONTINUOUS;
static int16_t        altitude_cm  = 0;
static Flag_Typedef   send_on_demand = FALSE;

/* Prototipos de funciones locales */
void SystemClock_Config(void);

/* -------------------------------------------------------------------------- */

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    ADC_Mod_Init();
    BMP280_Init();
    UART_Mod_Init();
    LED_Init();

    UART_SendString("GPIO Iniciado \n");

    sys_mode = SYS_CONTINUOUS;
    LED_SetPattern(LED_CONTINUOUS);

    /* Primera medicion de BMP280 (ya disparada en BMP280_Init) */

    while (1)
    {
        LED_Update();

        /* Procesar comando RX */
        if (cmd_flag == TRUE) {
            cmd_flag = FALSE;
            switch (cmd) {
                case 'C':
                    sys_mode = SYS_CONTINUOUS;
                    LED_SetPattern(LED_CONTINUOUS);
                    break;
                case 'D':
                    sys_mode = SYS_DEMAND;
                    LED_SetPattern(LED_DEMAND);
                    break;
                case 'P':
                    if (sys_mode == SYS_DEMAND) send_on_demand = TRUE;
                    break;
            }
        }

        /* Cada superframe de 200 ms (señalado por DMA tras 4 scans) */
        if (adc_data_ready == TRUE) {
            adc_data_ready = FALSE;

            /* Iniciar lectura IT: status -> datos (encadenado en callback) */
            BMP280_TriggerRead();

            /* Envio automatico en modo continuo */
            if (sys_mode == SYS_CONTINUOUS) {
                uint8_t frame[9];
                Protocol_BuildTxFrame(frame, avg_ch0, avg_ch1, altitude_cm);
                UART_LoadTxFrame(frame, 9);
            }
        }

        /* Lectura IT del BMP280 completa: calcular altitud y disparar proxima medicion */
        if (bmp280_data_ready == TRUE) {
            bmp280_data_ready = FALSE;
            BMP280_GetData(&altitude_cm);
            BMP280_StartMeasurement();
        }

        /* Envio bajo demanda (comando '$P\r\n') */
        if (send_on_demand == TRUE) {
            send_on_demand = FALSE;
            uint8_t frame[9];
            Protocol_BuildTxFrame(frame, avg_ch0, avg_ch1, altitude_cm);
            UART_LoadTxFrame(frame, 9);
        }

        UART_TxProcess();
    }
}

/* --------------------------------------------------------------------------
 * Copiado de EjADC/SerialTest (identico en ambos): HSE 8MHz, PLL x9 = 72MHz
 * APB1 /2 = 36MHz, APB2 /1 = 72MHz, ADC /6 = 12MHz
 * -------------------------------------------------------------------------- */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef       RCC_OscInitStruct  = {0};
    RCC_ClkInitTypeDef       RCC_ClkInitStruct  = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit      = {0};

    RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState            = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue      = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState            = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL         = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) Error_Handler();

    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                     | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
        Error_Handler();

    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
    PeriphClkInit.AdcClockSelection    = RCC_ADCPCLK2_DIV6;  /* 72/6 = 12 MHz */
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) Error_Handler();
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {}
}
