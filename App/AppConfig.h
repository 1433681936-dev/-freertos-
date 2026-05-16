#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

/*
 * ============================================================
 * 一、任务周期配置
 * ============================================================
 *
 * 单位全部是毫秒。
 *
 * 采集任务：
 * 周期性去读取 DHT11、MPU6050 等传感器
 *
 * 通信任务：
 * 周期性处理串口发送、接收、协议打包等
 *
 * 监控任务：
 * 周期性刷新 OLED、显示状态、做简单监控
 */
#define APP_TASK_PERIOD_ACQUIRE_MS      100U
#define APP_TASK_PERIOD_COMM_MS         50U
#define APP_TASK_PERIOD_MONITOR_MS      500U

/*
 * ============================================================
 * 二、任务栈大小配置
 * ============================================================
 *
 * FreeRTOS 的任务栈大小单位不是“字节”，
 * 而是“word（字）”。
 *
 * 在 Cortex-M3 上：
 * 1 word = 4 字节
 *
 * 所以：
 * 256 words 大约等于 1024 字节
 */
#define APP_TASK_STACK_ACQUIRE_WORDS    256U
#define APP_TASK_STACK_COMM_WORDS       256U
#define APP_TASK_STACK_MONITOR_WORDS    192U

/*
 * ============================================================
 * 三、任务优先级配置
 * ============================================================
 *
 * 数字越大，优先级越高。
 *
 * 当前思路是：
 * 采集 > 通信 > 监控
 *
 * 也就是说：
 * 1. 先保证传感器数据采集
 * 2. 再保证数据传输出去
 * 3. 最后才是显示和监控
 */
#define APP_TASK_PRIORITY_ACQUIRE       3U
#define APP_TASK_PRIORITY_COMM          2U
#define APP_TASK_PRIORITY_MONITOR       1U

/*
 * ============================================================
 * 四、应用数据规模配置
 * ============================================================
 *
 * APP_SENSOR_CHANNEL_MAX：
 * 系统里最多保留多少路采样数据
 *
 * APP_FRAME_PAYLOAD_MAX：
 * 一帧通信数据里，最多允许多少字节有效载荷
 */
#define APP_SENSOR_CHANNEL_MAX          8U
#define APP_FRAME_PAYLOAD_MAX           64U

#endif
