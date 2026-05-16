#include "stm32f10x.h"
#include "OLED.h"
#include "OLED_Font.h"
#include "OLED_SmallFont.h"

#define OLED_SCL_PORT    GPIOB
#define OLED_SCL_PIN     GPIO_Pin_8
#define OLED_SDA_PORT    GPIOB
#define OLED_SDA_PIN     GPIO_Pin_9

#define OLED_W_SCL(x)    GPIO_WriteBit(OLED_SCL_PORT, OLED_SCL_PIN, (BitAction)(x))
#define OLED_W_SDA(x)    GPIO_WriteBit(OLED_SDA_PORT, OLED_SDA_PIN, (BitAction)(x))

static void OLED_I2C_Init(void)
{
    GPIO_InitTypeDef gpioInitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    gpioInitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    gpioInitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    gpioInitStructure.GPIO_Pin = OLED_SCL_PIN;
    GPIO_Init(OLED_SCL_PORT, &gpioInitStructure);

    gpioInitStructure.GPIO_Pin = OLED_SDA_PIN;
    GPIO_Init(OLED_SDA_PORT, &gpioInitStructure);

    OLED_W_SCL(1);
    OLED_W_SDA(1);
}

static void OLED_I2C_Start(void)
{
    OLED_W_SDA(1);
    OLED_W_SCL(1);
    OLED_W_SDA(0);
    OLED_W_SCL(0);
}

static void OLED_I2C_Stop(void)
{
    OLED_W_SDA(0);
    OLED_W_SCL(1);
    OLED_W_SDA(1);
}

static void OLED_I2C_SendByte(uint8_t byte)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        OLED_W_SDA(byte & (0x80 >> i));
        OLED_W_SCL(1);
        OLED_W_SCL(0);
    }

    OLED_W_SCL(1);
    OLED_W_SCL(0);
}

static void OLED_WriteCommand(uint8_t command)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);
    OLED_I2C_SendByte(0x00);
    OLED_I2C_SendByte(command);
    OLED_I2C_Stop();
}

static void OLED_WriteData(uint8_t data)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);
    OLED_I2C_SendByte(0x40);
    OLED_I2C_SendByte(data);
    OLED_I2C_Stop();
}

static void OLED_SetCursor(uint8_t page, uint8_t column)
{
    OLED_WriteCommand(0xB0 | page);
    OLED_WriteCommand(0x10 | ((column & 0xF0) >> 4));
    OLED_WriteCommand(0x00 | (column & 0x0F));
}

static void OLED_SetCursorSmall(uint8_t line, uint8_t column)
{
    /*
     * 小字库每个字符宽 6 像素、高 8 像素。
     * OLED 的一页（page）高度正好是 8 像素，
     * 所以小字模式下：
     * 1. line 直接对应 page
     * 2. column 要乘 6，换算成像素列坐标
     */
    OLED_SetCursor((uint8_t)(line - 1), (uint8_t)((column - 1) * 6));
}

static uint32_t OLED_Pow(uint32_t x, uint32_t y)
{
    uint32_t result = 1;

    while (y--)
    {
        result *= x;
    }

    return result;
}

void OLED_Clear(void)
{
    uint8_t page;
    uint8_t column;

    for (page = 0; page < 8; page++)
    {
        OLED_SetCursor(page, 0);

        for (column = 0; column < 128; column++)
        {
            OLED_WriteData(0x00);
        }
    }
}

void OLED_ShowChar(uint8_t line, uint8_t column, char character)
{
    uint8_t i;
    uint8_t index = (uint8_t)(character - ' ');

    OLED_SetCursor((line - 1) * 2, (column - 1) * 8);
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_F8x16[index][i]);
    }

    OLED_SetCursor((line - 1) * 2 + 1, (column - 1) * 8);
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_F8x16[index][i + 8]);
    }
}

void OLED_ShowString(uint8_t line, uint8_t column, char *string)
{
    uint8_t i;

    for (i = 0; string[i] != '\0'; i++)
    {
        OLED_ShowChar(line, column + i, string[i]);
    }
}

void OLED_ShowCharSmall(uint8_t line, uint8_t column, char character)
{
    uint8_t i;
    uint8_t index = (uint8_t)(character - ' ');

    /*
     * 6x8 小字库只做了 ASCII 可见字符。
     * 如果传进来的字符超出范围，就用 '?' 代替，
     * 这样至少不会越界访问字库数组。
     */
    if ((character < ' ') || (character > '~'))
    {
        character = '?';
        index = (uint8_t)(character - ' ');
    }

    OLED_SetCursorSmall(line, column);
    for (i = 0; i < 6; i++)
    {
        /*
         * 小字库的一个字符由 6 个字节组成，
         * 每个字节对应“竖向 8 个像素”的一列。
         */
        OLED_WriteData(OLED_F6x8[index][i]);
    }
}

void OLED_ShowStringSmall(uint8_t line, uint8_t column, char *string)
{
    uint8_t i;

    /*
     * 小字字符串本质上就是：
     * 把每个字符一个个按 6x8 的方式画出来，
     * 然后列号不断往后加。
     */
    for (i = 0; string[i] != '\0'; i++)
    {
        OLED_ShowCharSmall(line, column + i, string[i]);
    }
}

void OLED_ShowNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length)
{
    uint8_t i;

    for (i = 0; i < length; i++)
    {
        OLED_ShowChar(line,
                      column + i,
                      (char)(number / OLED_Pow(10, length - i - 1) % 10 + '0'));
    }
}

