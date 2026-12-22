# GD32F470VIT6 RS485 通信测试工程

基于 GD32F470VIT6（LQFP100）的 RS485 双向通信测试工程，使用 GD32F4xx 标准外设库。

## 硬件连接

| 引脚 | 功能 | 说明 |
| --- | --- | --- |
| PA2（25 脚） | USART1_TX | 复用功能 AF7，连接 485 芯片 DI |
| PA3（26 脚） | USART1_RX | 复用功能 AF7，连接 485 芯片 RO |
| PC2（17 脚） | RS485 方向控制 | 推挽输出，高电平发送，低电平接收 |
| PC13 | LED 指示 | 推挽输出，低电平点亮，每收到一帧翻转一次 |
| 外部晶振 | HXTAL 8MHz | PLL 倍频至 240MHz，APB1 = 60MHz |

## 软件功能

- **系统时钟**：外部 8MHz 晶振经 PLL 配置为 240MHz 系统时钟（`system_gd32f4xx.c`）。
- **SysTick 与延时**：1ms 中断递增 tick，提供 `get_tick()` 和 HAL 风格的 `delay_ms()`（支持 tick 溢出回绕）。
- **RS485 串口（USART1）**
  - 波特率 115200，8 位数据，1 位停止位，无校验。
  - 接收：DMA0 通道 5（SUBPERI4）搬运到 256 字节缓冲区，配合 USART1 空闲中断（IDLE）识别一帧结束，计算帧长度并置位 `usart1_rx_flag`。
  - 发送：`usart1_send_data()` 自动控制 PC2 方向引脚，逐字节发送并等待 TC 后切回接收；发送期间关闭接收与空闲中断，避免自收误触发。
  - 信号反相补偿：由于 485 A/B 线接反导致信号反相，已通过 `usart_invert_config()` 对 TX/RX 引脚反相补偿（若硬件对调 A/B 线，可删除该两行配置）。
- **printf 重定向**：不使用 MicroLIB，通过 `fputc()` 将 `printf` 输出重定向到 USART1（RS485），并关闭半主机模式。
- **双向通信测试逻辑**（`main.c`）
  - 上电发送 `RS485 test ready`。
  - 主循环检测到接收完成标志后，打印 `REC[长度]:数据`，并翻转 PC13 LED 指示收到数据。

## 使用说明

1. 用 Keil MDK 或 EIDE 打开工程，编译并下载到开发板。
2. 将 USB 转 RS485 模块的 A、B 接到板子 485 接口，串口助手设置为 **115200、8N1**。
3. 上电后串口助手应收到 `RS485 test ready`。
4. 发送任意数据，板子应回显 `REC[长度]:数据`，同时 PC13 LED 翻转一次。

## 工程结构

- `main.c`：主程序与 485 回显测试逻辑
- `user/user_usart.c/.h`：USART1 配置、DMA + 空闲中断接收、RS485 发送、printf 重定向
- `user/user_gpio.c/.h`：LED（PC13）与 485 方向引脚（PC2）配置
- `systick.c/.h`：SysTick 与毫秒延时
- `gd32f4xx_it.c/.h`：中断服务函数（SysTick、USART1）
- `gd32f470.cfg`：OpenOCD 下载配置（GD32F470，Cortex-M4，2MB Flash）
