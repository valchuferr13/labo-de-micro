/* Copiado de SerialTest/Core/Inc/common_def.h sin cambios */
#ifndef INC_COMMON_DEF_H_
#define INC_COMMON_DEF_H_

#include "stm32f1xx_hal.h"

typedef enum {
    TRUE  = 1,
    FALSE = 0
} Flag_Typedef;

typedef struct {
    Flag_Typedef flag_rx;
    uint8_t      datos_rx;
} RxTypedef;

typedef struct {
    RxTypedef          *s_recepcion;
    UART_HandleTypeDef *uart_handler;
} MensajeGenericTypedef;

#endif /* INC_COMMON_DEF_H_ */
