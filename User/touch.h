#ifndef __TOUCH_H__
#define __TOUCH_H__

#include "debug.h"

/* 触摸坐标 */
typedef struct {
    uint16_t x;
    uint16_t y;
    uint8_t  pressed; /* 1=按下, 0=释放 */
} touch_data_t;

extern volatile touch_data_t g_touch;

void Touch_Init(void);
void Touch_Scan(void);

#endif
