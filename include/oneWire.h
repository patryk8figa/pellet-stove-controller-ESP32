#pragma once

#include <stdint.h>
#include "driver/uart.h"
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OW_UART_NUM     UART_NUM_2
#define OW_GPIO_PIN     GPIO_NUM_17

void OW_Init(void);
uint8_t OW_Reset(void);
void OW_WriteBit(uint8_t bit);
uint8_t OW_ReadBit(void);
void OW_WriteByte(uint8_t byte);
uint8_t OW_ReadByte(void);
uint8_t OW_CRC8(const uint8_t *data, uint8_t len);

#ifdef __cplusplus
}
#endif