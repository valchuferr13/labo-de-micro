#ifndef INC_BMP280_H_
#define INC_BMP280_H_

#include "stm32f1xx_hal.h"
#include "common_def.h"

#define BMP280_I2C_ADDR   (0x76 << 1)  /* SDO = GND -> addr 0x76 */
#define BMP280_CHIP_ID    0x58

extern I2C_HandleTypeDef hi2c1;

Flag_Typedef BMP280_Init(void);
void         BMP280_StartMeasurement(void);
Flag_Typedef BMP280_IsReady(void);
Flag_Typedef BMP280_ReadData(int16_t *altitude_cm);

#endif /* INC_BMP280_H_ */
