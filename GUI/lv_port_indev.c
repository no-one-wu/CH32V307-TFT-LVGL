#include "lv_port_indev.h"
#include "touch.h"

static void touch_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    Touch_Scan();

    if (g_touch.pressed) {
        data->state   = LV_INDEV_STATE_PR;
        data->point.x = g_touch.x;
        data->point.y = g_touch.y;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}

void lv_port_indev_init(void)
{
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type    = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read;
    lv_indev_drv_register(&indev_drv);
}
