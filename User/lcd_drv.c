#include "lcd_drv.h"
#include "lcd_spi.h"
#include "debug.h"

static uint16_t lcd_w, lcd_h;

#define CS_LOW()   GPIO_ResetBits(LCD_CS_PORT, LCD_CS_PIN)
#define CS_HIGH()  GPIO_SetBits(LCD_CS_PORT, LCD_CS_PIN)
#define DC_LOW()   GPIO_ResetBits(LCD_DC_PORT, LCD_DC_PIN)
#define DC_HIGH()  GPIO_SetBits(LCD_DC_PORT, LCD_DC_PIN)
#define RST_LOW()  GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN)
#define RST_HIGH() GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LED_ON()   GPIO_SetBits(LCD_LED_PORT, LCD_LED_PIN)

static void LCD_WriteCmd(uint8_t cmd) {
    CS_LOW(); DC_LOW();
    LCD_SPI_WriteByte(cmd);
    CS_HIGH();
}
static void LCD_WriteData(uint8_t dat) {
    CS_LOW(); DC_HIGH();
    LCD_SPI_WriteByte(dat);
    CS_HIGH();
}
static void LCD_WriteReg(uint8_t reg, uint8_t val) {
    LCD_WriteCmd(reg);
    LCD_WriteData(val);
}

static void LCD_GPIO_Init(void)
{
    GPIO_InitTypeDef s;
    s.GPIO_Speed = GPIO_Speed_50MHz; s.GPIO_Mode = GPIO_Mode_Out_PP;
    RCC_APB2PeriphClockCmd(LCD_LED_CLK|LCD_DC_CLK|LCD_RST_CLK|LCD_CS_CLK, ENABLE);
    s.GPIO_Pin=LCD_LED_PIN; GPIO_Init(LCD_LED_PORT, &s);
    s.GPIO_Pin=LCD_DC_PIN;  GPIO_Init(LCD_DC_PORT, &s);
    s.GPIO_Pin=LCD_RST_PIN; GPIO_Init(LCD_RST_PORT, &s);
    s.GPIO_Pin=LCD_CS_PIN;  GPIO_Init(LCD_CS_PORT, &s);
}

/* ===== LCDWiki官方 ST7796 初始化 (MSP3525/MSP3526) ===== */
/* 原生分辨率 320x480, 横屏时 480x320 */

void LCD_Init(void)
{
    LCD_GPIO_Init();
    LCD_SPI_Init();

    /* 硬件复位 */
    RST_LOW();  Delay_Ms(100);
    RST_HIGH(); Delay_Ms(50);
    LED_ON();

    /* 退出休眠 */
    LCD_WriteCmd(0x11);
    Delay_Ms(120);

    /* MADCTL: 横屏 (case 3: MX+MY+MV+BGR) */
    LCD_WriteCmd(0x36);
    LCD_WriteData(0x48);  /* 先设竖屏, LCD_direction会改 */

    /* 像素格式: 16bpp RGB565 */
    LCD_WriteReg(0x3A, 0x55);

    /* 进入扩展命令模式 */
    LCD_WriteReg(0xF0, 0xC3);
    LCD_WriteReg(0xF0, 0x96);

    /* 显示控制 */
    LCD_WriteReg(0xB4, 0x02);
    LCD_WriteReg(0xB7, 0xC6);

    /* 电源控制 */
    LCD_WriteCmd(0xC0); LCD_WriteData(0xC0); LCD_WriteData(0x00);
    LCD_WriteReg(0xC1, 0x13);
    LCD_WriteReg(0xC2, 0xA7);
    LCD_WriteReg(0xC5, 0x21);

    /* 其他设置 */
    LCD_WriteCmd(0xE8);
    LCD_WriteData(0x40); LCD_WriteData(0x8A); LCD_WriteData(0x1B);
    LCD_WriteData(0x1B); LCD_WriteData(0x23); LCD_WriteData(0x0A);
    LCD_WriteData(0xAC); LCD_WriteData(0x33);

    /* 正Gamma */
    LCD_WriteCmd(0xE0);
    LCD_WriteData(0xD2); LCD_WriteData(0x05); LCD_WriteData(0x08);
    LCD_WriteData(0x06); LCD_WriteData(0x05); LCD_WriteData(0x02);
    LCD_WriteData(0x2A); LCD_WriteData(0x44); LCD_WriteData(0x46);
    LCD_WriteData(0x39); LCD_WriteData(0x15); LCD_WriteData(0x15);
    LCD_WriteData(0x2D); LCD_WriteData(0x32);

    /* 负Gamma */
    LCD_WriteCmd(0xE1);
    LCD_WriteData(0x96); LCD_WriteData(0x08); LCD_WriteData(0x0C);
    LCD_WriteData(0x09); LCD_WriteData(0x09); LCD_WriteData(0x25);
    LCD_WriteData(0x2E); LCD_WriteData(0x43); LCD_WriteData(0x42);
    LCD_WriteData(0x35); LCD_WriteData(0x11); LCD_WriteData(0x11);
    LCD_WriteData(0x28); LCD_WriteData(0x2E);

    /* 退出扩展命令模式 */
    LCD_WriteReg(0xF0, 0x3C);
    LCD_WriteReg(0xF0, 0x69);

    Delay_Ms(120);

    /* 显示反转 (官方序列) */
    LCD_WriteCmd(0x21);
    /* 开启显示 */
    LCD_WriteCmd(0x29);

    /* 设置横屏方向 */
    /* MADCTL: MV=1 MX=1 MY=1 BGR=1 = 0xE8 (480x320 landscape) */
    LCD_WriteReg(0x36, 0xE8);

    lcd_w = LCD_W;  /* 480 */
    lcd_h = LCD_H;  /* 320 */
    printf("ST7796 Init (LCDWiki official)\r\n");
}

void LCD_SetWindow(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_WriteCmd(0x2A);
    LCD_WriteData(x1>>8); LCD_WriteData(x1&0xFF);
    LCD_WriteData(x2>>8); LCD_WriteData(x2&0xFF);
    LCD_WriteCmd(0x2B);
    LCD_WriteData(y1>>8); LCD_WriteData(y1&0xFF);
    LCD_WriteData(y2>>8); LCD_WriteData(y2&0xFF);
    LCD_WriteCmd(0x2C);
}

void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_SetWindow(x, y, x, y);
    CS_LOW(); DC_HIGH();
    LCD_SPI_WriteByte(color>>8);
    LCD_SPI_WriteByte(color&0xFF);
    CS_HIGH();
}

void LCD_Fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint32_t n = (uint32_t)(x2-x1+1)*(y2-y1+1);
    LCD_SetWindow(x1, y1, x2, y2);
    CS_LOW(); DC_HIGH();
    while(n--){
        LCD_SPI_WriteByte(color>>8);
        LCD_SPI_WriteByte(color&0xFF);
    }
    CS_HIGH();
}

void LCD_Clear(uint16_t color)
{
    LCD_Fill(0, 0, lcd_w-1, lcd_h-1, color);
}
