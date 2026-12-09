#include "key.h"
#include "delay.h"

/**
  * @brief  按键 GPIO 初始化：PA0(KEY1) / PC13(KEY2) 浮空输入
  * @note   外部已有 4.7K 下拉，故用浮空输入即可
  */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = KEY1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
  * @brief  按键扫描（含软件消抖）
  * @param  GPIOx / GPIO_Pin : 要检测的按键端口和引脚
  * @retval KEY_ON(1)=按键按下，KEY_OFF(0)=未按下
  * @note   不使用定时器，消抖用软件延时 Delay_a() 实现
  */
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON)
    {
        Delay_a(20);                                  /* 延时 20ms 消抖 */
        if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON)
        {
            /* 等待按键松开，避免一次长按重复触发 */
            while (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON);
            return KEY_ON;
        }
    }
    return KEY_OFF;
}
