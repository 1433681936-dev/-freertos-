#include "MPU6050.h"
#include "Delay.h"
#include "stm32f10x.h"

/*
 * ============================================================
 * 一、为什么这里用“软件模拟 I2C”
 * ============================================================
 *
 * 这份代码没有直接使用 STM32 的硬件 I2C 外设，
 * 而是用两个普通 GPIO 来“模拟” I2C 时序。
 *
 * 这样做的好处：
 * 1. 代码流程更直观，适合学习
 * 2. 出问题时更容易定位是“线序/时序”还是“寄存器配置”
 * 3. 和你工程里的 OLED 驱动思路一致
 *
 * 它的代价：
 * 1. 速度比硬件 I2C 慢
 * 2. CPU 要主动翻转引脚
 *
 * 对当前这个学习型项目来说，软件 I2C 是完全够用的。
 */

/* =========================
 * 二、GPIO 引脚定义
 * ========================= */
#define MPU6050_SCL_PORT                GPIOB
#define MPU6050_SCL_PIN                 GPIO_Pin_10
#define MPU6050_SDA_PORT                GPIOB
#define MPU6050_SDA_PIN                 GPIO_Pin_11

/* =========================
 * 三、MPU6050 I2C 地址
 * =========================
 *
 * MPU6050 文档里常写 7 位地址 0x68。
 * 但在实际发送时，需要左移一位，再加上读写位。
 *
 * 所以：
 * 写地址 = 0xD0
 * 读地址 = 0xD1
 */
#define MPU6050_ADDRESS                 0x68
#define MPU6050_ADDRESS_WRITE           ((MPU6050_ADDRESS << 1) | 0x00)
#define MPU6050_ADDRESS_READ            ((MPU6050_ADDRESS << 1) | 0x01)

/* =========================
 * 四、常用寄存器地址
 * ========================= */
#define MPU6050_REG_SMPLRT_DIV          0x19
#define MPU6050_REG_CONFIG              0x1A
#define MPU6050_REG_GYRO_CONFIG         0x1B
#define MPU6050_REG_ACCEL_CONFIG        0x1C
#define MPU6050_REG_ACCEL_XOUT_H        0x3B
#define MPU6050_REG_PWR_MGMT_1          0x6B
#define MPU6050_REG_PWR_MGMT_2          0x6C
#define MPU6050_REG_WHO_AM_I            0x75

/* =========================
 * 五、量程换算系数
 * =========================
 *
 * 当前初始化中配置的是：
 * 1. 加速度量程 ±2g
 * 2. 陀螺仪量程 ±250dps
 *
 * 对应官方数据手册中的灵敏度通常是：
 * 加速度：16384 LSB/g
 * 陀螺仪：131 LSB/(dps)
 */
#define MPU6050_ACCEL_LSB_PER_G         16384.0f
#define MPU6050_GYRO_LSB_PER_DPS        131.0f

/*
 * 启动时做陀螺仪零偏校准，一共取多少次样本。
 * 数值越大，平均值越稳，但启动等待时间越长。
 */
#define MPU6050_CALIB_SAMPLE_COUNT      200U

/* =========================
 * 六、GPIO 操作宏
 * ========================= */
#define MPU6050_W_SCL(x)                GPIO_WriteBit(MPU6050_SCL_PORT, MPU6050_SCL_PIN, (BitAction)(x))
#define MPU6050_W_SDA(x)                GPIO_WriteBit(MPU6050_SDA_PORT, MPU6050_SDA_PIN, (BitAction)(x))
#define MPU6050_R_SDA()                 GPIO_ReadInputDataBit(MPU6050_SDA_PORT, MPU6050_SDA_PIN)

/*
 * 陀螺仪零偏。
 * 含义是：当板子静止时，陀螺仪并不一定严格输出 0，
 * 它通常会有一个小偏差，我们把这个偏差记下来，后续每次都减掉。
 */
