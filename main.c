#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "key.h"
#include "led.h"
#include "beep.h"
#include "delay.h"
#include "usart.h"
#include "dht11.h"
#include "lcd.h"
#include "font.h"

/*
 * ============================================================
 *  FreeRTOS 主框架（指南者 STM32F103VET6 / 72MHz / ARMCC V5）
 * ------------------------------------------------------------
 *  FreeRTOS 成为主任务调度器，各功能拆成独立子任务并行运行：
 *    Main_Task   : 主任务 —— 初始化硬件、创建所有子任务
 *    Key_Task    : 按键任务 —— K1 控灯亮灭、K2 启停 SOS（含消抖）
 *    Usart_Task  : 串口任务 —— '1' 红灯亮、'2' 灯灭，其它回显
 *    SOS_Task    : 蜂鸣器任务 —— SOS 求救信号（三短三长三短）
 *    DHT11_Task  : 采集任务 —— 每 2 秒读一次温湿度，发队列
 *    LCD_Task    : 显示任务 —— 收队列，屏幕显示温湿度
 *
 *  SysTick 由 FreeRTOS 内核接管（1ms tick）；本工程不再自己定义
 *  SysTick_Handler。任务间延时统一用 vTaskDelay（Delay_a 已封装）。
 *
 *  硬件提醒：DHT11 数据脚 PA4(JP4第1脚) 需外接 4.7K 上拉到 3V3。
 * ============================================================
 */

/* ---------- SOS 时序表（三短三长三短） ---------- */
#define SOS_UNIT_MS     100       /* 时间单位，改这个数整体调快慢 */
#define LED_ON_COLOR    LED_RED   /* K1/串口点亮时用的颜色 */

typedef struct
{
    uint8_t beep_on;   /* 1=响, 0=停 */
    uint8_t units;     /* 持续 units * SOS_UNIT_MS 毫秒 */
} SosStep_TypeDef;

static const SosStep_TypeDef sos_table[] =
{
    {1, 1}, {0, 1},  {1, 1}, {0, 1},  {1, 1}, {0, 3},   /* S: ... */
    {1, 3}, {0, 1},  {1, 3}, {0, 1},  {1, 3}, {0, 3},   /* O: --- */
    {1, 1}, {0, 1},  {1, 1}, {0, 1},  {1, 1}, {0, 7},   /* S: ... */
};
#define SOS_STEP_NUM  (sizeof(sos_table) / sizeof(sos_table[0]))

/* ---------- 全局共享状态（各任务读写，单字节访问天然原子） ---------- */
static volatile uint8_t led_on = 0;    /* 灯开关：受 K1 和串口共同控制 */
static volatile uint8_t sos_on = 0;    /* SOS 开关：受 K2 控制 */

/* DHT11 数据结构队列：采集任务 -> 显示任务 */
static QueueHandle_t g_dht_queue;

/* ---------- 任务优先级与栈深度 ---------- */
#define PRIO_MAIN     4
#define PRIO_KEY      3
#define PRIO_USART    3
#define PRIO_DHT11    2
#define PRIO_LCD      2
#define PRIO_SOS      2

#define STK_MAIN      256
#define STK_KEY       256
#define STK_USART     256
#define STK_DHT11     256
#define STK_LCD       512
#define STK_SOS       256

/* ---------- 任务函数声明 ---------- */
static void Main_Task(void *pvParameters);
static void Key_Task(void *pvParameters);
static void Usart_Task(void *pvParameters);
static void SOS_Task(void *pvParameters);
static void DHT11_Task(void *pvParameters);
static void LCD_Task(void *pvParameters);

/* ============================================================
 *  main：只做最少初始化，创建主任务，启动 FreeRTOS 调度器
 * ============================================================ */
int main(void)
{
    /* 创建主任务（优先级最高），其余硬件初始化都在主任务里做 */
    xTaskCreate(Main_Task, "Main", STK_MAIN, NULL, PRIO_MAIN, NULL);

    /* 启动调度器：从此 FreeRTOS 接管，main 不再返回 */
    vTaskStartScheduler();

    /* 正常情况下不会执行到这里（堆空间不足时才会） */
    while (1);
}

/* ============================================================
 *  主任务：初始化全部硬件，创建所有子任务，然后进入空循环
 * ============================================================ */
