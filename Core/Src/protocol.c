#include "protocol.h"

/* Frame de salida (9 bytes):
 * [0x24] [CH0_H] [CH0_L] [CH1_H] [CH1_L] [ALT_H] [ALT_L] [0x0D] [0x0A] */
void Protocol_BuildTxFrame(uint8_t *buf, uint16_t ch0, uint16_t ch1, int16_t alt_cm)
{
    buf[0] = 0x24;
    buf[1] = (uint8_t)(ch0 >> 8);
    buf[2] = (uint8_t)(ch0 & 0xFF);
    buf[3] = (uint8_t)(ch1 >> 8);
    buf[4] = (uint8_t)(ch1 & 0xFF);
    buf[5] = (uint8_t)((uint16_t)alt_cm >> 8);
    buf[6] = (uint8_t)((uint16_t)alt_cm & 0xFF);
    buf[7] = 0x0D;
    buf[8] = 0x0A;
}
