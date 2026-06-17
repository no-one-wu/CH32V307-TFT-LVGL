#ifndef __LCD_DRV_H__
#define __LCD_DRV_H__

#include "lcd_config.h"
#include "lcd_spi.h"

/* RGB565 常用颜色 */
#define LCD_WHITE   0xFFFF
#define LCD_BLACK   0x0000
#define LCD_RED     0xF800
#define LCD_GREEN   0x07E0
#define LCD_BLUE    0x001F
#define LCD_CYAN    0x7FFF
#define LCD_YELLOW  0xFFE0
#define LCD_MAGENTA 0xF81F
#define LCD_GRAY    0x8430

/* GPIO 控制宏 */
#define LCD_CS_SET   GPIO_SetBits(LCD_CS_PORT, LCD_CS_PIN)
#define LCD_CS_CLR   GPIO_ResetBits(LCD_CS_PORT, LCD_CS_PIN)
#define LCD_DC_SET   GPIO_SetBits(LCD_DC_PORT, LCD_DC_PIN)
#define LCD_DC_CLR   GPIO_ResetBits(LCD_DC_PORT, LCD_DC_PIN)

void LCD_Init(void);
void LCD_Clear(uint16_t color);
void LCD_Fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
void LCD_SetWindow(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);

#endif
