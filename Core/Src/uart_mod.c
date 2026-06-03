#include "uart_mod.h"
#include "main.h"
#include <string.h>

UART_HandleTypeDef   huart1;

volatile Flag_Typedef cmd_flag = FALSE;
volatile uint8_t      cmd      = 0;

/* --- TX ------------------------------------------------------------------ */
static uint8_t        tx_buf[TX_FRAME_SIZE];
static uint8_t        tx_len    = 0;
static Flag_Typedef   tx_ready  = TRUE;
static Flag_Typedef   tx_pending = FALSE;

/* --- RX parser ----------------------------------------------------------- */
typedef enum { P_IDLE, P_WAIT_MODE, P_WAIT_CR, P_WAIT_LF } ParserState_t;

static ParserState_t  parser_state = P_IDLE;
static uint8_t        parser_mode  = 0;
static uint8_t        rx_byte      = 0;  /* buffer de 1 byte para Receive_IT */

static void MX_USART1_Init(void)
{
    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = 115200;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK) Error_Handler();
}

static void feed_parser(uint8_t byte)
{
    switch (parser_state) {
        case P_IDLE:
            if (byte == '$') {
            	parser_state = P_WAIT_MODE;
            }
            break;
        case P_WAIT_MODE:
            if (byte == 'C' || byte == 'D' || byte == 'P') {
                parser_mode  = byte;
                parser_state = P_WAIT_CR;
            } else {
                parser_state = P_IDLE;
            }
            break;
        case P_WAIT_CR:
            parser_state = (byte == 0x0D) ? P_WAIT_LF : P_IDLE;
            break;
        case P_WAIT_LF:
            if (byte == 0x0A) {
                cmd      = parser_mode;
                cmd_flag = TRUE;
            }
            parser_state = P_IDLE;
            break;
    }
}

/* -------------------------------------------------------------------------- */

void UART_Mod_Init(void)
{
    MX_USART1_Init();
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

/* Transmision bloqueante, solo para el mensaje de bienvenida */
void UART_SendString(const char *str)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)str, (uint16_t)strlen(str), 1000);
}

/* Carga el frame de 9 bytes para envio no bloqueante */
void UART_LoadTxFrame(uint8_t *buf, uint8_t len)
{
    if (len > TX_FRAME_SIZE) len = TX_FRAME_SIZE;
    for (uint8_t i = 0; i < len; i++) tx_buf[i] = buf[i];
    tx_len     = len;
    tx_pending = TRUE;
}

/* Llamar en el main loop: envía si hay datos y el periferico está libre */
void UART_TxProcess(void)
{
    if (tx_pending == TRUE && tx_ready == TRUE) {
        if (HAL_UART_Transmit_IT(&huart1, tx_buf, tx_len) == HAL_OK) {
            tx_ready   = FALSE;
            tx_pending = FALSE;
        }
    }
}

/* -------------------------------------------------------------------------- */

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    (void)huart;
    tx_ready = TRUE;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    (void)huart;
    feed_parser(rx_byte);
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);   /* re-arma recepcion */
}
