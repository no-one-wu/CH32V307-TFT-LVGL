# CH32V307 + 3.5寸 TFT SPI 触摸屏 开发笔记

## 硬件信息

| 项目 | 详情 |
|------|------|
| **主控** | CH32V307VCT6 (RISC-V 青稞V4F, 144MHz) |
| **屏幕** | 3.5寸 TFT, 480×320, SPI接口 |
| **LCD驱动** | ST7796S (推测) |
| **触摸IC** | FT6336U (I2C=0x38, FT6236兼容协议) |
| **触摸类型** | 电容式, 原始坐标X:0~319 Y:2~478 |
| **RAM配置** | 64KB (256K Flash + 64K RAM, Link.ld中设置) |

---

## 接线表

| TFT引脚 | 功能 | CH32V307引脚 | 说明 |
|---------|------|-------------|------|
| VCC | 电源 | 3.3V | 屏幕供电 |
| GND | 地 | GND | 共地 |
| SCK | SPI时钟 | PA5 (SPI1_SCK) | |
| MOSI | SPI数据 | PA7 (SPI1_MOSI) | |
| MISO | SPI读 | PA6 (可选) | 可悬空 |
| LCD_CS | 片选 | PD4 | GPIO |
| LCD_RS | 数据/命令 | PD7 | (DC) |
| LCD_RST | 复位 | PC0 | GPIO |
| LED | 背光 | PD0 | GPIO/PWM |
| CTP_SCL | 触摸I2C时钟 | PB6 (I2C1_SCL) | |
| CTP_SDA | 触摸I2C数据 | PB7 (I2C1_SDA) | |
| CTP_RST | 触摸复位 | PC1 | GPIO |
| CTP_INT | 触摸中断 | PC2 | GPIO (输入浮空) |
| SD_CS | SD卡片选 | 悬空 | 未使用 |

---

## 触摸校准数据

触摸面板与显示屏坐标系的对应关系：

| 物理位置 | 原始坐标(raw_x, raw_y) | 显示坐标 |
|----------|----------------------|----------|
| 左上角 | (0, 478) | (0, 0) |
| 右上角 | (0, 2) | (479, 0) |
| 左下角 | (319, 478) | (0, 319) |
| 右下角 | (317, 2) | (479, 319) |

**校准公式** (在 `User/touch.c` 中):
```c
g_touch.x = (478 - raw_y) * 480 / 476;   // Y轴反转映射到X
g_touch.y = raw_x * 320 / 319;           // X轴映射到Y
```

---

## 工程结构

```
CH32V307VCT/
├── User/              用户代码
│   ├── main.c         主程序 (LVGL UI, RTC, TIM6)
│   ├── lcd_config.h   屏幕引脚配置
│   ├── lcd_spi.c/h    SPI1底层驱动
│   ├── lcd_drv.c/h    ILI9488驱动 (初始化/画点/填充/开窗)
│   ├── touch.c/h      I2C触摸驱动 (FT6236兼容协议)
│   └── rtc_time.c/h   RTC时钟管理 (LSI, 串口校准)
├── GUI/               LVGL图形库
│   ├── lv_conf.h      LVGL配置 (64K RAM, 16bit色, 24号字体)
│   ├── lv_port_disp.c 显示回调 (对接lcd_drv)
│   ├── lv_port_indev.c 触摸输入回调 (对接touch)
│   └── lvgl/          LVGL v8.4 源码
├── Ld/Link.ld         链接脚本 (256K Flash + 64K RAM)
├── Peripheral/        标准外设库
├── Startup/           启动文件
├── Core/              内核文件
└── Debug/             debug.c/h (串口打印, 延时)
```

---

## 已知问题（已解决）

### ~~屏幕色彩偏移~~ → 已修复!
- **根因**: ST7796需要SPI Mode 3 (CPOL=High, CPHA=2Edge) + 官方0x21反转命令
- **修复**: 使用LCDWiki官方ST7796初始化序列 + SPI Full Duplex Mode 3
- **状态**: 所有颜色正常显示

---

## 关键发现与注意事项

### 触摸IC
- I2C地址0x38有设备响应, 但芯片ID=0x11(非标准FT6236的0x36)
- 使用FT6236兼容的寄存器布局: 状态=0x02, 坐标=0x03~0x06
- **触摸原始坐标X和Y是互换的** (触摸面板竖屏 vs 显示横屏)
- 原始Y轴(478→2)需要反转映射到显示X轴(0→479)
- 初始化时寄存器0x00~0x0D全为0是正常的, 不影响使用
- I2C速度: 100kHz

### LCD显示
- **驱动IC**: ST7796S
- SPI模式: **CPOL=High, CPHA=2Edge (SPI Mode 3)**
- **全双工模式** (SPI_Direction_2Lines_FullDuplex)
- 初始化序列: LCDWiki官方 ST7796 序列 (含0x21反转)
- 分辨率: 原生320×480, 横屏480×320 (MADCTL=0xE8)
- 色彩格式: RGB565 (16bit, 0x3A=0x55)

### 内存配置
- CH32V307支持多种Flash/RAM分配合:
  - 默认: 288K Flash + 32K RAM
  - **使用**: 256K Flash + 64K RAM (LVGL必须)
- 修改方法: Link.ld + WCH-Link Utility写Option Bytes

### LVGL
- LVGL内存池: 24KB
- 显示缓冲: 480×16 = 7680像素
- 字体: 仅保留Montserrat 14/24号 (其他已删除节省Flash)
- 定时器: TIM6产生1ms tick调用lv_tick_inc(1)
- 优化: 删除了不需要的控件和模块源码

### RTC时钟
- 使用LSI内部晶振 (~40kHz)
- 初始时间在代码中设置: `RTC_SetTime(年,月,日,时,分,秒)`
- 时间会随LSI频率偏移, 长期使用建议外接LSE晶振

---

## 开发环境

| 工具 | 版本 |
|------|------|
| IDE | MounRiver Studio V2.40 |
| 工具链 | RISC-V GCC 12 (riscv-wch-elf-) |
| 下载器 | WCH-Link (SWD接口) |
| LVGL | v8.4 |
| 串口 | USART1, PA9, 115200bps |

---

## 常用操作

### 设置RTC时间
修改 `User/main.c` 中的:
```c
RTC_SetTime(2026, 6, 14, 22, 5, 0);
```

### 修改LVGL UI
UI定义在 `User/main.c` 的 `lv_create_ui()` 函数中。
添加新页面: `lv_tabview_add_tab(tv, "名称")`.

### 添加图片
1. 用工具将图片转为RGB565格式C数组
2. 放入 `GUI/images/` 目录
3. 用 `lv_img_create()` 显示

### 调整触摸校准
修改 `User/touch.c` 中 `Touch_Scan()` 的映射公式.
启用原始值打印: `printf("R:%d,%d", raw_x, raw_y);`

---

## 编译标志

- 优化: `-Os` (体积优化)
- 标准: `GNU99`
- 架构: `rv32imc` + `ilp32`
- 链接: `--gc-sections` (删除未引用段)
