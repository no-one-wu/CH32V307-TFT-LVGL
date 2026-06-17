# CH32V307 + 3.5寸 TFT SPI 触摸屏 完整开发文档

## 项目概述

基于沁恒 CH32V307VCT6 (RISC-V) 驱动 3.5 寸 480×320 SPI 触摸屏, 移植 LVGL v8.4, 实现三页面触控切换 (时间 / 系统信息 / 图片)。

---

## 1. 硬件配置

### 1.1 器件清单

| 项目 | 型号/参数 |
|------|----------|
| 主控 | CH32V307VCT6, RISC-V 青稞V4F, 系统时钟96MHz |
| 屏幕模块 | LCDWiki MSP3526 (3.5寸 IPS, 480×320, SPI) |
| 屏幕驱动IC | ST7796S (非ILI9488!) |
| 触摸IC | FT6336U, I2C地址0x38 |
| 下载器 | WCH-Link (SWD) |
| 开发环境 | MounRiver Studio V2.40 |
| 工具链 | RISC-V GCC 12 (riscv-wch-elf-) |

### 1.2 内存配置

CH32V307VCT6 内置 288KB Flash + 32KB RAM, 但 LVGL 需要更大 RAM。
通过修改 Option Bytes 切换为 **256KB Flash + 64KB RAM**。

修改方法:
1. `Ld/Link.ld`: FLASH=LENGTH=256K, RAM=LENGTH=64K
2. WCH-Link Utility → MCU Configuration → 选择 "256K ROM + 64K RAM" → Set

---

## 2. 引脚接线

### 2.1 显示部分 (SPI1 + GPIO)

| TFT引脚 | 功能 | CH32V307 | 说明 |
|---------|------|----------|------|
| VCC | 3.3V供电 | 3.3V | 独立供电,别从芯片VDD取 |
| GND | 地 | GND | 共地 |
| SCK | SPI时钟 | PA5 | SPI1_SCK |
| MOSI | SPI数据(主机发) | PA7 | SPI1_MOSI |
| MISO | SPI数据(主机收) | PA6→悬空 | 只写不读时可悬空 |
| LCD_CS | 片选 | PD4 | GPIO推挽输出 |
| LCD_RS | 数据/命令选择 | PD7 | (又称DC) |
| LCD_RST | 硬件复位 | PC0 | GPIO推挽输出 |
| LED | 背光控制 | PD0 | GPIO, 高电平点亮 |

### 2.2 触摸部分 (I2C1 + GPIO)

| TFT引脚 | 功能 | CH32V307 | 说明 |
|---------|------|----------|------|
| CTP_SCL | I2C时钟 | PB6 | I2C1_SCL |
| CTP_SDA | I2C数据 | PB7 | I2C1_SDA, **需4.7kΩ上拉到3.3V** |
| CTP_RST | 触摸复位 | PC1 | GPIO推挽输出 |
| CTP_INT | 触摸中断 | PC2 | GPIO浮空输入 |

### 2.3 未使用

| TFT引脚 | 说明 |
|---------|------|
| SD_CS | SD/TF卡槽片选, 预留PD5可用 |

---

## 3. SPI 通信参数 (极其重要!)

ST7796 与 ILI9488 的关键差异在于 SPI 模式:

| 参数 | ILI9488 (错误假设) | ST7796S (正确值) |
|------|-------------------|-----------------|
| CPOL | Low (0) | **High (1)** |
| CPHA | 1Edge (0) | **2Edge (1)** |
| 模式 | Mode 0 | **Mode 3** |
| 通信方向 | 1Line_Tx | **1Line_Tx** |
| 数据位宽 | 8bit | 8bit |
| 位序 | MSB先发 | MSB先发 |
| 分频 | /2 (48MHz) | /2 (48MHz) |

**踩坑记录**: 最初按 ILI9488 的 Mode 0 配置, 屏幕能显示但所有颜色偏移 (红色→黑色, 白色→蓝色等)。切到 Mode 3 后颜色立即恢复正常。

