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

/* --- Maquina de estados IT ------------------------------------------------- */
typedef enum { BMP_OP_NONE, BMP_OP_CTRL, BMP_OP_STATUS, BMP_OP_DATA } BMP_Op_t;

static volatile BMP_Op_t bmp_op         = BMP_OP_NONE;
static uint8_t           bmp_tx_buf[1];     /* buffer ctrl_meas (debe persistir hasta callback) */
static uint8_t           bmp_status_buf[1]; /* buffer registro de status */
static uint8_t           bmp_data_buf[6];   /* buffer 6 bytes de medicion */

volatile Flag_Typedef bmp280_data_ready = FALSE;

/* --------------------------------------------------------------------------- */

static void MX_I2C1_Init(void)
{
    hi2c1.Instance             = I2C1;
    hi2c1.Init.ClockSpeed      = 100000;
    hi2c1.Init.DutyCycle       = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1     = 0;
    hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }
}

static int32_t fine_temperature(int32_t adc_T)
{
    int32_t var1, var2;
    var1 = ((((adc_T >> 3) - ((int32_t)calib.dig_T1 << 1)))
             * ((int32_t)calib.dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)calib.dig_T1))
             * ((adc_T >> 4) - ((int32_t)calib.dig_T1))) >> 12)
             * ((int32_t)calib.dig_T3)) >> 14;
    t_fine = var1 + var2;
    return (t_fine * 5 + 128) >> 8;
}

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
    if (var1 == 0) {
        return 0;
    }
    p  = 1048576 - adc_P;
    p  = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)calib.dig_P8) * p) >> 19;
    p  = ((p + var1 + var2) >> 8) + (((int64_t)calib.dig_P7) << 4);
    return (uint32_t)p;
}

/* Bloqueante: se llama una sola vez al arranque, antes del main loop */
Flag_Typedef BMP280_Init(void)
{
    MX_I2C1_Init();

    uint8_t chip_id = 0;
    if (HAL_I2C_Mem_Read(&hi2c1, BMP280_I2C_ADDR, REG_ID,
                         I2C_MEMADD_SIZE_8BIT, &chip_id, 1, 100) != HAL_OK) {
        return FALSE;
    }
    if (chip_id != BMP280_CHIP_ID) {
        return FALSE;
    }

    uint8_t raw[24];
    if (HAL_I2C_Mem_Read(&hi2c1, BMP280_I2C_ADDR, REG_CALIB,
                         I2C_MEMADD_SIZE_8BIT, raw, 24, 200) != HAL_OK) {
        return FALSE;
    }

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

/* Inicia escritura IT de CTRL_MEAS para disparar forced mode */
void BMP280_StartMeasurement(void)
{
    if (bmp_op != BMP_OP_NONE) {
        return;
    }
    bmp_tx_buf[0] = CTRL_MEAS_FORCED;
    bmp_op = BMP_OP_CTRL;
    HAL_I2C_Mem_Write_IT(&hi2c1, BMP280_I2C_ADDR, REG_CTRL_MEAS,
                          I2C_MEMADD_SIZE_8BIT, bmp_tx_buf, 1);
}

/* Inicia lectura IT del registro de status.
 * Si el sensor esta listo, la callback encadena automaticamente la lectura de datos. */
void BMP280_TriggerRead(void)
{
    if (bmp_op != BMP_OP_NONE) {
        return;
    }
    bmp_op = BMP_OP_STATUS;
    HAL_I2C_Mem_Read_IT(&hi2c1, BMP280_I2C_ADDR, REG_STATUS,
                         I2C_MEMADD_SIZE_8BIT, bmp_status_buf, 1);
}

/* Procesa los bytes cacheados en bmp_data_buf y calcula altitud. Sin I2C.
 * Llamar solo cuando bmp280_data_ready == TRUE. */
Flag_Typedef BMP280_GetData(int16_t *altitude_cm)
{
    int32_t adc_P = ((int32_t)bmp_data_buf[0] << 12)
                  | ((int32_t)bmp_data_buf[1] << 4)
                  | (bmp_data_buf[2] >> 4);
    int32_t adc_T = ((int32_t)bmp_data_buf[3] << 12)
                  | ((int32_t)bmp_data_buf[4] << 4)
                  | (bmp_data_buf[5] >> 4);

    fine_temperature(adc_T);

    uint32_t p_q248  = compensate_pressure(adc_P);
    float    pres_Pa = (float)(p_q248 >> 8) + ((float)(p_q248 & 0xFF) / 256.0f);
    float    alt_m   = 44330.0f * (1.0f - powf(pres_Pa / 101325.0f, 0.19029f));
    *altitude_cm = (int16_t)(alt_m * 100.0f);

    return TRUE;
}

/* --- Callbacks IT ---------------------------------------------------------- */

void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance != I2C1) {
        return;
    }
    bmp_op = BMP_OP_NONE;
}

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance != I2C1) {
        return;
    }

    if (bmp_op == BMP_OP_STATUS) {
        if ((bmp_status_buf[0] & 0x08) == 0) {
            /* Sensor listo: encadenar lectura de 6 bytes de datos */
            bmp_op = BMP_OP_DATA;
            HAL_I2C_Mem_Read_IT(&hi2c1, BMP280_I2C_ADDR, REG_DATA,
                                 I2C_MEMADD_SIZE_8BIT, bmp_data_buf, 6);
        } else {
            /* Sensor todavia midiendo: liberar bus */
            bmp_op = BMP_OP_NONE;
        }
    } else if (bmp_op == BMP_OP_DATA) {
        bmp_op = BMP_OP_NONE;
        bmp280_data_ready = TRUE;
    }
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance != I2C1) {
        return;
    }
    bmp_op = BMP_OP_NONE;
    HAL_I2C_DeInit(&hi2c1);
    MX_I2C1_Init();
}
