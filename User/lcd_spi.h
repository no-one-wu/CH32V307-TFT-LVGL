#ifndef __LCD_SPI_H__
#define __LCD_SPI_H__

#include "ch32v30x.h"

void LCD_SPI_Init(void);
void LCD_SPI_WriteByte(uint8_t data);

#endif