static float gMpuGyroOffsetX = 0.0f;
static float gMpuGyroOffsetY = 0.0f;
static float gMpuGyroOffsetZ = 0.0f;

/*
 * 标记 MPU6050 是否初始化成功。
 * 如果 ID 不对，或者校准失败，就保持 0。
 */
static uint8_t gMpuReady = 0U;

/* ============================================================
 * 七、软件 I2C 基础函数
 * ============================================================
 *
 * 学这部分时，你只要记住：
 * 1. SCL 是“时钟线”
 * 2. SDA 是“数据线”
 * 3. 数据通常在 SCL 上升沿/高电平阶段被采样
 * 4. Start 和 Stop 是靠 SDA 在 SCL 高电平时的变化来表达
 */

static void MPU6050_I2C_Delay(void)
{
    /* 软件 I2C 不追求速度，适当慢一点更稳。 */
    Delay_us(5);
}

static void MPU6050_I2C_Init(void)
{
    GPIO_InitTypeDef gpioInitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /*
     * I2C 常用开漏输出模式。
     * “输出高电平”本质上是释放总线，让上拉电阻把线拉高。
     */
    gpioInitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    gpioInitStructure.GPIO_Pin = MPU6050_SCL_PIN | MPU6050_SDA_PIN;
    gpioInitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpioInitStructure);

    /* 空闲状态下，SCL 和 SDA 都应为高。 */
    MPU6050_W_SCL(1);
    MPU6050_W_SDA(1);
}

static void MPU6050_I2C_Start(void)
{
    /*
     * Start 条件：
     * 在 SCL 为高时，让 SDA 从高变低。
     */
    MPU6050_W_SDA(1);
    MPU6050_W_SCL(1);
    MPU6050_I2C_Delay();

    MPU6050_W_SDA(0);
    MPU6050_I2C_Delay();
    MPU6050_W_SCL(0);
}

static void MPU6050_I2C_Stop(void)
{
    /*
     * Stop 条件：
     * 在 SCL 为高时，让 SDA 从低变高。
     */
    MPU6050_W_SDA(0);
    MPU6050_I2C_Delay();
    MPU6050_W_SCL(1);
    MPU6050_I2C_Delay();
    MPU6050_W_SDA(1);
    MPU6050_I2C_Delay();
}

static uint8_t MPU6050_I2C_SendByte(uint8_t byte)
{
    uint8_t i;
    uint8_t ack;

    /*
     * 从最高位开始，一位一位发出去。
     * 每发一位的基本动作是：
     * 1. 先把 SDA 放成 0 或 1
     * 2. 拉高 SCL，让从机看到这一位
     * 3. 再拉低 SCL，准备发下一位
     */
    for (i = 0; i < 8; i++)
    {
        MPU6050_W_SDA((byte & 0x80U) != 0U);
        MPU6050_I2C_Delay();
        MPU6050_W_SCL(1);
        MPU6050_I2C_Delay();
        MPU6050_W_SCL(0);
        byte <<= 1;
    }

    /*
     * 发送完 8 位后，主机释放 SDA，
     * 由从机在第 9 个时钟周期返回 ACK。
     *
     * ACK = 0 表示从机应答
     * ACK = 1 表示没有应答
     */
    MPU6050_W_SDA(1);
    MPU6050_I2C_Delay();
    MPU6050_W_SCL(1);
    MPU6050_I2C_Delay();
    ack = (uint8_t)(MPU6050_R_SDA() == 0U);
    MPU6050_W_SCL(0);

    return ack;
}

