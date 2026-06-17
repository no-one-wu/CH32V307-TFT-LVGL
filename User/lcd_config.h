#ifndef __LCD_CONFIG_H__
#define __LCD_CONFIG_H__

#include "ch32v30x.h"

/* 屏幕分辨率: 3.5寸 480x320 */
#define LCD_W   480
#define LCD_H   320

/* ====== 引脚定义（按你的接线）====== */

/* SCK=PA5, MOSI=PA7 — SPI1 */
#define LCD_SPI           SPI1
#define LCD_SPI_CLK       RCC_APB2Periph_SPI1

/* CS=PD4 */
#define LCD_CS_PORT       GPIOD
#define LCD_CS_CLK        RCC_APB2Periph_GPIOD
#define LCD_CS_PIN        GPIO_Pin_4

/* DC(RS)=PD7 */
#define LCD_DC_PORT       GPIOD
#define LCD_DC_CLK        RCC_APB2Periph_GPIOD
#define LCD_DC_PIN        GPIO_Pin_7

/* RST=PC0 */
#define LCD_RST_PORT      GPIOC
#define LCD_RST_CLK       RCC_APB2Periph_GPIOC
#define LCD_RST_PIN       GPIO_Pin_0

/* LED背光=PD0 */
#define LCD_LED_PORT      GPIOD
#define LCD_LED_CLK       RCC_APB2Periph_GPIOD
#define LCD_LED_PIN       GPIO_Pin_0

#endif