void OLED_ShowSignedNum(uint8_t line, uint8_t column, int32_t number, uint8_t length)
{
    uint8_t i;
    uint32_t absoluteValue;

    if (number >= 0)
    {
        OLED_ShowChar(line, column, '+');
        absoluteValue = (uint32_t)number;
    }
    else
    {
        OLED_ShowChar(line, column, '-');
        absoluteValue = (uint32_t)(-number);
    }

    for (i = 0; i < length; i++)
    {
        OLED_ShowChar(line,
                      column + i + 1,
                      (char)(absoluteValue / OLED_Pow(10, length - i - 1) % 10 + '0'));
    }
}

void OLED_ShowNumSmall(uint8_t line, uint8_t column, uint32_t number, uint8_t length)
{
    uint8_t i;

    /*
     * 和大字版一样，核心思路都是：
     * 从高位到低位，逐位取出数字，再转成字符显示。
     */
    for (i = 0; i < length; i++)
    {
        OLED_ShowCharSmall(line,
                           column + i,
                           (char)(number / OLED_Pow(10, length - i - 1) % 10 + '0'));
    }
}

void OLED_ShowSignedNumSmall(uint8_t line, uint8_t column, int32_t number, uint8_t length)
{
    uint8_t i;
    uint32_t absoluteValue;

    /*
     * 有符号数显示分两步：
     * 1. 先显示符号位
     * 2. 再显示绝对值
     */
    if (number >= 0)
    {
        OLED_ShowCharSmall(line, column, '+');
        absoluteValue = (uint32_t)number;
    }
    else
    {
        OLED_ShowCharSmall(line, column, '-');
        absoluteValue = (uint32_t)(-number);
    }

    for (i = 0; i < length; i++)
    {
        OLED_ShowCharSmall(line,
                           column + i + 1,
                           (char)(absoluteValue / OLED_Pow(10, length - i - 1) % 10 + '0'));
    }
}

void OLED_ShowHexNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length)
{
    uint8_t i;
    uint8_t singleNumber;

    for (i = 0; i < length; i++)
    {
        singleNumber = (uint8_t)(number / OLED_Pow(16, length - i - 1) % 16);

        if (singleNumber < 10)
        {
            OLED_ShowChar(line, column + i, (char)(singleNumber + '0'));
        }
        else
        {
            OLED_ShowChar(line, column + i, (char)(singleNumber - 10 + 'A'));
        }
    }
}

void OLED_ShowHexNumSmall(uint8_t line, uint8_t column, uint32_t number, uint8_t length)
{
    uint8_t i;
    uint8_t singleNumber;

    /*
     * 十六进制显示和十进制显示思路类似，
     * 只是进制从 10 变成了 16。
     */
    for (i = 0; i < length; i++)
    {
        singleNumber = (uint8_t)(number / OLED_Pow(16, length - i - 1) % 16);

        if (singleNumber < 10)
        {
            OLED_ShowCharSmall(line, column + i, (char)(singleNumber + '0'));
        }
        else
        {
            OLED_ShowCharSmall(line, column + i, (char)(singleNumber - 10 + 'A'));
        }
    }
}

void OLED_ShowBinNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length)
{
    uint8_t i;

    for (i = 0; i < length; i++)
    {
        OLED_ShowChar(line,
                      column + i,
                      (char)(number / OLED_Pow(2, length - i - 1) % 2 + '0'));
    }
}

void OLED_ShowChinese(uint8_t line, uint8_t column, uint8_t num)
{
    uint8_t i;

    OLED_SetCursor((line - 1) * 2, (column - 1) * 8);
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_chinese[num][i]);
    }

    OLED_SetCursor((line - 1) * 2 + 1, (column - 1) * 8);
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_chinese[num][i + 8]);
    }
}

void OLDE_ShowChinese2(uint8_t line, uint8_t column, uint8_t num)
{
    OLED_ShowChinese(line, column, num);
    OLED_ShowChinese(line, column + 1, num + 1);
}

void OLED_Init(void)
{
    volatile uint32_t i;
    volatile uint32_t j;

    for (i = 0; i < 1000; i++)
    {
        for (j = 0; j < 1000; j++)
        {
        }
    }

    OLED_I2C_Init();

    OLED_WriteCommand(0xAE);
    OLED_WriteCommand(0xD5);
    OLED_WriteCommand(0x80);
    OLED_WriteCommand(0xA8);
    OLED_WriteCommand(0x3F);
    OLED_WriteCommand(0xD3);
    OLED_WriteCommand(0x00);
    OLED_WriteCommand(0x40);
    OLED_WriteCommand(0xA1);
    OLED_WriteCommand(0xC8);
    OLED_WriteCommand(0xDA);
    OLED_WriteCommand(0x12);
    OLED_WriteCommand(0x81);
    OLED_WriteCommand(0xCF);
    OLED_WriteCommand(0xD9);
    OLED_WriteCommand(0xF1);
    OLED_WriteCommand(0xDB);
    OLED_WriteCommand(0x30);
    OLED_WriteCommand(0xA4);
    OLED_WriteCommand(0xA6);
    OLED_WriteCommand(0x8D);
    OLED_WriteCommand(0x14);
    OLED_WriteCommand(0xAF);

    OLED_Clear();
}