static uint8_t MPU6050_I2C_ReadByte(uint8_t ack)
{
    uint8_t i;
    uint8_t byte = 0;

    /*
     * 读数据时，主机不能继续强推 SDA，
     * 而是要先“释放 SDA”，让从机往这条线上放数据。
     */
    MPU6050_W_SDA(1);

    for (i = 0; i < 8; i++)
    {
        byte <<= 1;
        MPU6050_W_SCL(1);
        MPU6050_I2C_Delay();

        if (MPU6050_R_SDA() != 0U)
        {
            byte |= 0x01U;
        }

        MPU6050_W_SCL(0);
        MPU6050_I2C_Delay();
    }

    /*
     * 主机读完一个字节后，要告诉从机“还要不要继续读”：
     * ack = 1 -> 继续读，下一个字节前发 ACK
     * ack = 0 -> 最后一个字节，发 NACK
     */
    MPU6050_W_SDA((ack != 0U) ? 0 : 1);
    MPU6050_I2C_Delay();
    MPU6050_W_SCL(1);
    MPU6050_I2C_Delay();
    MPU6050_W_SCL(0);
    MPU6050_W_SDA(1);

    return byte;
}

/* ============================================================
 * 八、寄存器读写封装
 * ============================================================
 *
 * 学传感器时，一个非常重要的思路是：
 * “I2C 时序”是一层
 * “寄存器读写”是第二层
 * “业务含义（温度、加速度、角速度）”是第三层
 *
 * 下面这些函数就是第二层。
 */

static uint8_t MPU6050_WriteReg(uint8_t regAddress, uint8_t value)
{
    uint8_t ok;

    MPU6050_I2C_Start();
    ok = MPU6050_I2C_SendByte(MPU6050_ADDRESS_WRITE);
    ok &= MPU6050_I2C_SendByte(regAddress);
    ok &= MPU6050_I2C_SendByte(value);
    MPU6050_I2C_Stop();

    return ok;
}

static uint8_t MPU6050_ReadReg(uint8_t regAddress, uint8_t *value)
{
    uint8_t ok;

    if (value == 0)
    {
        return 0U;
    }

    /*
     * 常见“随机读寄存器”流程：
     * 1. 先发写地址
     * 2. 告诉从机要读哪个寄存器地址
     * 3. 再发一次起始信号
     * 4. 再发读地址
     * 5. 读出 1 个字节
     */
    MPU6050_I2C_Start();
    ok = MPU6050_I2C_SendByte(MPU6050_ADDRESS_WRITE);
    ok &= MPU6050_I2C_SendByte(regAddress);

    MPU6050_I2C_Start();
    ok &= MPU6050_I2C_SendByte(MPU6050_ADDRESS_READ);
    *value = MPU6050_I2C_ReadByte(0U);
    MPU6050_I2C_Stop();

    return ok;
}

static uint8_t MPU6050_ReadRegs(uint8_t startRegAddress, uint8_t *buffer, uint8_t length)
{
    uint8_t i;
    uint8_t ok;

    if ((buffer == 0) || (length == 0U))
    {
        return 0U;
    }

    /*
     * 连续读寄存器：
     * 先告诉从机从哪个寄存器开始，
     * 然后一次性把后面的若干字节连续读回来。
     */
    MPU6050_I2C_Start();
    ok = MPU6050_I2C_SendByte(MPU6050_ADDRESS_WRITE);
    ok &= MPU6050_I2C_SendByte(startRegAddress);

    MPU6050_I2C_Start();
    ok &= MPU6050_I2C_SendByte(MPU6050_ADDRESS_READ);

    for (i = 0; i < length; i++)
    {
        buffer[i] = MPU6050_I2C_ReadByte((uint8_t)(i < (length - 1U)));
    }

    MPU6050_I2C_Stop();

    return ok;
}

/* ============================================================
 * 九、原始数据处理
 * ============================================================
 */

static int16_t MPU6050_MakeInt16(uint8_t highByte, uint8_t lowByte)
{
    /*
     * MPU6050 的很多数据都是高字节在前、低字节在后。
     * 这里把两个 8 位数据拼成一个 16 位有符号数。
     */
    return (int16_t)(((uint16_t)highByte << 8) | lowByte);
}

