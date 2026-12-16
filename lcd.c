#include "lcd.h"
#include "font.h"
#include "delay.h"

/*
 * ILI9341 驱动（FSMC Bank1 NOR/SRAM1，16位并口）
 *
 * FSMC 地址映射：
 *   NE1 对应基地址 0x60000000
 *   RS 接 FSMC_A16。16位总线时 HADDR[17]->FSMC_A16，故：
 *   命令地址 = 0x60000000（A16=0）
 *   数据地址 = 0x60000000 + (1<<17) = 0x60020000（A16=1）
 */
#define FSMC_LCD_CMD   (*(volatile uint16_t *)0x60000000)
#define FSMC_LCD_DATA  (*(volatile uint16_t *)0x60020000)

/* 背光 / 复位 引脚 */
#define LCD_RST_PORT   GPIOE
#define LCD_RST_PIN    GPIO_Pin_1
#define LCD_BL_PORT    GPIOD
#define LCD_BL_PIN     GPIO_Pin_12
#define LCD_RST_H()    GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LCD_RST_L()    GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LCD_BL_ON()    GPIO_SetBits(LCD_BL_PORT, LCD_BL_PIN)

/** 写命令 */
static void LCD_WriteCmd(uint16_t cmd)
{
    FSMC_LCD_CMD = cmd;
}

/** 写数据 */
static void LCD_WriteData(uint16_t data)
{
    FSMC_LCD_DATA = data;
}

/**
  * @brief  初始化 FSMC 及 LCD 相关 GPIO
  */
static void LCD_FSMC_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    FSMC_NORSRAMInitTypeDef  FSMC_NORSRAMInitStructure;
    FSMC_NORSRAMTimingInitTypeDef  FSMC_NORSRAMTimingInitStructure;

    /* 时钟：FSMC / GPIOD / GPIOE / AFIO 都在 APB2 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE |
                           RCC_APB2Periph_AFIO, ENABLE);
    /* FSMC 时钟在 AHB 总线：本精简库未提供 RCC_AHBPeriphClockCmd，
     * 直接置 RCC->AHBENR 的 FSMCEN 位 */
    RCC->AHBENR |= RCC_AHBENR_FSMCEN;

    /* 数据线 D0,D1,D3,D4 : PD0,PD1,PD4(RD),PD5(WR) 等控制线
     * 用 FSMC 的引脚必须配成复用推挽 AF_PP */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_4 | GPIO_Pin_5 |
                                  GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 |
                                  GPIO_Pin_11 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* PD12 背光：普通推挽输出 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* 数据线 D4~D12 : PE7~PE15 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 |
                                  GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13 |
                                  GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    /* PE1 复位：普通推挽输出 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    /* FSMC 时序（模式A） */
    FSMC_NORSRAMTimingInitStructure.FSMC_AddressSetupTime      = 0x02;
    FSMC_NORSRAMTimingInitStructure.FSMC_AddressHoldTime       = 0x00;
    FSMC_NORSRAMTimingInitStructure.FSMC_DataSetupTime         = 0x05;
    FSMC_NORSRAMTimingInitStructure.FSMC_BusTurnAroundDuration = 0x00;
    FSMC_NORSRAMTimingInitStructure.FSMC_CLKDivision           = 0x00;
    FSMC_NORSRAMTimingInitStructure.FSMC_DataLatency           = 0x00;
    FSMC_NORSRAMTimingInitStructure.FSMC_AccessMode            = FSMC_AccessMode_A;

    FSMC_NORSRAMInitStructure.FSMC_Bank                  = FSMC_Bank1_NORSRAM1;
    FSMC_NORSRAMInitStructure.FSMC_DataAddressMux        = FSMC_DataAddressMux_Disable;
    FSMC_NORSRAMInitStructure.FSMC_MemoryType            = FSMC_MemoryType_SRAM;
    FSMC_NORSRAMInitStructure.FSMC_MemoryDataWidth       = FSMC_MemoryDataWidth_16b;
    FSMC_NORSRAMInitStructure.FSMC_BurstAccessMode       = FSMC_BurstAccessMode_Disable;
    FSMC_NORSRAMInitStructure.FSMC_WaitSignalPolarity    = FSMC_WaitSignalPolarity_Low;
    FSMC_NORSRAMInitStructure.FSMC_WrapMode              = FSMC_WrapMode_Disable;
    FSMC_NORSRAMInitStructure.FSMC_WaitSignalActive      = FSMC_WaitSignalActive_BeforeWaitState;
    FSMC_NORSRAMInitStructure.FSMC_WriteOperation        = FSMC_WriteOperation_Enable;
    FSMC_NORSRAMInitStructure.FSMC_WaitSignal            = FSMC_WaitSignal_Disable;
    FSMC_NORSRAMInitStructure.FSMC_ExtendedMode          = FSMC_ExtendedMode_Disable;
    FSMC_NORSRAMInitStructure.FSMC_WriteBurst            = FSMC_WriteBurst_Disable;
    FSMC_NORSRAMInitStructure.FSMC_ReadWriteTimingStruct = &FSMC_NORSRAMTimingInitStructure;
    FSMC_NORSRAMInitStructure.FSMC_WriteTimingStruct     = &FSMC_NORSRAMTimingInitStructure;

    FSMC_NORSRAMInit(&FSMC_NORSRAMInitStructure);
    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);
}