static void Main_Task(void *pvParameters)
{
    (void)pvParameters;

    /* ---- 硬件初始化（此时调度器已运行，Delay_a 走 vTaskDelay） ---- */
    LED_Init();
    BEEP_Init();
    KEY_EXTI_Init();
    USART1_Init(USART1_BAUDRATE);
    LCD_Init();
    DHT11_Init();

    /* 上电默认全关 */
    led_on = 0;
    sos_on = 0;
    LED_SetColor(LED_OFF);
    BEEP_OFF();

    /* 屏幕静态标题 */
    LCD_Clear(LCD_COLOR_BLACK);
    LCD_ShowString(16, 20, "DHT11 Monitor", LCD_COLOR_GREEN, LCD_COLOR_BLACK);

    /* 串口上电提示 */
    USART1_SendString("reset\r\n");
    USART1_SendString("FreeRTOS init done\r\n");

    /* 创建 DHT11 数据队列：容量 3 个结构体 */
    g_dht_queue = xQueueCreate(3, sizeof(DHT11_Data_TypeDef));

    /* ---- 创建 5 个子任务 ---- */
    xTaskCreate(Key_Task,    "Key",    STK_KEY,    NULL, PRIO_KEY,   NULL);
    xTaskCreate(Usart_Task,  "Usart",  STK_USART,  NULL, PRIO_USART, NULL);
    xTaskCreate(DHT11_Task,  "DHT11",  STK_DHT11,  NULL, PRIO_DHT11, NULL);
    xTaskCreate(LCD_Task,    "LCD",    STK_LCD,    NULL, PRIO_LCD,   NULL);
    xTaskCreate(SOS_Task,    "SOS",    STK_SOS,    NULL, PRIO_SOS,   NULL);

    /* 主任务完成使命后周期让出 CPU（可在此放系统监控等） */
    while (1)
    {
        vTaskDelay(1000);
    }
}

/* ============================================================
 *  按键任务：K1 控灯、K2 控 SOS，含软件消抖
 *  ISR 只置原始事件标志，消抖确认在这里做（任务里可安全延时）
 * ============================================================ */
