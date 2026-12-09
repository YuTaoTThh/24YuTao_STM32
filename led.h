#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

/*
 * RGB 三色灯硬件（野火指南者原理图）：
 *   D3 RGBLED_5MM，共阳接法：公共端接 3V3
 *   LED_R -> PB5，限流电阻 R26(470R)
 *   LED_G -> PB0，限流电阻 R24(330R)
 *   LED_B -> PB1，限流电阻 R44(100R)
 *   共阳 => 引脚输出低电平点亮，高电平熄灭
 */

#define LED_GPIO_CLK      RCC_APB2Periph_GPIOB
#define LED_R_PORT        GPIOB
#define LED_G_PORT        GPIOB
#define LED_B_PORT        GPIOB
#define LED_R_PIN         GPIO_Pin_5
#define LED_G_PIN         GPIO_Pin_0
#define LED_B_PIN         GPIO_Pin_1

/* 共阳：低电平亮，高电平灭 */
#define LED_R_ON()        GPIO_ResetBits(LED_R_PORT, LED_R_PIN)
#define LED_R_OFF()       GPIO_SetBits(LED_R_PORT, LED_R_PIN)
#define LED_G_ON()        GPIO_ResetBits(LED_G_PORT, LED_G_PIN)
#define LED_G_OFF()       GPIO_SetBits(LED_G_PORT, LED_G_PIN)
#define LED_B_ON()        GPIO_ResetBits(LED_B_PORT, LED_B_PIN)
#define LED_B_OFF()       GPIO_SetBits(LED_B_PORT, LED_B_PIN)

/* 颜色枚举：WHITE = 红绿蓝同时点亮 */
typedef enum
{
    LED_OFF = 0,
    LED_RED,
    LED_GREEN,
    LED_BLUE,
    LED_WHITE
} LedColor_TypeDef;

void LED_Init(void);
void LED_SetColor(LedColor_TypeDef color);

#endif