/**
  * @brief  ILI9341 初始化序列
  */
static void LCD_ILI9341_Init(void)
{
    /* 硬件复位 */
    LCD_RST_H();  Delay_a(10);
    LCD_RST_L();  Delay_a(50);
    LCD_RST_H();  Delay_a(120);

    LCD_WriteCmd(0xCF); LCD_WriteData(0x00); LCD_WriteData(0x83); LCD_WriteData(0X30);
    LCD_WriteCmd(0xED); LCD_WriteData(0x64); LCD_WriteData(0x03); LCD_WriteData(0X12); LCD_WriteData(0X81);
    LCD_WriteCmd(0xE8); LCD_WriteData(0x85); LCD_WriteData(0x01); LCD_WriteData(0x79);
    LCD_WriteCmd(0xCB); LCD_WriteData(0x39); LCD_WriteData(0x2C); LCD_WriteData(0x00); LCD_WriteData(0x34); LCD_WriteData(0x02);
    LCD_WriteCmd(0xF7); LCD_WriteData(0x20);
    LCD_WriteCmd(0xEA); LCD_WriteData(0x00); LCD_WriteData(0x00);

    LCD_WriteCmd(0xC0);    /* Power control */
    LCD_WriteData(0x26);
    LCD_WriteCmd(0xC1);    /* Power control 2 */
    LCD_WriteData(0x11);
    LCD_WriteCmd(0xC5);    /* VCOM control 1 */
    LCD_WriteData(0x35); LCD_WriteData(0x3E);
    LCD_WriteCmd(0xC7);    /* VCOM control 2 */
    LCD_WriteData(0xBE);

    LCD_WriteCmd(0x36);    /* Memory Access Control - 竖屏, BGR */
    LCD_WriteData(0x48);

    LCD_WriteCmd(0x3A);    /* Pixel Format 16bit */
    LCD_WriteData(0x55);

    LCD_WriteCmd(0xB1);
    LCD_WriteData(0x00); LCD_WriteData(0x1B);
    LCD_WriteCmd(0xB6);    /* Display Function */
    LCD_WriteData(0x0A); LCD_WriteData(0x82);

    LCD_WriteCmd(0xF2);    /* Enable 3Gamma */
    LCD_WriteData(0x00);
    LCD_WriteCmd(0xE0);    /* Gamma + */
    LCD_WriteData(0x0F); LCD_WriteData(0x1F); LCD_WriteData(0x1A); LCD_WriteData(0x0A);
    LCD_WriteData(0x0C); LCD_WriteData(0x0E); LCD_WriteData(0x08); LCD_WriteData(0x4E);
    LCD_WriteData(0xF1); LCD_WriteData(0x37); LCD_WriteData(0x07); LCD_WriteData(0x10);
    LCD_WriteData(0x03); LCD_WriteData(0x0E); LCD_WriteData(0x09); LCD_WriteData(0x00);
    LCD_WriteCmd(0xE1);    /* Gamma - */
    LCD_WriteData(0x00); LCD_WriteData(0x1E); LCD_WriteData(0x1E); LCD_WriteData(0x0C);
    LCD_WriteData(0x10); LCD_WriteData(0x04); LCD_WriteData(0x08); LCD_WriteData(0xB1);
    LCD_WriteData(0x80); LCD_WriteData(0x0E); LCD_WriteData(0x0F); LCD_WriteData(0x0A);
    LCD_WriteData(0x0D); LCD_WriteData(0x06); LCD_WriteData(0x05); LCD_WriteData(0x0F);

    LCD_WriteCmd(0x11);    /* Sleep OUT */
    Delay_a(120);
    LCD_WriteCmd(0x29);    /* Display ON */
    Delay_a(20);
}

