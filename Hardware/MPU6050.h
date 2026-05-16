#ifndef __MPU6050_H
#define __MPU6050_H

#include <stdint.h>

/*
 * MPU6050 模块接线约定
 * SCL -> PB10
 * SDA -> PB11
 * VCC -> 3.3V
 * GND -> GND
 *
 * AD0 接地时，器件 7 位地址通常是 0x68。
 * AD0 接高时，器件 7 位地址通常是 0x69。
 *
 * 当前这份驱动默认按 0x68 来写。
 */

/*
 * 这是“已经换算成物理量”的数据结构。
 * 也就是说，外部模块拿到它时，不需要再去关心寄存器高低字节怎么拼接。
 *
 * accelX/Y/Z:
 * 单位是 g
 *
 * gyroX/Y/Z:
 * 单位是 dps（degree per second，度每秒）
 *
 * temperatureC:
 * 单位是摄氏度
 */
typedef struct
{
    float accelX;
    float accelY;
    float accelZ;
    float gyroX;
    float gyroY;
    float gyroZ;
    float temperatureC;
} MPU6050_Data_t;

/*
 * 初始化 MPU6050。
 * 主要完成：
 * 1. 初始化软件 I2C 引脚
 * 2. 配置 MPU6050 常用寄存器
 * 3. 读取 ID 确认器件在线
 * 4. 做一次陀螺仪零偏校准
 */
void MPU6050_Init(void);

/*
 * 读取 WHO_AM_I 寄存器。
 * 正常情况下应该返回 0x68。
 * 如果返回 0，通常表示通信失败。
 */
uint8_t MPU6050_GetID(void);

/*
 * 读取一组完整数据，并换算成物理量。
 * 返回值：
 * 0 -> 读取失败
 * 1 -> 读取成功
 */
uint8_t MPU6050_ReadData(MPU6050_Data_t *data);

#endif