static void Key_Task(void *pvParameters)
{
    (void)pvParameters;

    while (1)
    {
        /* ---- K1：切换灯 亮 / 灭 ---- */
        if (g_key1_event)
        {
            g_key1_event = 0;                    /* 清标志 */
            Delay_a(KEY_HOLD_MS);                /* 确认时间（任务延时，安全） */
            if (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
            {
                while (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
                {
                    vTaskDelay(10);              /* 等松开，防长按重复触发 */
                }
                led_on = !led_on;
                LED_SetColor(led_on ? LED_ON_COLOR : LED_OFF);
            }
        }

        /* ---- K2：切换 SOS 启动 / 关闭 ---- */
        if (g_key2_event)
        {
            g_key2_event = 0;
            Delay_a(KEY_HOLD_MS);
            if (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
            {
                while (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
                {
                    vTaskDelay(10);
                }
                sos_on = !sos_on;
                if (sos_on == 0)
                {
                    BEEP_OFF();                  /* 关闭时立即停声 */
                }
            }
        }

        vTaskDelay(10);                          /* 让出 CPU */
    }
}

/* ============================================================
 *  串口任务：'1' 红灯亮、'2' 灯灭，其它回显
 * ============================================================ */
static void Usart_Task(void *pvParameters)
{
    (void)pvParameters;

    while (1)
    {
        if (g_usart_rx_done)
        {
            if (g_usart_rx_len == 1 && g_usart_rx_buf[0] == '1')
            {
                led_on = 1;                      /* 与 K1 共用状态 */
                LED_SetColor(LED_RED);
                USART1_SendString("CMD 1: LED RED ON\r\n");
            }
            else if (g_usart_rx_len == 1 && g_usart_rx_buf[0] == '2')
            {
                led_on = 0;
                LED_SetColor(LED_OFF);
                USART1_SendString("CMD 2: LED OFF\r\n");
            }
            else
            {
                USART1_SendString((const char *)g_usart_rx_buf);   /* 回显 */
                USART1_SendString("\r\n");
            }

            g_usart_rx_len  = 0;
            g_usart_rx_done = 0;
        }
        vTaskDelay(10);
    }
}

/* ============================================================
 *  SOS 任务：三短三长三短，独立任务播放，K2 关闭随时响应
 * ============================================================ */
static void SOS_Task(void *pvParameters)
{
    uint8_t step = 0;
    (void)pvParameters;

    while (1)
    {
        if (sos_on)
        {
            if (sos_table[step].beep_on)
            {
                BEEP_ON();
            }
            else
            {
                BEEP_OFF();
            }

            /* 播放延时：每步走完检查一次 sos_on，K2 关闭后立即停 */
            vTaskDelay((uint16_t)sos_table[step].units * SOS_UNIT_MS);

            if (sos_on)
            {
                step++;
                if (step >= SOS_STEP_NUM)
                {
                    step = 0;                    /* 一轮结束，从头循环 */
                }
            }
            else
            {
                BEEP_OFF();
                step = 0;                        /* 下次启动从头播放 */
            }
        }
        else
        {
            BEEP_OFF();
            vTaskDelay(50);                      /* 关闭时低频轮询，省 CPU */
        }
    }
}

/* ============================================================
 *  DHT11 采集任务：每 2 秒读一次，成功后发队列给显示任务
 * ============================================================ */
static void DHT11_Task(void *pvParameters)
{
    DHT11_Data_TypeDef data;
    (void)pvParameters;

    /* 上电后等待传感器稳定（说明书要求 2 秒） */
    vTaskDelay(2000);

    while (1)
    {
        if (DHT11_ReadData(&data) == 0)
        {
            /* 发送给 LCD 任务（队列满则覆盖等待 0 tick） */
            xQueueSend(g_dht_queue, &data, 0);
        }
        else
        {
            /* 读取失败也发一条全 0xFF 的"错误帧" */
            data.humidity_int = 0xFF;
            data.temp_int     = 0xFF;
            xQueueSend(g_dht_queue, &data, 0);
        }

        vTaskDelay(2000);                        /* 采样间隔 >= 2s */
    }
}

/* ============================================================
 *  屏幕显示任务：阻塞等队列，收到温湿度后刷新屏幕 + 串口打印
 * ============================================================ */
static void LCD_Task(void *pvParameters)
{
    DHT11_Data_TypeDef data;
    (void)pvParameters;

    while (1)
    {
        if (xQueueReceive(g_dht_queue, &data, portMAX_DELAY) == pdTRUE)
        {
            if (data.temp_int == 0xFF)            /* 错误帧 */
            {
                LCD_ShowString(16, 160, "DHT11 ERROR   ", LCD_COLOR_RED, LCD_COLOR_BLACK);
                USART1_SendString("DHT11 read error\r\n");
            }
            else
            {
                /* 屏幕显示中文温湿度 */
                LCD_ShowHZ(16, 60, FONT_CN_INDEX_WEN, LCD_COLOR_CYAN, LCD_COLOR_BLACK);
                LCD_ShowHZ(36, 60, FONT_CN_INDEX_DU,  LCD_COLOR_CYAN, LCD_COLOR_BLACK);
                LCD_ShowChar(58, 65, ':', LCD_COLOR_WHITE, LCD_COLOR_BLACK);
                {
                    char buf[4];
                    buf[0] = '0' + data.temp_int / 10;
                    buf[1] = '0' + data.temp_int % 10;
                    buf[2] = 'C';
                    buf[3] = '\0';
                    LCD_ShowString(72, 65, buf, LCD_COLOR_YELLOW, LCD_COLOR_BLACK);
                }

                LCD_ShowHZ(16, 110, FONT_CN_INDEX_SHI, LCD_COLOR_CYAN, LCD_COLOR_BLACK);
                LCD_ShowHZ(36, 110, FONT_CN_INDEX_DU,  LCD_COLOR_CYAN, LCD_COLOR_BLACK);
                LCD_ShowChar(58, 115, ':', LCD_COLOR_WHITE, LCD_COLOR_BLACK);
                {
                    char buf[4];
                    buf[0] = '0' + data.humidity_int / 10;
                    buf[1] = '0' + data.humidity_int % 10;
                    buf[2] = '%';
                    buf[3] = '\0';
                    LCD_ShowString(72, 115, buf, LCD_COLOR_YELLOW, LCD_COLOR_BLACK);
                }

                /* 串口同步打印，方便验证 */
                USART1_SendString("Temp:");
                USART1_SendByte('0' + data.temp_int / 10);
                USART1_SendByte('0' + data.temp_int % 10);
                USART1_SendString("C  Humi:");
                USART1_SendByte('0' + data.humidity_int / 10);
                USART1_SendByte('0' + data.humidity_int % 10);
                USART1_SendString("%\r\n");
            }
        }
    }
}

/************************ (C) COPYRIGHT Fire ********************END OF FILE****/
