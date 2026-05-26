#include "adc_mod.h"
#include "main.h"

ADC_HandleTypeDef     hadc1;
DMA_HandleTypeDef     hdma_adc1;
TIM_HandleTypeDef     htim3;

volatile uint16_t     adc_dma_buf[ADC_BUF_SIZE];
volatile uint16_t     avg_ch0       = 0;
volatile uint16_t     avg_ch1       = 0;
volatile Flag_Typedef adc_data_ready = FALSE;

/* TIM3: PSC=7199, ARR=499 -> 72 MHz / 7200 / 500 = 20 Hz (50 ms)
 * TRGO en Update Event -> dispara ADC1 sin ISR de timer */
static void MX_TIM3_Init(void)
{
    TIM_MasterConfigTypeDef sMasterConfig = {0};

    htim3.Instance               = TIM3;
    htim3.Init.Prescaler         = 7199;
    htim3.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim3.Init.Period            = 499;
    htim3.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim3) != HAL_OK) Error_Handler();

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
    sMasterConfig.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
        Error_Handler();
}

/* ADC1: Scan mode, 2 canales, disparado por TIM3_TRGO, DMA circular */
static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    hadc1.Instance                   = ADC1;
    hadc1.Init.ScanConvMode          = ADC_SCAN_ENABLE;
    hadc1.Init.ContinuousConvMode    = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv      = ADC_EXTERNALTRIGCONV_T3_TRGO;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = 2;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) Error_Handler();

    /* CH0 -> PA0 (s1) */
    sConfig.Channel      = ADC_CHANNEL_0;
    sConfig.Rank         = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_28CYCLES_5;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) Error_Handler();

    /* CH1 -> PA1 (s2) */
    sConfig.Channel = ADC_CHANNEL_1;
    sConfig.Rank    = ADC_REGULAR_RANK_2;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) Error_Handler();
}

void ADC_Mod_Init(void)
{
    MX_TIM3_Init();
    MX_ADC1_Init();

    /* Calibracion obligatoria al encendido (bloquea ~us, unica excepcion) */
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) Error_Handler();
    HAL_Delay(10);

    /* Inicia DMA circular: corre solo, TIM3 TRGO recarga cada scan */
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_dma_buf, ADC_BUF_SIZE) != HAL_OK)
        Error_Handler();

    HAL_TIM_Base_Start(&htim3);
}

/* Llamado por HAL cada 200 ms (8 transfers = 4 scans x 2 canales completados).
 * buf interleaved: [CH0_s0, CH1_s0, CH0_s1, CH1_s1, CH0_s2, CH1_s2, CH0_s3, CH1_s3] */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    (void)hadc;
    uint32_t sum0 = (uint32_t)adc_dma_buf[0] + adc_dma_buf[2]
                  + adc_dma_buf[4] + adc_dma_buf[6];
    uint32_t sum1 = (uint32_t)adc_dma_buf[1] + adc_dma_buf[3]
                  + adc_dma_buf[5] + adc_dma_buf[7];
    avg_ch0        = (uint16_t)(sum0 >> 2);
    avg_ch1        = (uint16_t)(sum1 >> 2);
    adc_data_ready = TRUE;
}

void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    (void)hadc;
    Error_Handler();
}
