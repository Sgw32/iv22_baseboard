/* uart_protocol.h - simple text protocol with XOR CRC */
#ifndef UART_PROTOCOL_H
#define UART_PROTOCOL_H

#include "main.h"

void uart_protocol_init(UART_HandleTypeDef *huart);

#endif /* UART_PROTOCOL_H */