static uint8_t MPU6050_ReadRawData(int16_t *accelX,
                                   int16_t *accelY,
                                   int16_t *accelZ,
                                   int16_t *temp,
                                   int16_t *gyroX,
                                   int16_t *gyroY,
                                   int16_t *gyroZ)
{
    uint8_t buffer[14];

    if ((accelX == 0) || (accelY == 0) || (accelZ == 0) ||
        (temp == 0) || (gyroX == 0) || (gyroY == 0) || (gyroZ == 0))
    {
        return 0U;
    }

    /*
     * 从 ACCEL_XOUT_H 开始连续读 14 个字节：
     * 1. 加速度 X 2 字节
     * 2. 加速度 Y 2 字节
     * 3. 加速度 Z 2 字节
     * 4. 温度     2 字节
     * 5. 陀螺仪 X 2 字节
     * 6. 陀螺仪 Y 2 字节
     * 7. 陀螺仪 Z 2 字节
     */
    if (MPU6050_ReadRegs(MPU6050_REG_ACCEL_XOUT_H, buffer, 14U) == 0U)
    {
        return 0U;
    }

    *accelX = MPU6050_MakeInt16(buffer[0], buffer[1]);
    *accelY = MPU6050_MakeInt16(buffer[2], buffer[3]);
    *accelZ = MPU6050_MakeInt16(buffer[4], buffer[5]);
    *temp   = MPU6050_MakeInt16(buffer[6], buffer[7]);
    *gyroX  = MPU6050_MakeInt16(buffer[8], buffer[9]);
    *gyroY  = MPU6050_MakeInt16(buffer[10], buffer[11]);
    *gyroZ  = MPU6050_MakeInt16(buffer[12], buffer[13]);

    return 1U;
}

/* ============================================================
 * 十、零偏校准
 * ============================================================
 *
 * 陀螺仪静止时理论值应该是 0，
 * 但真实芯片通常会有零点漂移。
 *
 * 所以这里在启动阶段先采一批样本，求平均，
 * 把这个平均值当成“静止偏差”保存下来。
 */

static uint8_t MPU6050_CalibrateGyro(void)
{
    uint16_t i;
    int16_t accelXRaw;
    int16_t accelYRaw;
    int16_t accelZRaw;
    int16_t tempRaw;
    int16_t gyroXRaw;
    int16_t gyroYRaw;
    int16_t gyroZRaw;
    int32_t sumGyroX = 0;
    int32_t sumGyroY = 0;
    int32_t sumGyroZ = 0;

    for (i = 0; i < MPU6050_CALIB_SAMPLE_COUNT; i++)
    {
        if (MPU6050_ReadRawData(&accelXRaw,
                                &accelYRaw,
                                &accelZRaw,
                                &tempRaw,
                                &gyroXRaw,
                                &gyroYRaw,
                                &gyroZRaw) == 0U)
        {
            return 0U;
        }

        sumGyroX += gyroXRaw;
        sumGyroY += gyroYRaw;
        sumGyroZ += gyroZRaw;

        /* 稍微等一下，避免采样过密。 */
        Delay_ms(2);
    }

    gMpuGyroOffsetX = (float)sumGyroX / MPU6050_CALIB_SAMPLE_COUNT;
    gMpuGyroOffsetY = (float)sumGyroY / MPU6050_CALIB_SAMPLE_COUNT;
    gMpuGyroOffsetZ = (float)sumGyroZ / MPU6050_CALIB_SAMPLE_COUNT;

    return 1U;
}

/* ============================================================
 * 十一、对外接口
 * ============================================================
 */

