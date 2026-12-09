#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/*
 * 按键硬件（野火指南者原理图）：
 *   K1 -> KEY1 -> PA0
 *   K2 -> KEY2 -> PC13
 *   按键一端经 1K 电阻接 GPIO，另一端接 3V3，带 4.7K 下拉 + 104 滤波
 *   按下 = 高电平(1)，未按下 = 低电平(0)
 */

#define KEY1_GPIO_CLK     RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PORT    GPIOA
#define KEY1_GPIO_PIN     GPIO_Pin_0

#define KEY2_GPIO_CLK     RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PORT    GPIOC
#define KEY2_GPIO_PIN     GPIO_Pin_13

#define KEY_ON            1     /* 按下 */
#define KEY_OFF           0     /* 未按下 */

void KEY_Init(void);
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);

#endif
