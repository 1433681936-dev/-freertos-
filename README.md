# 基于 FreeRTOS 的 STM32 数据采集通信系统

本项目基于 STM32F10x 和 FreeRTOS 搭建多传感器数据采集系统，实现 DHT11 温湿度采集、MPU6050 六轴数据采集、OLED 监控显示和串口通信框架。

## 项目特点

- 使用 FreeRTOS 拆分采集任务、通信服务任务和 OLED 监控显示任务
- 采集任务周期为 100ms，通信服务任务周期为 50ms，OLED 监控显示任务周期为 500ms
- DHT11 采用单总线时序读取，约 1s 实际刷新一次并缓存最近有效数据
- MPU6050 使用软件模拟 I2C 完成寄存器读写、ID 检测和六轴数据读取
- 统一维护 8 路采样通道：温度、湿度、加速度 XYZ、角速度 XYZ
- USART1 串口配置为 9600bps，并预留协议帧与通信服务框架
- OLED 显示 MPU6050 ID、读取状态、三轴加速度和温湿度数据

## 硬件组成

- 主控：STM32F10x
- 实时系统：FreeRTOS
- 温湿度传感器：DHT11
- 姿态传感器：MPU6050
- 显示：OLED
- 通信：USART1，9600bps

## 目录结构

```text
App/         应用层任务、数据模型、采集服务和通信服务
Hardware/    DHT11、MPU6050、OLED、串口等硬件驱动
FreeRTOS/    FreeRTOS 内核与配置
Library/     STM32 标准外设库
Start/       启动文件与系统文件
System/      延时等系统工具
User/        主函数和中断配置
```

## 软件架构

项目采用分层结构组织代码：`AppData` 负责共享数据模型，`AcqService` 负责组织传感器采集流程，`TaskAcquire`、`TaskComm`、`TaskMonitor` 分别负责采集、通信和监控显示任务，硬件驱动层负责具体外设时序与寄存器操作。

## 开发环境

- Keil MDK
- STM32 标准外设库
- FreeRTOS
