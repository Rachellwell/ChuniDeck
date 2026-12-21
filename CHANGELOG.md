# Changelog

本项目的所有重要变更记录在此。

## [1.0.0] - 2026-12-21

基于 [Catium2006/Nyanithm_firmware](https://github.com/Catium2006/Nyanithm_firmware) 的首个 ChuniDeck 版本。

### 新增

- 项目更名为 **ChuniDeck**（固件、CMake 目标、USB 字符串、源码与文档）
- **Web Serial 控制台**（`docs/index.html`，单文件零依赖）：实时 32 通道触摸 + 6 Air 显示、完整配置读写、灯效测试、进入 BOOTSEL
- `cfg2 bit0`：Air 感应左右反转，兼容旧配置
- GitHub Actions：自动编译 Pico 固件并上传构建产物，打 tag 自动附加 Release
- 完整 README（特性、硬件、键位、协议、配置布局、FAQ）与 NOTICE 署名说明

### 修复与稳定性

- 修复 16 灯模式从未生效：`FORCE16LEDS` 现在将 31 灯逻辑帧均匀映射到 16 颗物理灯珠
- 修复触摸光效反馈开关无效：触摸白色反馈由 `cfg0 bit3` 控制
- 修复输入延迟不生效：`latency`（×2 ms）统一在 2 ms 输入管线中缓存，Normal / 4K / 6K 均通过 core 1 固定节拍发送 HID 报告
- 修复 4K / 6K 主循环满载：每轮 `sleep_ms(1)`，灯效仅在数据变化时刷新
- 配置存储加固：读取校验 XOR、字段越界清洗、擦除后页码复位、首次保存先擦除、写入后回读校验
- 串口读数带 50 ms 超时：截断帧丢弃，不再阻塞主循环；移除协议输出中的调试字符串
- 触摸芯片初始化限时 6 秒，ToF 逐路探测并记录在位状态，缺失传感器不阻塞启动
- 修复 32" 硬件判断错误（`hwVer == 2 || hwVer == 4` → `HW_32_V2`）
- WS2812 驱动修正 `delete[]`、缓冲区清零、`setColor` 越界保护
- 统一状态灯 / 灯带刷新入口 `flushControllerLeds()`

### 兼容性

- API level `0x11`、串口命令 `0xAF`–`0xB8`、HID 报告描述符、128 字节配置布局保持不变
