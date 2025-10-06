/* iv22_driver.c - simple IV-22 VFD driver for 3 multiplexed digits */
#include "iv22_driver.h"
#include <string.h>

extern TIM_HandleTypeDef htim3;

/* Segment mapping: bit0=A bit1=B bit2=C bit3=D bit4=E bit5=F bit6=G bit7=H(dot) */
static const uint8_t digits_seg_map[10] = {
    /*0*/ 0b00111111,
    /*1*/ 0b00000110,
    /*2*/ 0b01011011,
    /*3*/ 0b01001111,
    /*4*/ 0b01100110,
    /*5*/ 0b01101101,
    /*6*/ 0b01111101,
    /*7*/ 0b00000111,
    /*8*/ 0b01111111,
    /*9*/ 0b01101111
};

static uint8_t display_digits[3]; /* segments for each digit */
static uint8_t active_anode = 0;
static float current_value = 0.0f;

/* helper to set segment pins according to a byte */
static void set_segments(uint8_t seg)
{
    HAL_GPIO_WritePin(VFD_SEGMENT_A_GPIO_Port, VFD_SEGMENT_A_Pin, (seg & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_SEGMENT_B_GPIO_Port, VFD_SEGMENT_B_Pin, (seg & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_SEGMENT_C_GPIO_Port, VFD_SEGMENT_C_Pin, (seg & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_SEGMENT_D_GPIO_Port, VFD_SEGMENT_D_Pin, (seg & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_SEGMENT_E_GPIO_Port, VFD_SEGMENT_E_Pin, (seg & 0x10) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_SEGMENT_F_GPIO_Port, VFD_SEGMENT_F_Pin, (seg & 0x20) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_SEGMENT_G_GPIO_Port, VFD_SEGMENT_G_Pin, (seg & 0x40) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_SEGMENT_H_GPIO_Port, VFD_SEGMENT_H_Pin, (seg & 0x80) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void set_anodes(uint8_t anode)
{
    /* Anodes: 0,1,2 -> VFD_ANODE_0_Pin, VFD_ANODE_1_Pin, VFD_ANODE_2_Pin */
    HAL_GPIO_WritePin(VFD_ANODE_0_GPIO_Port, VFD_ANODE_0_Pin, (anode == 0) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_ANODE_1_GPIO_Port, VFD_ANODE_1_Pin, (anode == 1) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VFD_ANODE_2_GPIO_Port, VFD_ANODE_2_Pin, (anode == 2) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void iv22_init(void)
{
    memset(display_digits, 0, sizeof(display_digits));
    active_anode = 0;
    current_value = 0.0f;
    /* ensure segments off */
    set_segments(0);
    set_anodes(255); /* all off */
}

/* convert float to 3-digit display with optional decimal dot on middle */
void iv22_set_value(float v)
{
    current_value = v;
    /* simple formatting: allow values 0.0 .. 999.9, show one decimal on middle digit */
    int scaled = (int)(v * 10.0f + 0.5f);
    if (scaled < 0) scaled = 0;
    if (scaled > 9999) scaled = 9999;

    int hundreds = (scaled / 1000); /* left digit if any (for values >=100.0) - rarely used */
    int d2 = (scaled / 100) % 10; /* leftmost digit for our 3-digit window */
    int d1 = (scaled / 10) % 10;  /* middle */
    int d0 = scaled % 10;         /* rightmost */

    /* We'll display as D2 . D1 D0 (dot on anode 1) to show one decimal */
    display_digits[0] = digits_seg_map[d2];
    display_digits[1] = digits_seg_map[d1] | 0x80; /* dot on middle digit */
    display_digits[2] = digits_seg_map[d0];
}

void iv22_set_pwm_pulse(uint16_t pulse)
{
    /* pulse applied to TIM3 CH1 CCR */
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
}

/* called frequently (TIM1 ISR) to rotate anodes */
void iv22_tick(void)
{
    /* turn off all anodes first to avoid ghosting */
    set_anodes(255);
    /* set segments for active anode */
    set_segments(display_digits[active_anode]);
    /* enable current anode */
    set_anodes(active_anode);
    /* advance */
    active_anode++;
    if (active_anode >= 3) active_anode = 0;
}