初始化的 LCD_SPI_WriteByte() 直接写寄存器:
```c
void LCD_SPI_WriteByte(uint8_t data) {
    while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(SPI1, data);
    while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_BSY) == SET);
}
```

---

## 4. ST7796S 初始化序列

来源: LCDWiki 官方 `ST7796_Init.txt` (MSP3525/MSP3526 资料包)。

完整流程:
1. 硬件复位 (RST拉低100ms → 拉高50ms)
2. `0x11` 退出休眠 → 等120ms
3. `0x36 = 0x48` MADCTL初始值 (竖屏)
4. `0x3A = 0x55` 像素格式 16bpp RGB565
5. `0xF0 = 0xC3` + `0xF0 = 0x96` 进入扩展命令模式
6. 配置显示参数 (B4/B7/C0/C1/C2/C5/E8)
7. 配置Gamma (E0 正/E1 负, 各14字节)
8. `0xF0 = 0x3C` + `0xF0 = 0x69` 退出扩展模式
9. 等120ms
10. `0x21` 显示反转 → `0x29` 开显示
11. `0x36 = 0xE8` 切换为横屏 (MV=1, MX=1, MY=1, BGR=1)
12. 清屏

**关键寄存器说明**:
- `0x36` (MADCTL): `0xE8` = BGR=1 + MV=1(行列互换) + MX=1(X镜像) + MY=1(Y镜像), 将原生320×480转为480×320横屏
- `0x3A` (COLMOD): `0x55` = 16bpp RGB565 (ST7796用0x55, 与ILI9488值相同但内部含义不同)
- `0x21` (INVON): 显示反转, ST7796 必须开启否则色彩偏移
- `0xF0` (CMDCTRL): 扩展命令控制, `0xC3`+`0x96`进入, `0x3C`+`0x69`退出

完整代码见 `User/lcd_drv.c` 的 `LCD_Init()` 函数。

---

## 5. 触摸驱动

### 5.1 I2C 通信

- I2C1, 100kHz
- SCL=PB6, SDA=PB7 (开漏, 需外部上拉)
- 芯片: FT6336U, 地址 0x38, 寄存器兼容 FT6236

### 5.2 校准过程

触摸面板物理分辨率为竖屏坐标, 但显示为横屏, 需要坐标变换。

**原始数据四角测试** (显示原始值 `R:x,y`)：
| 物理位置 | 原始坐标 |
|----------|---------|
| 左上 | (0, 478) |
| 右上 | (0, 2) |
| 左下 | (319, 478) |
| 右下 | (317, 2) |

**映射关系**: 原始 touch_x 范围为 0~319 (对应显示 Y 轴 0~320), 原始 touch_y 范围为 478~2 (对应显示 X 轴 0~480, 反序)。

**校准公式** (在 `User/touch.c` 的 `Touch_Scan()` 中):
```c
g_touch.x = (478 - raw_y) * 480 / 476;   // Y轴反转映射到显示X
g_touch.y = raw_x * 320 / 319;           // X轴映射到显示Y
```

### 5.3 触摸IC 踩坑

- 芯片ID寄存器 0xA8 返回 0x11 (非标准 FT6236 的 0x36)
- I2C读取需要按字节逐个读 (不支持连续burst读取)
- 寄存器 0x00~0x0D 初始化后全为0是正常的
- 触摸原始X/Y轴与显示屏的X/Y是互换的

---

## 6. LVGL 配置

### 6.1 关键参数 (`GUI/lv_conf.h`)

| 参数 | 值 | 说明 |
|------|----|------|
| LV_COLOR_DEPTH | 16 | RGB565 |
| LV_HOR_RES_MAX | 480 | |
| LV_VER_RES_MAX | 320 | |
| LV_MEM_SIZE | 24KB | LVGL内存池 |
| LV_TICK_CUSTOM | 0 | 用TIM6中断调 lv_tick_inc() |
| 字体 | 14/24号 | 仅保留Montserrat 14和24, 其他全部删除 |

