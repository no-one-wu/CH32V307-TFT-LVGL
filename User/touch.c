#include "touch.h"

#define CTP_I2C     I2C1
#define CTP_I2C_CLK RCC_APB1Periph_I2C1

volatile touch_data_t g_touch;
static uint8_t chip_ok = 0;

static uint8_t t_read(uint8_t reg)
{
    while(I2C_GetFlagStatus(CTP_I2C, I2C_FLAG_BUSY));
    I2C_GenerateSTART(CTP_I2C, ENABLE);
    while(!I2C_CheckEvent(CTP_I2C, I2C_EVENT_MASTER_MODE_SELECT));
    I2C_Send7bitAddress(CTP_I2C, 0x70, I2C_Direction_Transmitter);
    while(!I2C_CheckEvent(CTP_I2C, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));
    I2C_SendData(CTP_I2C, reg);
    while(!I2C_CheckEvent(CTP_I2C, I2C_EVENT_MASTER_BYTE_TRANSMITTED));

    I2C_GenerateSTART(CTP_I2C, ENABLE);
    while(!I2C_CheckEvent(CTP_I2C, I2C_EVENT_MASTER_MODE_SELECT));
    I2C_Send7bitAddress(CTP_I2C, 0x71, I2C_Direction_Receiver);
    while(!I2C_CheckEvent(CTP_I2C, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED));

    I2C_AcknowledgeConfig(CTP_I2C, DISABLE);
    while(!I2C_CheckEvent(CTP_I2C, I2C_EVENT_MASTER_BYTE_RECEIVED));
    uint8_t d = I2C_ReceiveData(CTP_I2C);
    I2C_GenerateSTOP(CTP_I2C, ENABLE);
    I2C_AcknowledgeConfig(CTP_I2C, ENABLE);
    return d;
}

void Touch_Init(void)
{
    GPIO_InitTypeDef g = {0};
    I2C_InitTypeDef  i = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOC, ENABLE);
    RCC_APB1PeriphClockCmd(CTP_I2C_CLK, ENABLE);

    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Pin = GPIO_Pin_6; g.GPIO_Mode = GPIO_Mode_AF_OD; GPIO_Init(GPIOB, &g);
    g.GPIO_Pin = GPIO_Pin_7; g.GPIO_Mode = GPIO_Mode_AF_OD; GPIO_Init(GPIOB, &g);
    g.GPIO_Pin = GPIO_Pin_1; g.GPIO_Mode = GPIO_Mode_Out_PP;  GPIO_Init(GPIOC, &g);
    g.GPIO_Pin = GPIO_Pin_2; g.GPIO_Mode = GPIO_Mode_IN_FLOATING; GPIO_Init(GPIOC, &g);

    i.I2C_ClockSpeed = 100000;
    i.I2C_Mode       = I2C_Mode_I2C;
    i.I2C_DutyCycle  = I2C_DutyCycle_2;
    i.I2C_OwnAddress1 = 0x00;
    i.I2C_Ack         = I2C_Ack_Enable;
    i.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(CTP_I2C, &i);
    I2C_Cmd(CTP_I2C, ENABLE);

    /* 复位 */
    GPIO_ResetBits(GPIOC, GPIO_Pin_1);
    Delay_Ms(50);
    GPIO_SetBits(GPIOC, GPIO_Pin_1);
    Delay_Ms(300);

    if (t_read(0xA8) != 0xFF) {
        chip_ok = 1;
        printf("Touch OK\r\n");
    } else {
        printf("Touch fail\r\n");
    }
}

void Touch_Scan(void)
{
    g_touch.pressed = 0;
    if (!chip_ok) return;

    uint8_t s = t_read(0x02);
    if ((s & 0x0F) == 0) return;

    uint8_t xh = t_read(0x03);
    uint8_t xl = t_read(0x04);
    uint8_t yh = t_read(0x05);
    uint8_t yl = t_read(0x06);

    int16_t raw_x = (int16_t)((xh & 0x0F) << 8) | xl;
    int16_t raw_y = (int16_t)((yh & 0x0F) << 8) | yl;

    /* 校准: touch_x=竖屏Y轴, touch_y=横屏X轴(反转)
       左上=0,0  右上=479,0  左下=0,319  右下=479,319 */
    g_touch.x = (uint16_t)((478 - raw_y) * 480 / 476);
    g_touch.y = (uint16_t)(raw_x * 320 / 319);
    if (g_touch.x >= 480) g_touch.x = 479;
    if (g_touch.y >= 320) g_touch.y = 319;

    g_touch.pressed = 1;
}
