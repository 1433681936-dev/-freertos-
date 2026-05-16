#include "DHT11.h"
#include "Delay.h"
#include "stm32f10x.h"

/*
 * ============================================================
 * 一、DHT11 的核心特点
 * ============================================================
 *
 * DHT11 不是 I2C，也不是 UART，
 * 它用的是一种“单总线时序协议”。
 *
 * 简单理解：
 * 1. MCU 先主动拉低数据线一段时间，告诉 DHT11“我要读数据了”
 * 2. DHT11 响应后，会连续发送 40 位数据
 * 3. MCU 通过测量高电平持续时间，判断每一位是 0 还是 1
 *
 * 这和 MPU6050 的 I2C 驱动最大不同在于：
 * DHT11 非常依赖微秒级时序。
 */

#define DHT11_PORT                  GPIOB
#define DHT11_PIN                   GPIO_Pin_12

#define DHT11_W_DATA(x)             GPIO_WriteBit(DHT11_PORT, DHT11_PIN, (BitAction)(x))
#define DHT11_R_DATA()              GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN)

/* ============================================================
 * 二、GPIO 模式切换
 * ============================================================
 *
 * DHT11 的 DATA 只有一根线，
 * 所以 MCU 有时候要当输出，有时候要当输入。
 */

static void DHT11_SetPinOutput(void)
{
    GPIO_InitTypeDef gpioInitStructure;

    gpioInitStructure.GPIO_Pin = DHT11_PIN;
    gpioInitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    gpioInitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &gpioInitStructure);
}

static void DHT11_SetPinInput(void)
{
    GPIO_InitTypeDef gpioInitStructure;

    gpioInitStructure.GPIO_Pin = DHT11_PIN;
    gpioInitStructure.GPIO_Mode = GPIO_Mode_IPU;
    gpioInitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &gpioInitStructure);
}

/*
 * 等待引脚变成指定电平。
 * 返回值：
 * 0 -> 超时，说明时序异常
 * 1 -> 等到了目标电平
 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint32_t timeoutUs)
{
    while (timeoutUs--)
    {
        if (DHT11_R_DATA() == level)
        {
            return 1U;
        }
        Delay_us(1);
    }

    return 0U;
}

/*
 * DHT11 启动信号：
 * 1. MCU 拉低至少 18ms
 * 2. 再拉高 20~40us
 * 3. 然后释放总线，等 DHT11 响应
 */
static void DHT11_StartSignal(void)
{
    DHT11_SetPinOutput();
    DHT11_W_DATA(0);
    Delay_ms(20);

    DHT11_W_DATA(1);
    Delay_us(30);

    /* 拉高后立刻切回输入，让 DHT11 来驱动总线。 */
    DHT11_SetPinInput();
}

/*
 * 检测 DHT11 是否有响应。
 * 正常响应流程大致是：
 * 1. DHT11 先拉低约 80us
 * 2. 再拉高约 80us
 */
static uint8_t DHT11_CheckResponse(void)
{
    /*
     * 等待 DHT11 把线拉低。
     * 如果一直等不到低电平，通常说明模块没响应。
     */
    if (DHT11_WaitLevel(0U, 100U) == 0U)
    {
        return 0U;
    }

    /* 等待低电平结束。 */
    if (DHT11_WaitLevel(1U, 100U) == 0U)
    {
        return 0U;
    }

    /* 等待高电平结束，准备进入真正的数据阶段。 */
    if (DHT11_WaitLevel(0U, 100U) == 0U)
    {
        return 0U;
    }

    return 1U;
}

/*
 * 读取 1 位。
 *
 * DHT11 每一位数据都这样发：
 * 1. 先拉低约 50us
 * 2. 再拉高一段时间
 *
 * 判断规则：
 * - 高电平较短 -> 0
 * - 高电平较长 -> 1
 *
 * 这里采用简单而常用的办法：
 * 在检测到高电平开始后，延时约 40us 再采样一次。
 * 如果此时还是高电平，就认为这一位是 1，否则是 0。
 */
static uint8_t DHT11_ReadBit(uint8_t *bitValue)
{
    if (bitValue == 0)
    {
        return 0U;
    }

    /* 等待这一位前导低电平开始。 */
    if (DHT11_WaitLevel(0U, 70U) == 0U)
    {
        return 0U;
    }

    /* 等待前导低电平结束，高电平开始。 */
    if (DHT11_WaitLevel(1U, 100U) == 0U)
    {
        return 0U;
    }

    /*
     * 在高电平开始后稍等一会儿再读。
     * 如果这时仍为高电平，通常就是 1。
     */
    Delay_us(40);
    *bitValue = (uint8_t)DHT11_R_DATA();

    /*
     * 最后等这一位的高电平结束，
     * 这样下一次读 bit 时，时序能重新对齐。
     */
    if (DHT11_WaitLevel(0U, 100U) == 0U)
    {
        return 0U;
    }

    return 1U;
}

/*
 * 连续读取 8 位，拼成一个字节。
 * 仍然是“高位先来”的方式。
 */
static uint8_t DHT11_ReadByte(uint8_t *byteValue)
{
    uint8_t i;
    uint8_t bitValue;
    uint8_t value = 0U;

    if (byteValue == 0)
    {
        return 0U;
    }

    for (i = 0; i < 8; i++)
    {
        if (DHT11_ReadBit(&bitValue) == 0U)
        {
            return 0U;
        }

        value <<= 1;
        value |= bitValue;
    }

    *byteValue = value;
    return 1U;
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /*
     * 平时把 DATA 线保持在输入上拉状态，
     * 等真正发启动信号时再临时切到输出模式。
     */
    DHT11_SetPinInput();
}

uint8_t DHT11_ReadData(DHT11_Data_t *data)
{
    uint8_t humidityInt;
    uint8_t humidityDec;
    uint8_t temperatureInt;
    uint8_t temperatureDec;
    uint8_t checksum;
    uint8_t sum;

    if (data == 0)
    {
        return 0U;
    }

    /*
     * DHT11 一次会返回 5 个字节：
     * 1. 湿度整数部分
     * 2. 湿度小数部分
     * 3. 温度整数部分
     * 4. 温度小数部分
     * 5. 校验和
     */
    DHT11_StartSignal();

    if (DHT11_CheckResponse() == 0U)
    {
        return 0U;
    }

    if (DHT11_ReadByte(&humidityInt) == 0U)
    {
        return 0U;
    }
    if (DHT11_ReadByte(&humidityDec) == 0U)
    {
        return 0U;
    }
    if (DHT11_ReadByte(&temperatureInt) == 0U)
    {
        return 0U;
    }
    if (DHT11_ReadByte(&temperatureDec) == 0U)
    {
        return 0U;
    }
    if (DHT11_ReadByte(&checksum) == 0U)
    {
        return 0U;
    }

    /*
     * 校验规则：
     * 前 4 个字节相加，低 8 位应该等于第 5 个字节。
     */
    sum = (uint8_t)(humidityInt + humidityDec + temperatureInt + temperatureDec);
    if (sum != checksum)
    {
        return 0U;
    }

    /*
     * DHT11 一般小数位常常是 0，
     * 但这里还是按完整公式保留出来，方便以后换成 DHT22 时思路一致。
     */
    data->humidityRH = (float)humidityInt + (float)humidityDec / 10.0f;
    data->temperatureC = (float)temperatureInt + (float)temperatureDec / 10.0f;

    return 1U;
}
