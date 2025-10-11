/* iv22_driver.c - simple IV-22 VFD driver for 3 multiplexed digits */
#include "iv22_driver.h"
#include <string.h>

extern TIM_HandleTypeDef htim3;

/* Segment mapping: bit0=A bit1=B bit2=C bit3=D bit4=E bit5=F bit6=G bit7=H(dot) */
static const uint8_t digits_seg_map[10] = {
    /*0*/ 0b01110111,
    /*1*/ 0b00100100,
    /*2*/ 0b01011101,
    /*3*/ 0b01101101,
    /*4*/ 0b00101110,
    /*5*/ 0b01101011,
    /*6*/ 0b01111011,
    /*7*/ 0b00100101,
    /*8*/ 0b01111111,
    /*9*/ 0b01101111
};

static uint8_t display_digits[3]; /* segments for each digit */
static uint8_t active_anode = 0;
static uint16_t current_value = 0.0f;

/* helper to set segment pins according to a byte */
static void set_segments(uint8_t seg)
{
    HAL_GPIO_WritePin(VFD_SEGMENT_A_GPIO_Port, VFD_SEGMENT_A_Pin, (seg & 0x01) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_SEGMENT_B_GPIO_Port, VFD_SEGMENT_B_Pin, (seg & 0x02) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_SEGMENT_C_GPIO_Port, VFD_SEGMENT_C_Pin, (seg & 0x04) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_SEGMENT_D_GPIO_Port, VFD_SEGMENT_D_Pin, (seg & 0x08) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_SEGMENT_E_GPIO_Port, VFD_SEGMENT_E_Pin, (seg & 0x10) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_SEGMENT_F_GPIO_Port, VFD_SEGMENT_F_Pin, (seg & 0x20) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_SEGMENT_G_GPIO_Port, VFD_SEGMENT_G_Pin, (seg & 0x40) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_SEGMENT_H_GPIO_Port, VFD_SEGMENT_H_Pin, (seg & 0x80) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

static void set_anodes(uint8_t anode)
{
    HAL_GPIO_WritePin(VFD_ANODE_0_GPIO_Port, VFD_ANODE_0_Pin, (anode & 0x01) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_ANODE_1_GPIO_Port, VFD_ANODE_1_Pin, (anode & 0x02) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(VFD_ANODE_2_GPIO_Port, VFD_ANODE_2_Pin, (anode & 0x04) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void iv22_init(void)
{
    memset(display_digits, 0, sizeof(display_digits));
    active_anode = 0;
    current_value = 0.0f;
    /* ensure segments off */
    set_segments(123);
    set_anodes(0); /* all off */
}

/* convert float to 3-digit display with optional decimal dot on middle */
void iv22_set_value(float v)
{
    current_value = v;

    int d2 = (current_value / 100) % 10; /* leftmost digit for our 3-digit window */
    int d1 = (current_value / 10) % 10;  /* middle */
    int d0 = current_value % 10;         /* rightmost */

    /* We'll display as D2 . D1 D0 (dot on anode 1) to show one decimal */
    display_digits[0] = digits_seg_map[d2];
    display_digits[1] = digits_seg_map[d1]; /* dot on middle digit */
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
    //set_anodes(0);
    /* set segments for active anode */
    set_segments(display_digits[active_anode]);
    /* enable current anode */
    set_anodes((uint8_t)(1<<active_anode));
    /* advance */
    active_anode++;
    if (active_anode >= 3) active_anode = 0;
}
