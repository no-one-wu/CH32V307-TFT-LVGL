#include "debug.h"
#include "lcd_drv.h"
#include "rtc_time.h"
#include "touch.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "my_image.h"

static lv_obj_t *ui_label_time, *ui_label_date;
static const char *week_names[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};

static void TIM6_Tick_Init(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);
    TIM_TimeBaseInitTypeDef tim = {0};
    tim.TIM_Period = 1000 - 1;
    tim.TIM_Prescaler = (SystemCoreClock / 1000000) - 1;
    tim.TIM_ClockDivision = TIM_CKD_DIV1;
    tim.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM6, &tim);
    TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);
    NVIC_InitTypeDef n = {0};
    n.NVIC_IRQChannel = TIM6_IRQn;
    n.NVIC_IRQChannelPreemptionPriority = 1;
    n.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&n);
    TIM_Cmd(TIM6, ENABLE);
}

__attribute__((interrupt("WCH-Interrupt-fast")))
void TIM6_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
        lv_tick_inc(1);
    }
}

static void update_time_cb(lv_timer_t *t)
{
    char buf[16];
    sprintf(buf, "%02d:%02d:%02d", g_rtc.hour, g_rtc.min, g_rtc.sec);
    lv_label_set_text(ui_label_time, buf);
    sprintf(buf, "%04d-%02d-%02d  %s", g_rtc.year, g_rtc.month, g_rtc.day,
            week_names[g_rtc.week]);
    lv_label_set_text(ui_label_date, buf);
}

static void lv_create_ui(void)
{
    lv_obj_t *tv = lv_tabview_create(lv_scr_act(), LV_DIR_TOP, 40);

    lv_obj_t *tab1 = lv_tabview_add_tab(tv, "TIME");
    ui_label_time = lv_label_create(tab1);
    lv_label_set_text(ui_label_time, "00:00:00");
    lv_obj_set_style_text_font(ui_label_time, &lv_font_montserrat_24, 0);
    lv_obj_align(ui_label_time, LV_ALIGN_CENTER, 0, -30);
    ui_label_date = lv_label_create(tab1);
    lv_label_set_text(ui_label_date, "2026-06-14  Sun");
    lv_obj_align(ui_label_date, LV_ALIGN_CENTER, 0, 10);

    lv_obj_t *tab2 = lv_tabview_add_tab(tv, "DATA");
    lv_obj_t *lb2 = lv_label_create(tab2);
    lv_label_set_text(lb2, "CH32V307\n\n3.5 TFT 480x320\n"
                      "ST7796S SPI\nFT6336U Touch\n\n"
                      "LVGL v8.4 OK");
    lv_obj_set_style_text_font(lb2, &lv_font_montserrat_14, 0);
    lv_obj_center(lb2);

    lv_obj_t *tab3 = lv_tabview_add_tab(tv, "PIC");
    lv_obj_t *img = lv_img_create(tab3);
    lv_img_set_src(img, &my_image);
    lv_obj_center(img);

    lv_timer_create(update_time_cb, 1000, NULL);
}

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    SystemCoreClockUpdate();
    Delay_Init();
    USART_Printf_Init(115200);
    printf("CH32V307 TFT Boot\r\n");

    LCD_Init();
    LCD_Clear(0x0000);
    TIM6_Tick_Init();
    RTC_Time_Init();
    RTC_SetTime(2026, 6, 14, 22, 5, 0);
    Touch_Init();

    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();
    lv_create_ui();
    printf("Ready\r\n");

    while (1) { lv_timer_handler(); Delay_Ms(1); }
}
