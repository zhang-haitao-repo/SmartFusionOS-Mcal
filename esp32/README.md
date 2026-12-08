# SmartFusionOS MCAL · ESP32

基于 ESP-IDF 的 AUTOSAR Classic Platform 风格 MCAL 封装。

## 目录结构

```
esp32/
├── include/           公共标准头文件
│   ├── Std_Types.h    Std_ReturnType / E_OK / boolean / 标准类型
│   ├── Det.h          Default Error Tracer（开发错误上报）
│   └── MemMap.h       内存映射占位（section 宏模式）
├── common/            通用层实现
│   ├── src/Det.c      DET 轻量实现（ESP-IDF 日志输出）
│   └── Doc/           AUTOSAR 通用规范（BSWGeneral / StandardTypes 等）
├── mcal/              MCAL 模块（每个模块 inc/src/Doc）
│   ├── port/          Port Driver  - 引脚配置（方向/模式/上下拉）
│   ├── dio/           Dio Driver   - 数字 I/O 读写（同步无缓冲）
│   ├── mcu/           Mcu Driver   - 时钟与复位控制
│   ├── i2c/           I2C Driver   - Channel/Job/Sequence（R24-11）
│   ├── spi/           SPI Handler/Driver - IB/EB/Job/Sequence
│   └── can/           Can Driver   - 基于 ESP32 TWAI
├── wrapper/           C++ 封装层（预留）
└── CMakeLists.txt     ESP-IDF 组件注册（自动收集所有源文件）
```

## 实现的 API

严格按 AUTOSAR SWS 定义函数签名与错误码（DET）。底层对接 ESP-IDF 驱动：

| 模块 | AUTOSAR 文档 | ESP-IDF 后端 |
|---|---|---|
| Port | SWS_PortDriver | `driver/gpio.h` gpio_config |
| Dio | SWS_DIODriver | `driver/gpio.h` gpio_set/get_level |
| Mcu | SWS_MCUDriver | `soc/rtc.h` rtc_clk_cpu_freq_set |
| I2c | SWS_I2CDriver (R24-11, DRAFT) | `driver/i2c_master.h` |
| Spi | SWS_SPIHandlerDriver | `driver/spi_master.h` |
| Can | SWS_CANDriver | `driver/twai.h` |

## 设计约束

- **Port 是地基**：Dio/I2C/Spi/Can 使用的引脚必须先由 `Port_Init` 配置
- **时钟归 Mcu**：SPI/I2C 不自行配置时钟/PLL，由 `Mcu_InitClock` 完成
- **DET 可替换**：当前 `Det.c` 用 ESP 日志，接入完整 BSW 后可替换为真实 DET
- **回调弱符号**：`Can_RxIndication` / `Spi_SeqEndNotification` 等由上层（CanIf/SpiIf）提供

## 状态与限制

- I2C Target 模式：SWS 中仍为 DRAFT，当前仅实现 Controller 模式
- I2C/Spi 的通信引脚目前为板级默认值，应从 Port 配置读取（待改进）
- Spi EB 通道借用 IB 指针简化实现，完整 EB/IB 分离待补充
- Mcu_SetMode 的睡眠模式为桩实现

## 编译

作为 ESP-IDF 组件使用：把本目录放到工程的 `components/` 下（或配置 COMPONENT_DIRS），
`idf.py build` 时 CMakeLists 会自动收集 `common/src` 和 `mcal/*/src` 下所有 `.c` 文件。
