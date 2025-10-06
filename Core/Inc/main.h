/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define PWM_DCDC_Pin GPIO_PIN_6
#define PWM_DCDC_GPIO_Port GPIOA
#define VFD_SEGMENT_A_Pin GPIO_PIN_0
#define VFD_SEGMENT_A_GPIO_Port GPIOB
#define VFD_SEGMENT_B_Pin GPIO_PIN_1
#define VFD_SEGMENT_B_GPIO_Port GPIOB
#define VFD_SEGMENT_C_Pin GPIO_PIN_2
#define VFD_SEGMENT_C_GPIO_Port GPIOB
#define VFD_ANODE_2_Pin GPIO_PIN_12
#define VFD_ANODE_2_GPIO_Port GPIOA
#define VFD_SEGMENT_D_Pin GPIO_PIN_3
#define VFD_SEGMENT_D_GPIO_Port GPIOB
#define VFD_SEGMENT_E_Pin GPIO_PIN_4
#define VFD_SEGMENT_E_GPIO_Port GPIOB
#define VFD_SEGMENT_F_Pin GPIO_PIN_5
#define VFD_SEGMENT_F_GPIO_Port GPIOB
#define VFD_SEGMENT_G_Pin GPIO_PIN_6
#define VFD_SEGMENT_G_GPIO_Port GPIOB
#define VFD_SEGMENT_H_Pin GPIO_PIN_7
#define VFD_SEGMENT_H_GPIO_Port GPIOB
#define VFD_ANODE_0_Pin GPIO_PIN_8
#define VFD_ANODE_0_GPIO_Port GPIOB
#define VFD_ANODE_1_Pin GPIO_PIN_9
#define VFD_ANODE_1_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
