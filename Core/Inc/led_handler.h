#ifndef INC_LED_HANDLER_H_
#define INC_LED_HANDLER_H_

#include "stm32f1xx_hal.h"

typedef enum {
    LED_CONTINUOUS = 0,   /* 100 ms ON / 300 ms OFF */
    LED_DEMAND     = 1    /* 500 ms ON / 400 ms OFF */
} LED_Pattern_t;

/* Decrementado en SysTick_Handler */
extern volatile uint16_t tick_led;

void LED_Init(void);
void LED_SetPattern(LED_Pattern_t pattern);
void LED_Update(void);

#endif /* INC_LED_HANDLER_H_ */