### 6.2 显示缓冲

在 `GUI/lv_port_disp.c`:
- 单缓冲: `lv_color_t buf1[480 * 20]` ≈ 19KB
- 双缓冲会超 64KB RAM, 不可用
- 刷新率: 主循环 `Delay_Ms(1)` + `lv_timer_handler()`

### 6.3 Tick 时钟

TIM6 产生 1ms 中断:
```c
// TIM6 prescaler = (SystemCoreClock / 1000000) - 1 = 95 (1MHz)
// TIM6 period = 1000 - 1 (1ms)
// 中断中调用 lv_tick_inc(1)
```

### 6.4 字体精简

LVGL 字体文件占大量 Flash, 已将所有不用的字体 .c 文件重命名为 .bak:
- 保留: `lv_font_montserrat_14.c`, `lv_font_montserrat_24.c`
- 保留核心: `lv_font.c`, `lv_font_fmt_txt.c`, `lv_font_loader.c`
- 删除: 其余 20+ 个字体文件 (~6MB 源码)

LVGL extra 模块全部保留 (头文件相互依赖), 但 lv_conf.h 中关闭了不需要的控件以减少编译体积。

### 6.5 Flash 容量约束

256KB Flash, 当前占用约 200KB。添加 240×160 图片 (+75KB) 后接近上限。
**320×213 图片 (133KB) 编译失败**, Flash 溢出 32KB。

要更大图片需:
- a) 换 CH32V307RC (512KB Flash)
- b) 用 TF 卡存储图片 (模块自带卡槽, 接 SD_CS 即可)
- c) 用 SD/TF 卡 + FatFS 文件系统读取

---

## 7. 图片生成

用 Python + Pillow 将 JPG 转为 LVGL 可用格式:

```python
from PIL import Image
img = Image.open('photo.jpg')
img = img.resize((240, 160), Image.LANCZOS).convert('RGB')
# RGB565转换, 小端字节序 (RISC-V LE)
for pixel in pixels:
    r, g, b = pixel
    rgb565 = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
    lo = rgb565 & 0xFF      # 低字节在前 (LE)
    hi = (rgb565 >> 8) & 0xFF
    # 写入C数组: 0x{lo:02X}, 0x{hi:02X}
```

输出: `const uint8_t my_image_map[] = {...};` + `const lv_img_dsc_t my_image = {...};`

**重要**: 字节序必须是 LE (低字节在前), 因为 RISC-V 是小端架构。

---

## 8. RTC 时钟

- 使用 LSI 内部时钟 (~40kHz), 无需外部晶振
- 初始化: `RTC_Time_Init()` → 配置预分频器 → 设置初始时间
- 中断: 每秒触发 `RTC_IRQHandler` → 更新 `g_rtc` 结构体
- 设置时间: `RTC_SetTime(2026, 6, 14, 22, 5, 0)`
- **注**: LSI 精度有限, 长期运行会漂移。如需精确时钟请外接 32.768kHz LSE 晶振

---

## 9. 完整工程结构

