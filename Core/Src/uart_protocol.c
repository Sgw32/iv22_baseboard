/* uart_protocol.c - text protocol parser with XOR CRC
   Commands are ASCII lines ending with \n and final byte is XOR CRC (single byte) before \n.
   Example raw bytes: "SETVAL:12.3\x5A\n" where 0x5A is XOR of payload bytes.
*/
#include "uart_protocol.h"
#include "iv22_driver.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static UART_HandleTypeDef *g_huart;
static uint8_t rx_buf[64];
static uint8_t rx_len = 0;

static void process_line(uint8_t *buf, uint8_t len)
{
    if (len < 2) return; /* at least 1 payload + 1 crc */
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len-1; ++i) crc ^= buf[i];
    //if (crc != buf[len-1]) return; /* bad CRC - ignore silently */

    /* null-terminate payload for parsing */
    uint8_t payload_len = len-1;
    if (payload_len >= sizeof(rx_buf)) payload_len = sizeof(rx_buf)-1;
    char payload[64];
    memcpy(payload, buf, payload_len);
    payload[payload_len] = '\0';

    /* simple commands: SETVAL:<float> or SETPWM:<int> */
    if (strncmp(payload, "SETVAL:", 7) == 0) {
        float v = (float)atof(payload + 7);
        iv22_set_value(v);
    } else if (strncmp(payload, "SETPWM:", 7) == 0) {
        int p = atoi(payload + 7);
        if (p < 0) p = 0;
        if (p > 65535) p = 65535;
        iv22_set_pwm_pulse((uint16_t)p);
    }
}

/* RX single-byte callback implemented using HAL UART IRQ by user; to keep self-contained
   we'll install HAL_UART_RxCpltCallback in this file (weak override) */

void uart_protocol_init(UART_HandleTypeDef *huart)
{
    g_huart = huart;
    rx_len = 0;
    /* start receiving first byte via interrupt */
    HAL_UART_Receive_IT(g_huart, rx_buf + rx_len, 1);
}

/* This callback is weak in HAL and gets called when a single byte was received with Rx IT */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != g_huart) return;
    uint8_t b = rx_buf[rx_len];
    rx_len++;
    if (b == '\n') {
        /* process accumulated line (including CRC last byte) */
    	//iv22_set_value(rx_len);
    	process_line(rx_buf, rx_len-1); /* pass without the newline */

        rx_len = 0;
    } else {
        /* continue receiving until newline or overflow */
        if (rx_len >= sizeof(rx_buf)) rx_len = 0; /* drop on overflow */
    }
    /* restart reception for next byte */
    HAL_UART_Receive_IT(g_huart, rx_buf + rx_len, 1);
}