/**
  * @brief  LCD 初始化
  */
void LCD_Init(void)
{
    LCD_FSMC_Init();
    LCD_ILI9341_Init();
    LCD_BL_ON();          /* 开背光 */
    LCD_Clear(LCD_COLOR_BLACK);
}

/** 设置GRAM读写区域（竖屏 240x320） */
static void LCD_SetCursor(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    LCD_WriteCmd(0x2A);   /* column address */
    LCD_WriteData(x0 >> 8); LCD_WriteData(x0 & 0xFF);
    LCD_WriteData(x1 >> 8); LCD_WriteData(x1 & 0xFF);

    LCD_WriteCmd(0x2B);   /* row address */
    LCD_WriteData(y0 >> 8); LCD_WriteData(y0 & 0xFF);
    LCD_WriteData(y1 >> 8); LCD_WriteData(y1 & 0xFF);

    LCD_WriteCmd(0x2C);   /* write RAM */
}

/** 画点 */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    LCD_SetCursor(x, y, x, y);
    LCD_WriteData(color);
}

/** 矩形填充 */
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t i;
    uint32_t total;

    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    if (x + w > LCD_WIDTH)  w = LCD_WIDTH - x;
    if (y + h > LCD_HEIGHT) h = LCD_HEIGHT - y;

    LCD_SetCursor(x, y, x + w - 1, y + h - 1);
    total = (uint32_t)w * h;
    for (i = 0; i < total; i++)
    {
        LCD_WriteData(color);
    }
}

/** 清屏 */
void LCD_Clear(uint16_t color)
{
    LCD_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

/**
  * @brief  显示一个 ASCII 字符 8x16
  */
void LCD_ShowChar(uint16_t x, uint16_t y, char ch, uint16_t color, uint16_t bg)
{
    uint8_t c = (uint8_t)ch;
    uint8_t row, col, bit;
    const uint8_t *p;

    if (c < FONT_ASCII_FIRST || c > FONT_ASCII_LAST) c = ' ';
    p = g_font_ascii8x16 + (uint16_t)(c - FONT_ASCII_FIRST) * 16;

    for (row = 0; row < 16; row++)
    {
        for (col = 0; col < 8; col++)
        {
            bit = (p[row] >> (7 - col)) & 0x01;
            LCD_DrawPoint(x + col, y + row, bit ? color : bg);
        }
    }
}

/** 显示 ASCII 字符串 */
void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg)
{
    while (*str != '\0')
    {
        LCD_ShowChar(x, y, *str, color, bg);
        x += 8;
        str++;
    }
}

/**
  * @brief  显示一个 16x16 汉字
  * @param  idx : 字库索引（font.h 中 FONT_CN_INDEX_*）
  */
void LCD_ShowHZ(uint16_t x, uint16_t y, uint8_t idx, uint16_t color, uint16_t bg)
{
    uint8_t row, col, bit;
    const uint8_t *p = g_font_hz16 + (uint16_t)idx * 32;

    for (row = 0; row < 16; row++)
    {
        for (col = 0; col < 16; col++)
        {
            /* 每行 2 字节：col<8 取第0字节，否则取第1字节 */
            bit = (p[row * 2 + col / 8] >> (7 - (col % 8))) & 0x01;
            LCD_DrawPoint(x + col, y + row, bit ? color : bg);
        }
    }
}
