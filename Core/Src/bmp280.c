/* NOTA: agregar -lm en linker flags del proyecto (math library para powf) */
#include "bmp280.h"
#include "main.h"
#include <math.h>

I2C_HandleTypeDef hi2c1;

/* Registros BMP280 */
#define REG_ID        0xD0
#define REG_CTRL_MEAS 0xF4
#define REG_STATUS    0xF3
#define REG_DATA      0xF7
#define REG_CALIB     0x88

/* ctrl_meas = 0x55: osrs_t=010(x2) | osrs_p=101(x16) | mode=01(forced) */
#define CTRL_MEAS_FORCED 0x55

typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
} BMP280_Calib_t;

static BMP280_Calib_t calib;
static int32_t        t_fine;

static void MX_I2C1_Init(void)
{
    hi2c1.Instance             = I2C1;
    hi2c1.Init.ClockSpeed      = 100000;   /* 100 kHz Standard Mode */
    hi2c1.Init.DutyCycle       = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1     = 0;
    hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) Error_Handler();
}

static int32_t compensate_temperature(int32_t adc_T)
{
    int32_t var1, var2;
    var1 = ((((adc_T >> 3) - ((int32_t)calib.dig_T1 << 1)))
             * ((int32_t)calib.dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)calib.dig_T1))
             * ((adc_T >> 4) - ((int32_t)calib.dig_T1))) >> 12)
             * ((int32_t)calib.dig_T3)) >> 14;
    t_fine = var1 + var2;
    return (t_fine * 5 + 128) >> 8;   /* temperatura x100 en grados C */
}

/* Retorna presion en formato Q24.8 (Pa * 256). Dividir por 256 para Pa. */
static uint32_t compensate_pressure(int32_t adc_P)
{
    int64_t var1, var2, p;
    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)calib.dig_P6;
    var2 = var2 + ((var1 * (int64_t)calib.dig_P5) << 17);
    var2 = var2 + (((int64_t)calib.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)calib.dig_P3) >> 8)
         + ((var1 * (int64_t)calib.dig_P2) << 12);
    var1 = ((((int64_t)1 << 47) + var1) * (int64_t)calib.dig_P1) >> 33;
    if (var1 == 0) return 0;
    p  = 1048576 - adc_P;
    p  = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)calib.dig_P8) * p) >> 19;
    p  = ((p + var1 + var2) >> 8) + (((int64_t)calib.dig_P7) << 4);
    return (uint32_t)p;
}

Flag_Typedef BMP280_Init(void)
{
    MX_I2C1_Init();

    /* Verificar chip ID */
    uint8_t chip_id = 0;
    if (HAL_I2C_Mem_Read(&hi2c1, BMP280_I2C_ADDR, REG_ID,
                         I2C_MEMADD_SIZE_8BIT, &chip_id, 1, 100) != HAL_OK)
        return FALSE;
    if (chip_id != BMP280_CHIP_ID) return FALSE;

    /* Leer 24 bytes de calibracion desde 0x88 */
    uint8_t raw[24];
    if (HAL_I2C_Mem_Read(&hi2c1, BMP280_I2C_ADDR, REG_CALIB,
                         I2C_MEMADD_SIZE_8BIT, raw, 24, 200) != HAL_OK)
        return FALSE;

    calib.dig_T1 = (uint16_t)(raw[1]  << 8 | raw[0]);
    calib.dig_T2 = (int16_t) (raw[3]  << 8 | raw[2]);
    calib.dig_T3 = (int16_t) (raw[5]  << 8 | raw[4]);
    calib.dig_P1 = (uint16_t)(raw[7]  << 8 | raw[6]);
    calib.dig_P2 = (int16_t) (raw[9]  << 8 | raw[8]);
    calib.dig_P3 = (int16_t) (raw[11] << 8 | raw[10]);
    calib.dig_P4 = (int16_t) (raw[13] << 8 | raw[12]);
    calib.dig_P5 = (int16_t) (raw[15] << 8 | raw[14]);
    calib.dig_P6 = (int16_t) (raw[17] << 8 | raw[16]);
    calib.dig_P7 = (int16_t) (raw[19] << 8 | raw[18]);
    calib.dig_P8 = (int16_t) (raw[21] << 8 | raw[20]);
    calib.dig_P9 = (int16_t) (raw[23] << 8 | raw[22]);

    BMP280_StartMeasurement();
    return TRUE;
}

/* Escribe ctrl_meas = 0x55 para disparar una conversion en forced mode */
void BMP280_StartMeasurement(void)
{
    uint8_t val = CTRL_MEAS_FORCED;
    HAL_I2C_Mem_Write(&hi2c1, BMP280_I2C_ADDR, REG_CTRL_MEAS,
                      I2C_MEMADD_SIZE_8BIT, &val, 1, 100);
}

/* Bit 3 del registro de status: 1=midiendo, 0=listo */
Flag_Typedef BMP280_IsReady(void)
{
    uint8_t status = 0;
    if (HAL_I2C_Mem_Read(&hi2c1, BMP280_I2C_ADDR, REG_STATUS,
                         I2C_MEMADD_SIZE_8BIT, &status, 1, 50) != HAL_OK)
        return FALSE;
    return ((status & 0x08) == 0) ? TRUE : FALSE;
}

/* Lee 6 bytes de datos crudos, compensa y calcula altitud en cm */
Flag_Typedef BMP280_ReadData(int16_t *altitude_cm)
{
    uint8_t raw[6];
    if (HAL_I2C_Mem_Read(&hi2c1, BMP280_I2C_ADDR, REG_DATA,
                         I2C_MEMADD_SIZE_8BIT, raw, 6, 100) != HAL_OK)
        return FALSE;

    /* Reconstituir valores de 20 bits */
    int32_t adc_P = ((int32_t)raw[0] << 12) | ((int32_t)raw[1] << 4) | (raw[2] >> 4);
    int32_t adc_T = ((int32_t)raw[3] << 12) | ((int32_t)raw[4] << 4) | (raw[5] >> 4);

    compensate_temperature(adc_T);   /* actualiza t_fine, necesario para presion */

    uint32_t p_q248    = compensate_pressure(adc_P);
    float    pres_Pa   = (float)(p_q248 >> 8) + ((float)(p_q248 & 0xFF) / 256.0f);
    float    alt_m     = 44330.0f * (1.0f - powf(pres_Pa / 101325.0f, 0.19029f));
    *altitude_cm = (int16_t)(alt_m * 100.0f);

    return TRUE;
}
