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
    if (len < 4) return; /* need at least "A*00" */

    /* find '*' separator */
    char *star = memchr(buf, '*', len);
    if (!star) return; /* no CRC marker */

    uint8_t payload_len = star - (char*)buf;
    if (payload_len == 0 || payload_len >= sizeof(rx_buf)) return;

    /* parse ASCII HEX CRC */
    if ((star + 2) >= (char*)buf + len) return; /* incomplete CRC */
    uint8_t crc_given = 0;
    for (int i = 0; i < 2; ++i) {
        char c = star[1 + i];
        if (c >= '0' && c <= '9') crc_given = (crc_given << 4) | (c - '0');
        else if (c >= 'A' && c <= 'F') crc_given = (crc_given << 4) | (c - 'A' + 10);
        else if (c >= 'a' && c <= 'f') crc_given = (crc_given << 4) | (c - 'a' + 10);
        else return; /* invalid char */
    }

    /* compute XOR CRC of payload */
    uint8_t crc_calc = 0;
    for (uint8_t i = 0; i < payload_len; ++i) crc_calc ^= buf[i];

    if (crc_calc != crc_given) {
        /* bad CRC — silently ignore or log error */
    	//iv22_set_value(crc_given);
        return;
    }

    /* make payload null-terminated for parsing */
    char payload[64];
    if (payload_len >= sizeof(payload)) payload_len = sizeof(payload)-1;
    memcpy(payload, buf, payload_len);
    payload[payload_len] = '\0';

    /* commands: SETVAL:<float> or SETPWM:<int> */
    if (strncmp(payload, "SETVAL:", 7) == 0) {
        float v = (float)atof(payload + 7);
        iv22_set_value(v);
    }
    else if (strncmp(payload, "SETVNZ:", 7) == 0) {
        float v = (float)atof(payload + 7);
        iv22_set_value_nozeros(v);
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
