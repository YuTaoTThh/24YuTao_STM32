#ifndef __LCD_H
#define __LCD_H

#include "stm32f10x.h"

/*
 * 3.2寸 ILI9341 电阻屏（野火指南者标配，FSMC 16位并口）
 * 原理图第5页 JP8/WF3.2LCD 接口映射：
 *   数据 D0~D15 : PD14,PD15,PD0,PD1,PE7~PE15,PD8,PD9,PD10
 *   FSMC_NE1(CS): PD7      FSMC_NOE(RD): PD4
 *   FSMC_NWE(WR): PD5      FSMC_A16(RS) : PD11
 *   LCD_RST     : PE1      LCD_BL       : PD12
 * 屏幕分辨率：240 x 320（本程序用竖屏 240x320）
 */

/* ILI9341 颜色（RGB565） */
#define LCD_COLOR_BLACK   0x0000
#define LCD_COLOR_WHITE   0xFFFF
#define LCD_COLOR_RED     0xF800
#define LCD_COLOR_GREEN   0x07E0
#define LCD_COLOR_BLUE    0x001F
#define LCD_COLOR_YELLOW  0xFFE0
#define LCD_COLOR_CYAN    0x07FF

#define LCD_WIDTH   240
#define LCD_HEIGHT  320

void LCD_Init(void);
void LCD_Clear(uint16_t color);
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);

/* 字符显示：ASCII 8x16 */
void LCD_ShowChar(uint16_t x, uint16_t y, char ch, uint16_t color, uint16_t bg);
void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg);
/* 汉字显示：16x16，idx 见 font.h 的 FONT_CN_INDEX_* */
void LCD_ShowHZ(uint16_t x, uint16_t y, uint8_t idx, uint16_t color, uint16_t bg);

#endif
