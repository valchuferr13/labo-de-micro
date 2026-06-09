#ifndef INC_BMP280_H_
#define INC_BMP280_H_

#include "stm32f1xx_hal.h"
#include "common_def.h"

#define BMP280_I2C_ADDR   (0x76 << 1)  /* SDO = GND -> addr 0x76 */
#define BMP280_CHIP_ID    0x58

extern I2C_HandleTypeDef     hi2c1;
extern volatile Flag_Typedef bmp280_data_ready;

/* Init bloqueante (una sola vez al arranque) */
Flag_Typedef BMP280_Init(void);

/* Inicia escritura IT de CTRL_MEAS (forced mode) */
void         BMP280_StartMeasurement(void);

/* Inicia lectura IT de status; si el sensor esta listo encadena lectura de datos */
void         BMP280_TriggerRead(void);

/* Procesa datos cacheados y calcula altitud. Llamar cuando bmp280_data_ready == TRUE */
Flag_Typedef BMP280_GetData(int16_t *altitude_cm);

#endif /* INC_BMP280_H_ */
