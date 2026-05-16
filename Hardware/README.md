# Hardware Module Map

`Hardware/` 目录只保留和具体外设、引脚、底层驱动直接相关的模块。

- `LED.*`
  LED 指示灯驱动。
- `Key.*`
  按键驱动。
- `OLED.*`
  OLED 显示驱动和字库。
- `PWM.*`
  PWM 输出驱动。
- `Serial.*`
  串口底层驱动。
- `SysTick.*`
  SysTick 相关初始化。
- `DHT11.*`
  温湿度传感器驱动骨架，建议 DATA 接 `PB12`。
- `MPU6050.*`
  六轴传感器驱动骨架，建议 I2C 接 `PB6/PB7`。
- `FlashParam.*`
  内部 Flash 参数存储骨架，用于保存阈值、周期等配置。

如果后面新增 ADC、I2C 传感器、SPI 设备、485 收发器驱动，也建议继续放在这个目录。
