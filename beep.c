#include "beep.h"

/**
  * @brief  蜂鸣器 GPIO 初始化：PA8 推挽输出，默认关闭（不响）
  */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 1. 使能 GPIOA 时钟 */
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    /* 2. 配置 PA8 为通用推挽输出，速度 50MHz */
    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    /* 3. 上电默认不响 */
    BEEP_OFF();
}
