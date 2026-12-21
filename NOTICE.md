# NOTICE

ChuniDeck 基于 **Catium2006** 的 [Nyanithm_firmware](https://github.com/Catium2006/Nyanithm_firmware) 开发，遵循 **Mozilla Public License 2.0（MPL-2.0）**。

- 上游项目：Nyanithm_firmware（CHUNITHM 手台 RP2040 固件）
- 上游作者：Catium2006
- 二次开发与修改：Rachellwell，2026
- 修改说明：重命名为 ChuniDeck；重构输入采样 / HID 报告节拍、配置存储、串口超时、灯效映射等（详见 README「相比上游的改进」）

原始版权声明保留在各源文件头部。以下文件按上游要求保留原始版权与许可信息：

```
./include/device/cy8cmbr3116.h
./include/device/vl53l0x.h
./include/usb/tsub_config.h

./src/cy8cmbr3116.cpp
./src/usb_descriptors.c
./src/vl53l0x.cpp

./pico_sdk_import.cmake
```