void MPU6050_Init(void)
{
    gMpuReady = 0U;

    MPU6050_I2C_Init();

    /*
     * 最常见的初始化流程：
     * 1. 软件复位
     * 2. 退出休眠
     * 3. 开启全部轴
     * 4. 配采样率
     * 5. 配低通滤波
     * 6. 配量程
     */
    Delay_ms(50);
    MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x80U);
    Delay_ms(50);

    /*
     * 0x01 的含义可以简单理解成：
     * 选择一个更稳定的时钟源，并退出休眠。
     */
    MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x01U);

    /* 0x00 表示不关闭任何加速度/陀螺仪轴。 */
    MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_2, 0x00U);

    /*
     * 采样率配置：
     * 当 DLPF 开启时，内部陀螺仪输出率通常是 1kHz。
     *
     * 最终采样率 = 1000 / (1 + SMPLRT_DIV)
     * 这里写 9，大约对应 100Hz。
     */
    MPU6050_WriteReg(MPU6050_REG_SMPLRT_DIV, 0x09U);

    /*
     * DLPF = 3
     * 通常是个比较折中的设置：
     * 不会太抖，也不会太慢。
     */
    MPU6050_WriteReg(MPU6050_REG_CONFIG, 0x03U);

    /*
     * 陀螺仪量程设为 ±250dps
     * 这样灵敏度最高，适合学习阶段观察细小变化。
     */
    MPU6050_WriteReg(MPU6050_REG_GYRO_CONFIG, 0x00U);

    /*
     * 加速度量程设为 ±2g
     * 同样是灵敏度最高的常用设置。
     */
    MPU6050_WriteReg(MPU6050_REG_ACCEL_CONFIG, 0x00U);
    Delay_ms(20);

    /*
     * 如果 ID 不对，说明根本没有连通，
     * 后面校准和读数据都没有意义。
     */
    if (MPU6050_GetID() != 0x68U)
    {
        return;
    }

    /*
     * 做一次静止零偏校准。
     * 注意：上电这一瞬间尽量不要晃动板子。
     */
    if (MPU6050_CalibrateGyro() == 0U)
    {
        return;
    }

    gMpuReady = 1U;
}

uint8_t MPU6050_GetID(void)
{
    uint8_t id = 0;

    if (MPU6050_ReadReg(MPU6050_REG_WHO_AM_I, &id) == 0U)
    {
        return 0U;
    }

    return id;
}

uint8_t MPU6050_ReadData(MPU6050_Data_t *data)
{
    int16_t accelXRaw;
    int16_t accelYRaw;
    int16_t accelZRaw;
    int16_t tempRaw;
    int16_t gyroXRaw;
    int16_t gyroYRaw;
    int16_t gyroZRaw;

    if (data == 0)
    {
        return 0U;
    }

    /*
     * 只有初始化成功后，才允许往外返回数据。
     */
    if (gMpuReady == 0U)
    {
        return 0U;
    }

    if (MPU6050_ReadRawData(&accelXRaw,
                            &accelYRaw,
                            &accelZRaw,
                            &tempRaw,
                            &gyroXRaw,
                            &gyroYRaw,
                            &gyroZRaw) == 0U)
    {
        return 0U;
    }

    /*
     * 原始值 -> 物理量
     *
     * 加速度：
     * raw / 16384 = g
     */
    data->accelX = (float)accelXRaw / MPU6050_ACCEL_LSB_PER_G;
    data->accelY = (float)accelYRaw / MPU6050_ACCEL_LSB_PER_G;
    data->accelZ = (float)accelZRaw / MPU6050_ACCEL_LSB_PER_G;

    /*
     * 陀螺仪：
     * 先减掉静止零偏，再除以灵敏度，得到 dps
     */
    data->gyroX = ((float)gyroXRaw - gMpuGyroOffsetX) / MPU6050_GYRO_LSB_PER_DPS;
    data->gyroY = ((float)gyroYRaw - gMpuGyroOffsetY) / MPU6050_GYRO_LSB_PER_DPS;
    data->gyroZ = ((float)gyroZRaw - gMpuGyroOffsetZ) / MPU6050_GYRO_LSB_PER_DPS;

    /*
     * 温度换算公式来自数据手册常见写法：
     * Temperature = raw / 340 + 36.53
     */
    data->temperatureC = (float)tempRaw / 340.0f + 36.53f;

    return 1U;
}
