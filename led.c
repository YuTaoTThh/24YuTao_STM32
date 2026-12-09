#include "led.h"

/**
  * @brief  RGB 灯 GPIO 初始化：PB5/PB0/PB1 推挽输出，默认全灭
  */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 1. 使能 GPIOB 时钟 */
    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    /* 2. PB5(R) / PB0(G) / PB1(B) 一起配置为推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = LED_R_PIN | LED_G_PIN | LED_B_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* 3. 共阳极，输出高电平 => 全灭 */
    LED_SetColor(LED_OFF);
}

/**
  * @brief  设置 RGB 灯颜色
  * @param  color : LED_RED / LED_GREEN / LED_BLUE / LED_WHITE / LED_OFF
  * @note   共阳极：要点亮的通道输出低电平，熄灭的通道输出高电平
  *         LED_WHITE 即三个通道同时点亮
  */
void LED_SetColor(LedColor_TypeDef color)
{
    switch (color)
    {
        case LED_RED:                                  /* 红 */
            LED_R_ON();  LED_G_OFF(); LED_B_OFF();
            break;
        case LED_GREEN:                                /* 绿 */
            LED_R_OFF(); LED_G_ON();  LED_B_OFF();
            break;
        case LED_BLUE:                                 /* 蓝 */
            LED_R_OFF(); LED_G_OFF(); LED_B_ON();
            break;
        case LED_WHITE:                                /* 白 = 红+绿+蓝 全亮 */
            LED_R_ON();  LED_G_ON();  LED_B_ON();
            break;
        case LED_OFF:                                  /* 全灭 */
        default:
            LED_R_OFF(); LED_G_OFF(); LED_B_OFF();
            break;
    }
}
