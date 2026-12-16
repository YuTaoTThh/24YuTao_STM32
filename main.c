#include "stm32f10x.h"
#include "key.h"
#include "led.h"
#include "beep.h"
#include "delay.h"
#include "usart.h"
#include "dht11.h"
#include "lcd.h"
#include "font.h"

/*
 * 灯的节奏改用 SysTick 精准定时器（Delay_Init/Delay_a 基于内核 SysTick，1ms 精准时基）
 *
 * 串口 USART1(PA9/PA10) 115200-8-N-1：
 *   上电/按 RESET 复位后发送 "reset"
 *   电脑发 '1' -> 红灯亮；发 '2' -> 灯灭；其它内容原样回显
 *
 * K1(PA0/EXTI0)：按一下灯亮，再按一下灯灭（与串口命令共用灯状态）
 * K2(PC13/EXTI13)：按一下启动 SOS（三短三长三短），再按一下关闭
 * 按键与串口接收用中断；SOS/消抖节奏用 SysTick 精准延时
 *
 * DHT11(PA4)：每 2 秒读一次温湿度，显示在 3.2寸 ILI9341 屏幕上（中文）
 *   ★ PA4(JP4第1脚) 需外接 4.7K 上拉到 3V3
 */

/* 时间单位（毫秒）。改这一个数就能整体调快/调慢 SOS 节奏 */
#define SOS_UNIT_MS     100

/* K1 点亮时用的颜色：想要白光就改成 LED_WHITE */
#define LED_ON_COLOR    LED_RED

/* 时序表：每一项 = {响或停, 持续多少个时间单位} */
typedef struct
{
    uint8_t beep_on;   /* 1=响, 0=停 */
    uint8_t units;     /* 持续时间 = units * SOS_UNIT_MS */
} SosStep_TypeDef;

static const SosStep_TypeDef sos_table[] =
{
    /* S：三短 ... */
    {1, 1}, {0, 1},
    {1, 1}, {0, 1},
    {1, 1}, {0, 3},        /* 字母间隔 3 单位 */

    /* O：三长 --- */
    {1, 3}, {0, 1},
    {1, 3}, {0, 1},
    {1, 3}, {0, 3},        /* 字母间隔 3 单位 */

    /* S：三短 ... */
    {1, 1}, {0, 1},
    {1, 1}, {0, 1},
    {1, 1}, {0, 7},        /* 一轮结束停 7 单位，再循环 */
};

#define SOS_STEP_NUM  (sizeof(sos_table) / sizeof(sos_table[0]))

/* 状态变量（主循环独占，中断不直接改这些） */
static uint8_t led_on  = 0;    /* 灯开关：0=灭，1=亮，上电默认灭 */
static uint8_t sos_on  = 0;    /* SOS 开关：0=关，1=开，上电默认关 */
static uint8_t step    = 0;    /* 当前播放到时序表的第几步 */

/* DHT11 采集时间戳（毫秒，用 SysTick） */
static uint32_t dht11_last_time = 0;

/**
  * @brief  在屏幕上显示温湿度（中文）
  * @note   布局：第1行"温度:xxC"，第2行"湿度:xx%"
  */
static void LCD_ShowDHT11(uint8_t humi, uint8_t temp)
{
    char buf[4];

    /* ---- 第 1 行：温度 ---- */
    LCD_ShowHZ(16, 60, FONT_CN_INDEX_WEN, LCD_COLOR_CYAN, LCD_COLOR_BLACK);  /* 温 */
    LCD_ShowHZ(36, 60, FONT_CN_INDEX_DU,  LCD_COLOR_CYAN, LCD_COLOR_BLACK);  /* 度 */
    LCD_ShowChar(58, 65, ':', LCD_COLOR_WHITE, LCD_COLOR_BLACK);

    buf[0] = '0' + temp / 10;   /* 十位 */
    buf[1] = '0' + temp % 10;   /* 个位 */
    buf[2] = 'C';               /* 摄氏度符号用 C 代替 */
    buf[3] = '\0';
    LCD_ShowString(72, 65, buf, LCD_COLOR_YELLOW, LCD_COLOR_BLACK);

    /* ---- 第 2 行：湿度 ---- */
    LCD_ShowHZ(16, 110, FONT_CN_INDEX_SHI, LCD_COLOR_CYAN, LCD_COLOR_BLACK); /* 湿 */
    LCD_ShowHZ(36, 110, FONT_CN_INDEX_DU,  LCD_COLOR_CYAN, LCD_COLOR_BLACK); /* 度 */
    LCD_ShowChar(58, 115, ':', LCD_COLOR_WHITE, LCD_COLOR_BLACK);

    buf[0] = '0' + humi / 10;
    buf[1] = '0' + humi % 10;
    buf[2] = '%';
    buf[3] = '\0';
    LCD_ShowString(72, 115, buf, LCD_COLOR_YELLOW, LCD_COLOR_BLACK);
}

/**
  * @brief  处理按键事件：只有事件标志为 1 时才翻转对应状态
  * @note   事件标志由外部中断置 1，这里读取后立刻清 0，保证一次按下只处理一次
  */
