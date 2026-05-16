# App Module Map

`App/` 目录用于放应用层和 RTOS 相关代码，不放具体硬件驱动。

- `App.*`
  应用总入口，负责初始化模块和启动任务。
- `AppConfig.h`
  应用级配置项，比如任务周期、栈大小、优先级。
- `AppData.*`
  全局共享数据模型，所有任务都围绕它读写。
- `AppTask.*`
  统一创建系统中的所有任务。
- `TaskAcquire.*`
  采集任务，周期运行采集服务。
- `TaskComm.*`
  通信任务，周期运行通信服务。
- `TaskMonitor.*`
  监控任务，后续可以加状态灯、OLED、心跳、故障检测。
- `AcqService.*`
  采集服务，负责组织采样流程。
- `CommService.*`
  通信服务，负责组织收发流程。
- `ProtocolFrame.*`
  协议帧定义，后续扩展打包、解析、校验。

当前这版采样通道约定：

- `samples[0]`：DHT11 温度
- `samples[1]`：DHT11 湿度
- `samples[2]`：MPU6050 加速度 X
- `samples[3]`：MPU6050 加速度 Y
- `samples[4]`：MPU6050 加速度 Z
- `samples[5]`：MPU6050 角速度 X
- `samples[6]`：MPU6050 角速度 Y
- `samples[7]`：MPU6050 角速度 Z
