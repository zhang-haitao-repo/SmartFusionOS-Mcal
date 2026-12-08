# SmartFusionOS-Mcal

#### Description
SmartFusionOS的硬件抽象层，主要放置不同ECU的Drive驱动。

#### Software Architecture

```
SmartFusionOS-Mcal/
└── esp32/                        ESP32 ECU 的 MCAL 实现
    ├── include/                 公共标准类型 (Std_Types/Det/MemMap)
    ├── common/                  通用层 (DET) + AUTOSAR 通用规范文档
    ├── mcal/{port,dio,mcu,i2c,spi,can}/{inc,src,Doc}
    │                            各 MCAL 模块：头文件 / 实现 / AUTOSAR SWS+RS 文档
    └── CMakeLists.txt           ESP-IDF 组件定义
```

详见 `esp32/README.md`。

#### Instructions

作为 ESP-IDF 组件使用，详见 `esp32/README.md`。


#### Contribution
1. Fork the repository
2. Create Feat_xxx branch
3. Commit your code
4. Create Pull Request
