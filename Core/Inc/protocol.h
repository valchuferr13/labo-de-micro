#ifndef INC_PROTOCOL_H_
#define INC_PROTOCOL_H_

#include "stm32f1xx_hal.h"

/* Llena buf[9]: 0x24 | CH0_H | CH0_L | CH1_H | CH1_L | ALT_H | ALT_L | 0x0D | 0x0A */
void Protocol_BuildTxFrame(uint8_t *buf, uint16_t ch0, uint16_t ch1, int16_t alt_cm);

#endif /* INC_PROTOCOL_H_ */
