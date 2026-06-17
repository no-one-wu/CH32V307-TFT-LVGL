#ifndef __RTC_TIME_H__
#define __RTC_TIME_H__

#include "debug.h"
#include <stdlib.h>

typedef struct {
    uint8_t hour;
    uint8_t min;
    uint8_t sec;
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t week;
} rtc_time_t;

extern volatile rtc_time_t g_rtc;

void RTC_Time_Init(void);
void RTC_SetTime(uint16_t yr, uint8_t mo, uint8_t da,
                 uint8_t hr, uint8_t mi, uint8_t se);
void RTC_ParseCmd(char *cmd);

#endif
