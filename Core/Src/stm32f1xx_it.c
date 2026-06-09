#include "main.h"
#include "stm32f1xx_it.h"
#include "adc_mod.h"      /* hdma_adc1 */
#include "uart_mod.h"     /* huart1 */
#include "led_handler.h"  /* tick_led */
#include "bmp280.h"       /* hi2c1 */

void NMI_Handler(void)          { while (1); }
void HardFault_Handler(void)    { while (1); }
void MemManage_Handler(void)    { while (1); }
void BusFault_Handler(void)     { while (1); }
void UsageFault_Handler(void)   { while (1); }
void SVC_Handler(void)          {}
void DebugMon_Handler(void)     {}
void PendSV_Handler(void)       {}

void SysTick_Handler(void)
{
    HAL_IncTick();
    if (tick_led > 0) tick_led--;
}

void DMA1_Channel1_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_adc1);
}

void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}

void I2C1_EV_IRQHandler(void)
{
    HAL_I2C_EV_IRQHandler(&hi2c1);
}

void I2C1_ER_IRQHandler(void)
{
    HAL_I2C_ER_IRQHandler(&hi2c1);
}
