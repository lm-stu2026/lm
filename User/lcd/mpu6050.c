#include "mpu6050.h"
#include "delay.h"

/* ------------------------------------------------------------------
 * 软件 I2C：PB6 = SCL，PB7 = SDA，开漏输出（板上 4.7k 上拉）
 * ------------------------------------------------------------------ */
#define I2C_SCL_H()     GPIO_SetBits(GPIOB, GPIO_Pin_6)
#define I2C_SCL_L()     GPIO_ResetBits(GPIOB, GPIO_Pin_6)
#define I2C_SDA_H()     GPIO_SetBits(GPIOB, GPIO_Pin_7)
#define I2C_SDA_L()     GPIO_ResetBits(GPIOB, GPIO_Pin_7)
#define I2C_SDA_IN()    GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_7)

#define I2C_DELAY()     Delay_us(2)         /* 半个时钟 2us，约 150kHz */

static void I2C_Start(void)
{
    I2C_SDA_H();
    I2C_SCL_H();
    I2C_DELAY();
    I2C_SDA_L();
    I2C_DELAY();
    I2C_SCL_L();
    I2C_DELAY();
}

static void I2C_Stop(void)
{
    I2C_SDA_L();
    I2C_DELAY();
    I2C_SCL_H();
    I2C_DELAY();
    I2C_SDA_H();
    I2C_DELAY();
}

/* 返回 1 = 从机应答 */
static uint8_t I2C_WriteByte(uint8_t dat)
{
    uint8_t i, ack;

    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80)
        {
            I2C_SDA_H();
        }
        else
        {
            I2C_SDA_L();
        }
        dat = (uint8_t)(dat << 1);
        I2C_DELAY();
        I2C_SCL_H();
        I2C_DELAY();
        I2C_SCL_L();
        I2C_DELAY();
    }

    I2C_SDA_H();                            /* 释放 SDA，读应答位 */
    I2C_DELAY();
    I2C_SCL_H();
    I2C_DELAY();
    ack = (I2C_SDA_IN() == Bit_RESET) ? 1 : 0;
    I2C_SCL_L();
    I2C_DELAY();

    return ack;
}

static uint8_t I2C_ReadByte(uint8_t ack)
{
    uint8_t i, dat = 0;

    I2C_SDA_H();
    for (i = 0; i < 8; i++)
    {
        I2C_DELAY();
        I2C_SCL_H();
        I2C_DELAY();
        dat = (uint8_t)(dat << 1);
        if (I2C_SDA_IN() == Bit_SET)
        {
            dat |= 0x01;
        }
        I2C_SCL_L();
        I2C_DELAY();
    }

    if (ack)                                /* 主机应答 */
    {
        I2C_SDA_L();
    }
    else
    {
        I2C_SDA_H();
    }
    I2C_DELAY();
    I2C_SCL_H();
    I2C_DELAY();
    I2C_SCL_L();
    I2C_DELAY();
    I2C_SDA_H();

    return dat;
}

/* ------------------------------------------------------------------
 * 寄存器读写
 * ------------------------------------------------------------------ */
static uint8_t MPU_WriteReg(uint8_t reg, uint8_t val)
{
    I2C_Start();
    if (I2C_WriteByte(MPU_ADDR_W) == 0) { I2C_Stop(); return 0; }
    if (I2C_WriteByte(reg) == 0)        { I2C_Stop(); return 0; }
    if (I2C_WriteByte(val) == 0)        { I2C_Stop(); return 0; }
    I2C_Stop();
    return 1;
}

static uint8_t MPU_ReadRegs(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    I2C_Start();
    if (I2C_WriteByte(MPU_ADDR_W) == 0) { I2C_Stop(); return 0; }
    if (I2C_WriteByte(reg) == 0)        { I2C_Stop(); return 0; }

    I2C_Start();                            /* 重复起始，转读 */
    if (I2C_WriteByte(MPU_ADDR_R) == 0) { I2C_Stop(); return 0; }

    for (i = 0; i < len; i++)
    {
        buf[i] = I2C_ReadByte((uint8_t)((i == (uint8_t)(len - 1)) ? 0 : 1));
    }

    I2C_Stop();
    return 1;
}

/* ------------------------------------------------------------------
 * 对外接口
 * ------------------------------------------------------------------ */
uint8_t MPU6050_WhoAmI(uint8_t *id)
{
    if (id == 0)
    {
        return 0;
    }
    return MPU_ReadRegs(0x75, id, 1);
}

uint8_t MPU6050_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    uint8_t id = 0;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_OD;   /* 开漏，靠板上 4.7k 拉高 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    I2C_SCL_H();
    I2C_SDA_H();
    Delay_ms(10);

    if (MPU6050_WhoAmI(&id) == 0)
    {
        return 0;                           /* 总线没有应答 */
    }
    if ((id & 0x7E) != 0x68)
    {
        return 0;                           /* 不是 MPU6050 */
    }

    MPU_WriteReg(0x6B, 0x80);               /* 复位 */
    Delay_ms(100);
    MPU_WriteReg(0x6B, 0x01);               /* 退出休眠，用 X 轴陀螺 PLL 作时钟 */
    MPU_WriteReg(0x19, 0x13);               /* 采样分频 19 -> 1kHz/(1+19) = 50Hz */
    MPU_WriteReg(0x1A, 0x03);               /* 低通滤波：加速度 44Hz */
    MPU_WriteReg(0x1C, 0x08);               /* 加速度量程 ±4g（4096 LSB/g）*/
    MPU_WriteReg(0x6C, 0x00);               /* 六轴都不休眠 */
    MPU_WriteReg(0x38, 0x00);               /* 关中断，靠主循环轮询 */

    return 1;
}

uint8_t MPU6050_ReadAccel(int32_t *ax, int32_t *ay, int32_t *az)
{
    uint8_t buf[6];
    int16_t raw;

    if ((ax == 0) || (ay == 0) || (az == 0))
    {
        return 0;
    }

    if (MPU_ReadRegs(0x3B, buf, 6) == 0)    /* ACCEL_XOUT_H 起连续 6 字节 */
    {
        return 0;
    }

    raw  = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    *ax  = (int32_t)raw * 1000L / 4096L;
    raw  = (int16_t)(((uint16_t)buf[2] << 8) | buf[3]);
    *ay  = (int32_t)raw * 1000L / 4096L;
    raw  = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
    *az  = (int32_t)raw * 1000L / 4096L;

    return 1;
}

uint8_t MPU6050_ReadTemp(int16_t *temp_x10)
{
    uint8_t buf[2];
    int16_t raw;

    if (temp_x10 == 0)
    {
        return 0;
    }

    if (MPU_ReadRegs(0x41, buf, 2) == 0)
    {
        return 0;
    }

    raw = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    *temp_x10 = (int16_t)(((int32_t)raw * 10L) / 340L + 365);   /* 数据手册公式 */

    return 1;
}
