#ifndef INC_UART_MOD_H_
#define INC_UART_MOD_H_

#include "stm32f1xx_hal.h"
#include "common_def.h"

#define TX_FRAME_SIZE  9   /* $ CH1_H CH1_L CH2_H CH2_L ALT_H ALT_L CR LF */

extern UART_HandleTypeDef   huart1;
extern volatile Flag_Typedef cmd_flag;
extern volatile uint8_t      cmd;

void UART_Mod_Init(void);
void UART_SendString(const char *str);
void UART_LoadTxFrame(uint8_t *buf, uint8_t len);
void UART_TxProcess(void);

#endif /* INC_UART_MOD_H_ */
