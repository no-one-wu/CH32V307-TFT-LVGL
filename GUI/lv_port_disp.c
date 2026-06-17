#include "lv_port_disp.h"
#include "lcd_drv.h"

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[480 * 20];  /* ~19KB, 单缓冲 */

static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    uint16_t w = area->x2 - area->x1 + 1;
    uint16_t h = area->y2 - area->y1 + 1;

    LCD_CS_CLR; LCD_DC_CLR;
    LCD_SPI_WriteByte(0x2A);
    LCD_DC_SET;
    LCD_SPI_WriteByte(area->x1 >> 8); LCD_SPI_WriteByte(area->x1 & 0xFF);
    LCD_SPI_WriteByte(area->x2 >> 8); LCD_SPI_WriteByte(area->x2 & 0xFF);
    LCD_DC_CLR;
    LCD_SPI_WriteByte(0x2B);
    LCD_DC_SET;
    LCD_SPI_WriteByte(area->y1 >> 8); LCD_SPI_WriteByte(area->y1 & 0xFF);
    LCD_SPI_WriteByte(area->y2 >> 8); LCD_SPI_WriteByte(area->y2 & 0xFF);
    LCD_DC_CLR;
    LCD_SPI_WriteByte(0x2C);

    LCD_DC_SET;
    uint32_t n = (uint32_t)w * h;
    uint16_t *p = (uint16_t*)color_p;
    while (n--) {
        uint16_t c = *p++;
        while ((SPI1->STATR & SPI_I2S_FLAG_TXE) == RESET);
        SPI1->DATAR = c >> 8;
        while ((SPI1->STATR & SPI_I2S_FLAG_TXE) == RESET);
        SPI1->DATAR = c & 0xFF;
    }
    while ((SPI1->STATR & SPI_I2S_FLAG_BSY) == SET);
    LCD_CS_SET;

    lv_disp_flush_ready(drv);
}

void lv_port_disp_init(void)
{
    lv_disp_draw_buf_init(&draw_buf, buf1, NULL, 480 * 20);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res  = LV_HOR_RES_MAX;
    disp_drv.ver_res  = LV_VER_RES_MAX;
    disp_drv.flush_cb = disp_flush;
    disp_drv.draw_buf = &draw_buf;

    lv_disp_drv_register(&disp_drv);
}