static void KEY_Process(void)
{
    /* ---- K1：切换灯 亮 / 灭 ---- */
    if (g_key1_event)
    {
        g_key1_event = 0;                       /* 清事件，防重复处理 */
        led_on = !led_on;                       /* 状态翻转 */
        LED_SetColor(led_on ? LED_ON_COLOR : LED_OFF);
    }

    /* ---- K2：切换 SOS 启动 / 关闭 ---- */
    if (g_key2_event)
    {
        g_key2_event = 0;                       /* 清事件，防重复处理 */
        sos_on = !sos_on;                       /* 状态翻转 */
        if (sos_on == 0)
        {
            BEEP_OFF();                         /* 关闭时立即停声 */
            step = 0;                           /* 下次启动从头播放 */
        }
    }
}

/**
  * @brief  处理串口接收的一帧数据
  * @note   收到字符 '1' -> 红灯亮；'2' -> 灯灭；其它内容原样回显
  *         一帧以回车/换行结束（由 usart.c 的中断判定）
  */
static void USART_Process(void)
{
    if (g_usart_rx_done)
    {
        /* 单字符命令：'1' 红灯亮，'2' 灯灭 */
        if (g_usart_rx_len == 1 && g_usart_rx_buf[0] == '1')
        {
            led_on = 1;                         /* 与 K1 共用状态，保持一致 */
            LED_SetColor(LED_RED);              /* 红灯亮 */
            USART1_SendString("CMD 1: LED RED ON\r\n");
        }
        else if (g_usart_rx_len == 1 && g_usart_rx_buf[0] == '2')
        {
            led_on = 0;
            LED_SetColor(LED_OFF);              /* 灯灭 */
            USART1_SendString("CMD 2: LED OFF\r\n");
        }
        else
        {
            /* 其它内容：原样回显，验证收发正常 */
            USART1_SendString((const char *)g_usart_rx_buf);
            USART1_SendString("\r\n");
        }

        g_usart_rx_len  = 0;                    /* 清空缓冲，准备下一帧 */
        g_usart_rx_done = 0;
    }
}

/**
  * @brief  SOS 播放用的分片延时：每 10ms 处理一次按键和串口事件
  * @note   基于 SysTick 精准延时；即使 SOS 正在响，按键/串口也能在 10ms 内响应
  */
static void SOS_Delay(uint16_t ms)
{
    while (ms > 10)
    {
        Delay_a(10);
        ms -= 10;
        KEY_Process();                          /* 播放期间随时响应按键 */
        USART_Process();                        /* 播放期间也能响应串口命令 */
        if (sos_on == 0)
        {
            return;                             /* K2 关闭了 SOS，立即退出 */
        }
    }
    if (ms > 0)
    {
        Delay_a(ms);
    }
}

int main(void)
{
    DHT11_Data_TypeDef dht11_data;

    Delay_Init();                 /* SysTick 精准 1ms 时基（灯的节奏/SOS/消抖都用它） */
    KEY_EXTI_Init();              /* 按键外部中断初始化 */
    LED_Init();                   /* RGB 灯初始化（默认全灭） */
    BEEP_Init();                  /* 蜂鸣器初始化（默认不响） */
    USART1_Init(USART1_BAUDRATE); /* 串口初始化 115200 */
    LCD_Init();                   /* ILI9341 屏幕初始化 */
    DHT11_Init();                 /* DHT11 数据脚 PA4 初始化 */

    /* 上电默认全部关闭 */
    LED_SetColor(LED_OFF);
    BEEP_OFF();

    /* 屏幕清屏并显示静态提示 */
    LCD_Clear(LCD_COLOR_BLACK);
    LCD_ShowString(16, 20, "DHT11 Monitor", LCD_COLOR_GREEN, LCD_COLOR_BLACK);

    /* 每次上电/复位后，通过串口向电脑发送 reset */
    USART1_SendString("reset\r\n");
    USART1_SendString("DHT11+LCD init done\r\n");

    /* DHT11 上电后需等待 2 秒稳定（说明书要求） */
    Delay_a(2000);
    dht11_last_time = Delay_GetTick();

    while (1)
    {
        /* 1. 处理外部中断产生的按键事件 */
        KEY_Process();

        /* 2. 处理串口命令：'1' 红灯亮，'2' 灯灭，其它回显 */
        USART_Process();

        /* 3. 每 2 秒读一次 DHT11 并刷新屏幕（说明书要求采样间隔 >= 2s） */
        if ((Delay_GetTick() - dht11_last_time) >= 2000)
        {
            dht11_last_time = Delay_GetTick();

            if (DHT11_ReadData(&dht11_data) == 0)
            {
                /* 显示到屏幕 */
                LCD_ShowDHT11(dht11_data.humidity_int, dht11_data.temp_int);

                /* 同时串口打印，方便验证 */
                USART1_SendString("Temp:");
                USART1_SendByte('0' + dht11_data.temp_int / 10);
                USART1_SendByte('0' + dht11_data.temp_int % 10);
                USART1_SendString("C  Humi:");
                USART1_SendByte('0' + dht11_data.humidity_int / 10);
                USART1_SendByte('0' + dht11_data.humidity_int % 10);
                USART1_SendString("%\r\n");
            }
            else
            {
                LCD_ShowString(16, 160, "DHT11 ERROR   ", LCD_COLOR_RED, LCD_COLOR_BLACK);
                USART1_SendString("DHT11 read error\r\n");
            }
        }

        /* 4. SOS 运行中：按表走一步 */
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

            SOS_Delay((uint16_t)sos_table[step].units * SOS_UNIT_MS);

            if (sos_on)
            {
                step++;
                if (step >= SOS_STEP_NUM)
                {
                    step = 0;
                }
            }
        }
    }
}
