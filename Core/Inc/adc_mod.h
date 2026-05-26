#ifndef INC_ADC_MOD_H_
#define INC_ADC_MOD_H_

#include "stm32f1xx_hal.h"
#include "common_def.h"

/* 4 scans x 2 canales interleaved: [CH0,CH1,CH0,CH1,CH0,CH1,CH0,CH1] */
#define ADC_BUF_SIZE  8

extern ADC_HandleTypeDef      hadc1;
extern DMA_HandleTypeDef      hdma_adc1;
extern TIM_HandleTypeDef      htim3;

extern volatile uint16_t      adc_dma_buf[ADC_BUF_SIZE];
extern volatile uint16_t      avg_ch0;
extern volatile uint16_t      avg_ch1;
extern volatile Flag_Typedef  adc_data_ready;

void ADC_Mod_Init(void);

#endif /* INC_ADC_MOD_H_ */
