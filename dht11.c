#include "dht11.h"
#include "delay.h"

/*
 * DHT11 单总线驱动（数据脚 PA4）
 * 时序依据：奥松 DHT11 说明书 2022-12 版 表6/表7
 *   起始信号：主机拉低 18~30ms，再释放
 *   响应信号：传感器拉低 83us + 拉高 87us
 *   数据位 0：50~58us 低 + 23~27us 高
 *   数据位 1：50~58us 低 + 68~74us 高
 *   判 0/1 方法：等低电平结束后延时 40us 再读，仍为高=1，已变低=0
 */

/**
  * @brief  初始化 DHT11 数据脚（PA4），默认输出高（总线空闲）
  */
uint8_t DHT11_Init(void)
{
    /* 先配置为推挽输出并置高 */
    DHT11_Mode_Out();
    DHT11_DATA_OUT_H();
    return 0;
}

/**
  * @brief  主机发送起始信号并等待 DHT11 响应
  * @retval 0=响应成功, 1=无响应
  */
static uint8_t DHT11_Start(void)
{
    uint16_t timeout;

    /* 1. 主机拉低至少 18ms（这里 20ms） */
    DHT11_Mode_Out();
    DHT11_DATA_OUT_L();
    Delay_a(20);

    /* 2. 释放总线：切输入，靠外部 4.7K 上拉拉高，等待 20~40us */
    DHT11_Mode_In();
    Delay_us(30);

    /* 3. 等待 DHT11 拉低响应（约 83us），超时则认为无响应 */
    timeout = 0;
    while (DHT11_DATA_IN() == 1)
    {
        Delay_us(1);
        if (++timeout > 100) return 1;   /* 等响应低电平超时 */
    }

    /* 4. 等待响应低电平结束（DHT11 拉高约 87us），超时失败 */
    timeout = 0;
    while (DHT11_DATA_IN() == 0)
    {
        Delay_us(1);
        if (++timeout > 200) return 1;   /* 等低电平结束超时 */
    }

    /* 5. 等待响应高电平结束，随后进入数据位 */
    timeout = 0;
    while (DHT11_DATA_IN() == 1)
    {
        Delay_us(1);
        if (++timeout > 200) return 1;   /* 等高电平结束超时 */
    }

    return 0;   /* 响应成功，接下来直接是 40bit 数据 */
}

/**
  * @brief  读取一个字节（8bit，高位先传）
  */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i, byte = 0;
    uint16_t timeout;

    for (i = 0; i < 8; i++)
    {
        /* 等数据位的低电平（50~58us）结束 */
        timeout = 0;
        while (DHT11_DATA_IN() == 0)
        {
            Delay_us(1);
            if (++timeout > 100) break;
        }

        /* 低电平结束后延时 40us 再采样：
         * 0 的高电平只有 24~27us，此时已变低；
         * 1 的高电平有 68~74us，此时仍为高 */
        Delay_us(40);

        byte <<= 1;
        if (DHT11_DATA_IN() == 1)
        {
            byte |= 1;
        }

        /* 若是"1"，还需等剩余高电平结束，避免影响下一位 */
        timeout = 0;
        while (DHT11_DATA_IN() == 1)
        {
            Delay_us(1);
            if (++timeout > 100) break;
        }
    }
    return byte;
}

/**
  * @brief  读取一次温湿度（完整 40bit + 校验）
  * @param  data : 存放解析结果的结构体
  * @retval 0=成功, 1=失败（无响应或校验错误）
  */
uint8_t DHT11_ReadData(DHT11_Data_TypeDef *data)
{
    uint8_t buf[5];
    uint8_t i;

    if (DHT11_Start() != 0)
    {
        return 1;   /* 传感器无响应 */
    }

    /* 连续读 5 字节：湿度整数/湿度小数/温度整数/温度小数/校验 */
    for (i = 0; i < 5; i++)
    {
        buf[i] = DHT11_ReadByte();
    }

    /* 校验：前 4 字节之和低 8 位应等于第 5 字节 */
    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
    {
        return 1;   /* 校验失败，舍弃本次数据 */
    }

    data->humidity_int = buf[0];
    data->humidity_dec = buf[1];
    data->temp_int     = buf[2];
    data->temp_dec     = buf[3];

    return 0;   /* 成功 */
}
