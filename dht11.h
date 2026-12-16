#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

/*
 * DHT11 温湿度传感器（奥松电子，单总线）
 * 硬件连接（用户实际接线）：
 *   VCC  -> 3V3        （JP4 第12脚）
 *   GND  -> GND        （JP4 第10脚）
 *   DATA -> PA4        （JP4 第1脚，CS 位置）
 *   ★ 必须在 DATA(PA4) 与 3V3 之间外接一个 4.7K 上拉电阻！
 *     （板上 U16 专用 DHT11 座自带 R71=4.7K，但 JP4 扩展脚没有，需自己焊）
 *
 * 数据格式：一次 40bit，高位先传
 *   湿度整数(8) + 湿度小数(8) + 温度整数(8) + 温度小数(8) + 校验(8)
 *   校验 = 前 4 字节之和的低 8 位
 */

/* ===== 引脚配置：PA4 ===== */
#define DHT11_GPIO_PORT     GPIOA
#define DHT11_GPIO_CLK      RCC_APB2Periph_GPIOA
#define DHT11_GPIO_PIN      GPIO_Pin_4

/* 引脚模式切换：输出(推挽) / 输入(浮空，靠外部上拉拉高) */
#define DHT11_Mode_Out()    do{ GPIO_InitTypeDef g; g.GPIO_Pin=DHT11_GPIO_PIN; \
                                g.GPIO_Mode=GPIO_Mode_Out_PP; g.GPIO_Speed=GPIO_Speed_50MHz; \
                                GPIO_Init(DHT11_GPIO_PORT,&g); }while(0)
#define DHT11_Mode_In()     do{ GPIO_InitTypeDef g; g.GPIO_Pin=DHT11_GPIO_PIN; \
                                g.GPIO_Mode=GPIO_Mode_IN_FLOATING; \
                                GPIO_Init(DHT11_GPIO_PORT,&g); }while(0)

#define DHT11_DATA_OUT_H()  GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_DATA_OUT_L()  GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_DATA_IN()     GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

/* 读取结果结构体 */
typedef struct
{
    uint8_t humidity_int;   /* 湿度整数部分，单位 %RH */
    uint8_t humidity_dec;   /* 湿度小数部分 */
    uint8_t temp_int;       /* 温度整数部分，单位 ℃ */
    uint8_t temp_dec;       /* 温度小数部分 */
} DHT11_Data_TypeDef;

uint8_t DHT11_Init(void);
uint8_t DHT11_ReadData(DHT11_Data_TypeDef *data);  /* 返回 0=成功, 1=失败 */

#endif
