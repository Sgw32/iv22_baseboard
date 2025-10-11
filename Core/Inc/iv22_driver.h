/* iv22_driver.h - driver for IV-22 VFD (3-digit multiplexed) */
#ifndef IV22_DRIVER_H
#define IV22_DRIVER_H

#include "main.h"

void iv22_init(void);
void iv22_set_value(float v);
void iv22_set_value_nozeros(float v);
void iv22_tick(void); /* call from TIM1 periodic callback */
void iv22_set_pwm_pulse(uint16_t pulse);

#endif /* IV22_DRIVER_H */
