#include "rtc_time.h"
#include <string.h>

volatile rtc_time_t g_rtc;

static const uint8_t week_table[12] = {0,3,3,6,1,4,6,2,5,0,3,5};
static const uint8_t mon_table[12]  = {31,28,31,30,31,30,31,31,30,31,30,31};

static uint8_t is_leap_year(uint16_t yr)
{
    if (yr % 400 == 0) return 1;
    if (yr % 100 == 0) return 0;
    if (yr % 4 == 0) return 1;
    return 0;
}

static uint8_t get_week(uint16_t yr, uint8_t mo, uint8_t da)
{
    uint8_t yH = yr / 100, yL = yr % 100;
    if (yH > 19) yL += 100;
    uint16_t t = yL + yL / 4;
    t = t % 7;
    t = t + da + week_table[mo - 1];
    if (yL % 4 == 0 && mo < 3) t--;
    return t % 7;
}

static uint32_t rtc_date_to_cnt(uint16_t yr, uint8_t mo, uint8_t da,
                                uint8_t hr, uint8_t mi, uint8_t se)
{
    uint32_t cnt = 0;
    uint16_t t;
    for (t = 1970; t < yr; t++) {
        cnt += is_leap_year(t) ? 31622400u : 31536000u;
    }
    mo -= 1;
    for (t = 0; t < mo; t++) {
        cnt += (uint32_t)mon_table[t] * 86400;
        if (is_leap_year(yr) && t == 1) cnt += 86400;
    }
    cnt += (uint32_t)(da - 1) * 86400;
    cnt += (uint32_t)hr * 3600;
    cnt += (uint32_t)mi * 60;
    cnt += se;
    return cnt;
}

void RTC_SetTime(uint16_t yr, uint8_t mo, uint8_t da,
                 uint8_t hr, uint8_t mi, uint8_t se)
{
    uint32_t cnt = rtc_date_to_cnt(yr, mo, da, hr, mi, se);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);
    RTC_SetCounter(cnt);
    RTC_WaitForLastTask();
}

void RTC_GetTime(void)
{
    static uint16_t daycnt = 0;
    uint32_t t = RTC_GetCounter();
    uint32_t days = t / 86400;

    if (daycnt != days) {
        daycnt = days;
        uint16_t y = 1970;
        uint32_t d = days;
        while (d >= 365) {
            uint32_t yr_days = is_leap_year(y) ? 366 : 365;
            if (d >= yr_days) { d -= yr_days; y++; }
            else break;
        }
        g_rtc.year = y;
        uint8_t m = 0;
        while (d >= 28) {
            uint8_t md = mon_table[m];
            if (is_leap_year(y) && m == 1) md = 29;
            if (d >= md) { d -= md; m++; }
            else break;
        }
        g_rtc.month = m + 1;
        g_rtc.day = d + 1;
    }
    t = t % 86400;
    g_rtc.hour = t / 3600;
    g_rtc.min  = (t % 3600) / 60;
    g_rtc.sec  = t % 60;
    g_rtc.week = get_week(g_rtc.year, g_rtc.month, g_rtc.day);
}

static void rtc_nvic_config(void)
{
    NVIC_InitTypeDef nvic = {0};
    nvic.NVIC_IRQChannel = RTC_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 0;
    nvic.NVIC_IRQChannelSubPriority = 0;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);
}

__attribute__((interrupt("WCH-Interrupt-fast")))
void RTC_IRQHandler(void)
{
    if (RTC_GetITStatus(RTC_IT_SEC) != RESET) {
        RTC_ClearITPendingBit(RTC_IT_SEC);
        RTC_GetTime();
    }
}

void RTC_Time_Init(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);
    BKP_DeInit();

    RCC_LSICmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);

    RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
    RCC_RTCCLKCmd(ENABLE);
    RTC_WaitForLastTask();
    RTC_WaitForSynchro();

    RTC_ITConfig(RTC_IT_SEC, ENABLE);
    RTC_WaitForLastTask();

    RTC_EnterConfigMode();
    RTC_SetPrescaler(40000 - 1);
    RTC_WaitForLastTask();

    /* 判断是否需要重新初始化（后备寄存器标记） */
    if (BKP_ReadBackupRegister(BKP_DR1) != 0xA5A5) {
        /* 首次上电，设置初始时间 2026-06-14 00:00:00 */
        RTC_SetTime(2026, 6, 14, 12, 0, 0);
        BKP_WriteBackupRegister(BKP_DR1, 0xA5A5);
    }

    RTC_ExitConfigMode();
    rtc_nvic_config();
    RTC_GetTime();
}

/* ======= 串口命令: 设置时间 =======
   格式: "T20260614143000" 即 T+14位数字(年月日时分秒)
   例子: T20260614210000  -> 2026-06-14 21:00:00
================================ */
void RTC_ParseCmd(char *cmd)
{
    if (cmd[0] != 'T' || cmd[0] == 0) return;
    uint16_t yr, mo, da, hr, mi, se;
    char buf[5] = {0};
    strncpy(buf, cmd + 1, 4);  yr = atoi(buf);
    strncpy(buf, cmd + 5, 2);  mo = atoi(buf); buf[2] = 0;
    strncpy(buf, cmd + 7, 2);  da = atoi(buf); buf[2] = 0;
    strncpy(buf, cmd + 9, 2);  hr = atoi(buf); buf[2] = 0;
    strncpy(buf, cmd + 11, 2); mi = atoi(buf); buf[2] = 0;
    strncpy(buf, cmd + 13, 2); se = atoi(buf);
    if (yr < 2000 || yr > 2099) return;
    if (mo < 1 || mo > 12) return;
    if (da < 1 || da > 31) return;
    if (hr > 23 || mi > 59 || se > 59) return;
    RTC_SetTime(yr, mo, da, hr, mi, se);
    printf("RTC set: %04d-%02d-%02d %02d:%02d:%02d\r\n", yr, mo, da, hr, mi, se);
}
