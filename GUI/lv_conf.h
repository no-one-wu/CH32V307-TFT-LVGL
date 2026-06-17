#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH          16

#define LV_HOR_RES_MAX          (480)
#define LV_VER_RES_MAX          (320)

#define LV_MEM_SIZE             (24u * 1024u)
#define LV_MEM_ADR              0

#define LV_DISP_BUF_SIZE        (480 * 20)

#define LV_DISP_DEF_REFR_PERIOD 30
#define LV_INDEV_DEF_READ_PERIOD 30

/* 日志关 */
#define LV_USE_LOG              0

/* 只保留需要的字体 */
#define LV_FONT_MONTSERRAT_14   1
#define LV_FONT_MONTSERRAT_24   1

/* 只保留需要的控件 */
#define LV_USE_BTN              1
#define LV_USE_LABEL            1
#define LV_USE_IMG              1
#define LV_USE_TABVIEW          1
#define LV_USE_ARC              1

/* 关掉不用的 */
#define LV_USE_ANIMIMG          0
#define LV_USE_CALENDAR         0
#define LV_USE_CHART            0
#define LV_USE_COLORWHEEL       0
#define LV_USE_IMGBTN           0
#define LV_USE_KEYBOARD         0
#define LV_USE_LED              0
#define LV_USE_LIST             0
#define LV_USE_MENU             0
#define LV_USE_METER            0
#define LV_USE_MSGBOX           0
#define LV_USE_SPAN             0
#define LV_USE_SPINBOX          0
#define LV_USE_SPINNER          0
#define LV_USE_SWITCH           0
#define LV_USE_TEXTAREA         0
#define LV_USE_TABLE            0
#define LV_USE_TILEVIEW         0
#define LV_USE_WIN              0
#define LV_USE_SLIDER           0
#define LV_USE_ROLLER           0
#define LV_USE_DROPDOWN         0
#define LV_USE_CHECKBOX          0
#define LV_USE_BAR              0
#define LV_USE_CANVAS           0
#define LV_USE_LINE             0

/* 主题 */
#define LV_USE_THEME_DEFAULT    1
#define LV_USE_THEME_BASIC      0
#define LV_USE_THEME_MONO       0

/* 图形功能 */
#define LV_USE_ANIMATION        1
#define LV_USE_SHADOW           0
#define LV_USE_BLEND_MODES      0
#define LV_USE_OPA_SCALE        0
#define LV_USE_OUTLINE          1
#define LV_USE_PATTERN          0
#define LV_USE_VALUE_STR        0
#define LV_USE_BIDI             0

/* 复杂绘制 */
#define LV_DRAW_COMPLEX         1

/* GPU */
#define LV_USE_GPU              0

/* 文件系统 */
#define LV_USE_FS_IF            0

/* 其他 */
#define LV_USE_PERF_MONITOR     0
#define LV_USE_MEM_MONITOR      0
#define LV_SPRINTF_CUSTOM       0

/* Tick */
#define LV_TICK_CUSTOM          0

/* 布局 */
#define LV_USE_FLEX             1
#define LV_USE_GRID             0

/* 减小体积 */
#define LV_ATTRIBUTE_MEM_ALIGN_SIZE 4
#define LV_MEMCPY_MEMSET_STD    1

#endif
