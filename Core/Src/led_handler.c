#include "led_handler.h"
#include "main.h"

/* Decrementado cada ms en SysTick_Handler */
volatile uint16_t tick_led = 0;

/* Tiempos ON/OFF por patron (ms) */
static const uint16_t ON_TIME[2]  = {100, 500};  /* CONTINUOUS, DEMAND */
static const uint16_t OFF_TIME[2] = {300, 400};

static LED_Pattern_t  current_pattern = LED_CONTINUOUS;
static uint8_t        led_state       = 0;  /* 0=apagado, 1=encendido */

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitStruct.Pin   = LED_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_GPIO_PORT, &GPIO_InitStruct);
    /* LED activo bajo -> HIGH = apagado al inicio */
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_SET);
}

void LED_SetPattern(LED_Pattern_t pattern)
{
    current_pattern = pattern;
    /* Reinicia ciclo desde estado apagado */
    led_state = 0;
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_SET);
    tick_led = OFF_TIME[pattern];
}

/* Llamar en el main loop. Cuando tick_led llega a 0, alterna estado. */
void LED_Update(void)
{
    if (tick_led != 0) return;

    if (led_state == 0) {
        /* Encender */
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_RESET);  /* activo bajo */
        led_state = 1;
        tick_led  = ON_TIME[current_pattern];
    } else {
        /* Apagar */
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_SET);
        led_state = 0;
        tick_led  = OFF_TIME[current_pattern];
    }
}
