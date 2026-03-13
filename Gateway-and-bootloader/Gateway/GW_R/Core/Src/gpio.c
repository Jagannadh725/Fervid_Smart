/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   This file provides code for the configuration
  *          of all used GPIO pins.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "gpio.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/** Configure pins as
        * Analog
        * Input
        * Output
        * EVENT_OUT
        * EXTI
*/
void MX_GPIO_Init(void)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, T_RST_Pin|SpiReq_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(spi2_cs_GPIO_Port, spi2_cs_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : T_RST_Pin */
  GPIO_InitStruct.Pin = T_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(T_RST_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : T_Busy_Pin */
  GPIO_InitStruct.Pin = T_Busy_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(T_Busy_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : spi2_cs_Pin */
  GPIO_InitStruct.Pin = spi2_cs_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(spi2_cs_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : SpiReq_Pin */
  GPIO_InitStruct.Pin = SpiReq_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(SpiReq_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PA15 */
  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

}

/* USER CODE BEGIN 2 */

void Enable_GPIO_Interrupt(uint32_t GPIO_Pin)
{
    uint32_t exti_line = 1UL << (__builtin_ctz(GPIO_Pin)); // Convert GPIO pin to EXTI line
    EXTI->IMR1 |= exti_line; // Enable EXTI Line for the specific GPIO pin
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn); // Enable NVIC interrupt for EXTI line 10 to 15
}

void Disable_GPIO_Interrupt(uint32_t GPIO_Pin)
{
    uint32_t exti_line = 1UL << (__builtin_ctz(GPIO_Pin)); // Convert GPIO pin to EXTI line
    EXTI->IMR1 &= ~exti_line; // Disable EXTI Line for the specific GPIO pin
    // Check if no other EXTI line (10 to 15) is needed, then disable NVIC IRQ
    if ((EXTI->IMR1 & (EXTI_IMR1_IM10 | EXTI_IMR1_IM11 | EXTI_IMR1_IM12 | EXTI_IMR1_IM13 | EXTI_IMR1_IM14 | EXTI_IMR1_IM15)) == 0) {
        HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);
    }
}
/* USER CODE END 2 */