```
F:\CH32V307-TFT\CH32V307VCT\
│
├── User/                       用户编写代码
│   ├── main.c                  主程序入口, LVGL UI创建, TIM6初始化
│   ├── lcd_config.h            屏幕引脚定义
│   ├── lcd_spi.c / lcd_spi.h   SPI1初始化 (Mode 3, MSB)
│   ├── lcd_drv.c / lcd_drv.h   ST7796S初始化 + 画点/填充/清屏
│   ├── touch.c / touch.h       I2C触摸读取 + 坐标校准
│   ├── rtc_time.c / rtc_time.h RTC时间管理
│   ├── ch32v30x_conf.h         外设库头文件引用
│   ├── ch32v30x_it.c/h         中断处理 (不可覆盖, 我们的handler在其他文件)
│   └── system_ch32v30x.c/h     系统初始化
│
├── GUI/                        LVGL 图形库
│   ├── lv_conf.h               LVGL 主配置
│   ├── lv_port_disp.c/h        显示驱动对接 (disp_flush回调)
│   ├── lv_port_indev.c/h       触摸输入对接 (lv_indev_read回调)
│   ├── lvgl/                   LVGL v8.4 源码 (已精简字体)
│   │   └── src/
│   │       ├── core/           核心
│   │       ├── draw/           绘制
│   │       ├── extra/          扩展控件
│   │       ├── font/           字体 (仅保留14/24号)
│   │       ├── hal/            硬件抽象
│   │       ├── misc/           杂项
│   │       └── widgets/        基础控件
│   └── images/
│       ├── my_image.c          照片 RGB565 C数组
│       └── my_image.h          照片 LVGL描述符
│
├── Ld/
│   └── Link.ld                 链接脚本 (256K Flash + 64K RAM)
│
├── Peripheral/                 沁恒标准外设库 (不可删)
│   ├── inc/                    头文件 (ch32v30x_*.h)
│   └── src/                    源文件 (ch32v30x_*.c)
│
├── Startup/
│   └── startup_ch32v30x_D8C.S  RISC-V启动汇编
│
├── Core/
│   └── core_riscv.c/h          RISC-V内核文件
│
├── Debug/
│   ├── debug.c                 Delay_Ms/Us, USART printf
│   └── debug.h
│
├── .cproject                   MRS工程配置 (include路径, 源文件列表)
├── .project                    Eclipse工程标记
├── README.md                   本文件
└── TFT开发笔记.md              开发历程笔记
```

---

## 10. 编译和烧录

### 10.1 MRS 配置要点

- `.cproject` 中需要添加以下 Include 路径:
  - `GUI`, `GUI/lvgl`, `GUI/lvgl/src`, `GUI/images`
- 源文件路径需要包含 `GUI`

### 10.2 编译标志

- 优化: `-Os` (体积优先)
- C 标准: `GNU99`
- 架构: `rv32imc` + ABI `ilp32`
- 链接: `--gc-sections` + `-nostartfiles` + `--specs=nano.specs` + `--specs=nosys.specs`

### 10.3 烧录

1. WCH-Link 连接 (SWDIO=PA13, SWCLK=PA14)
2. MRS → Flash → Download
3. 或 WCH-Link Utility 命令行: 选 `CH32V307`, 接口 `SWD`, 加载 `.hex`

### 10.4 串口调试

- USART1, PA9 (TX), 115200bps 8N1
- 启动输出: `CH32V307 TFT Boot` → `ST7796 Init` → `RTC OK` → `Touch OK` → `Ready`

---

## 11. 已知限制

| 限制 | 说明 |
|------|------|
| Flash 256KB | 接近满载, 加图需谨慎 |
| RAM 64KB | LVGL 24KB + 显示缓冲 19KB ≈ 43KB 已用 |
| SPI 无 DMA | 当前逐像素阻塞写入, 刷新非极致 |
| LSI 时钟 | RTC 会漂移, 需 LSE 晶振精确 |
| 图片尺寸 | 受 Flash 限制, 最大约 240×200 |

---

## 12. 快速上手

### 修改 UI
编辑 `User/main.c` → `lv_create_ui()`, 用 LVGL API 添加控件。

### 改触摸校准
编辑 `User/touch.c` → `Touch_Scan()` 中的映射公式。

### 换图片
```bash
python -c "
from PIL import Image
img = Image.open('my_photo.jpg')
img = img.resize((240, 160), Image.LANCZOS).convert('RGB')
# ... (RGB565 转换, 见第7节)
"
```
输出覆盖 `GUI/images/my_image.c`, 重新编译。

### 加 TF 卡支持
1. 接 SD_CS → PD5
2. 移植 FatFS 库
3. 通过 SPI 读取图片文件 → 直接写入 LCD
