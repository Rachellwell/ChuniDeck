<div align="center">
  <img src="docs/banner.svg" alt="ChuniDeck banner" width="100%">
  <h1>ChuniDeck</h1>
  <p><strong>为 CHUNITHM 手台打造的 RP2040 / Raspberry Pi Pico 固件</strong></p>
  <p>电容触摸 · 激光测距 / 红外 Air 感应 · NKRO USB 键盘 · WS2812 灯效 · Windows 动态照明 · Web Serial 调参</p>

  [![License: MPL 2.0](https://img.shields.io/badge/license-MPL--2.0-9b8cff.svg)](LICENSE)
  [![Build](https://img.shields.io/github/actions/workflow/status/Rachellwell/ChuniDeck/build.yml?branch=main&label=build&logo=github)](https://github.com/Rachellwell/ChuniDeck/actions/workflows/build.yml)
  [![MCU](https://img.shields.io/badge/MCU-RP2040%20%2F%20Pico-31e6d6.svg)](https://www.raspberrypi.com/documentation/microcontrollers/)
  [![Protocol](https://img.shields.io/badge/API-0x11-ff6fb5.svg)](#串口协议)
  [![Web Panel](https://img.shields.io/badge/Web%20Serial-Panel-31e6d6.svg)](https://rachellwell.github.io/ChuniDeck/)
</div>

> [!NOTE]
> ChuniDeck 基于 [Catium2006/Nyanithm_firmware](https://github.com/Catium2006/Nyanithm_firmware)（MPL-2.0）重构与增强，保留原有串口协议（API 0x11）、HID 报告描述符和 128 字节配置布局，桌面端插件可直接使用。

![ChuniDeck Web Serial 控制台](docs/preview.png)

## ✨ 特性

- **32 通道电容触摸** — 双 CY8CMBR3116，上电自动识别 / 写入配置；I²C 探活带超时，不再无限等待
- **6 路 Air 感应** — 4/5 路 VL53L0X（经 PCA9545 多路复用）或 TCA9539 + 红外对管；`airMin` / `airMax` 可分档判定
- **多种输入模式**
  - `Normal`：32 通道滑动条 + 6 Air，可分别映射为 NKRO 键盘 / 输出到外部程序
  - `4K`：四分区，对应 `K J F D`
  - `6K`：六分区，对应 `A S D J K L`
- **统一 2 ms 输入管线** — 三档模式共用同一套固定节拍采样与延迟缓冲，`latency`（×2 ms）对 HID 报告真实生效
- **WS2812 灯效** — 31 颗逻辑灯珠；`16 灯映射模式` 自动将整条灯带效果均匀采样到 16 颗物理灯珠，兼容 16 灯手台
- **Windows 动态照明** — HID LampArray（31 lamps），可通过配置位开关
- **Web Serial 控制台** — 单文件 Web 应用：实时输入监视、配置读写、灯效测试、进入 BOOTSEL；无需安装驱动或上位机软件
- **配置安全** — 128 字节配置带 XOR 校验，读写带超时，字段越界自动清洗；Flash 环形分页存储并回读校验
- **兼容原版生态** — 保持 `0xAF`–`0xB8` 串口命令、HID 报告格式与 128 字节配置结构

## 🧩 硬件支持

| 部件 | 接口 / 地址 | 说明 |
| --- | --- | --- |
| RP2040（Pico） | — | 主控，`PICO_BOARD=pico` |
| CY8CMBR3116 ×2 | I²C0 `0x43` / `0x44`（配置期 `0x37`） | 32 通道触摸；支持 `0x44` / `0x43` 配置模板自动烧录 |
| VL53L0X ×4/5 | I²C1 `0x29`，PCA9545 通道 0–3/4 | `hwVer=3`（27" v2）4 路；`hwVer=4`（32" v2）5 路 |
| TCA9539 + 红外对管 | I²C1 `0x74` | 检测到即替代 ToF 作为 Air 输入 |
| WS2812 / 16-LED | PIO0 SM0，GPIO15；内部状态灯 GPIO16 | 31 颗逻辑帧，16 灯模式自动压缩映射 |
| USB | CDC + 2×HID（键盘 + LampArray） | VID `0xCafe` / PID `0x4009`，2000 级 NKRO 位图键盘 |

<details>
<summary>引脚定义（<code>include/config/gpio_def.h</code>）</summary>

| 功能 | GPIO |
| --- | --- |
| I²C0 SDA / SCL | 12 / 13 |
| I²C1 SDA / SCL | 6 / 7 |
| PCA9545 RESET | 4 |
| TOF RESET | 5 |
| LED_CONTROLLER | 15 |
| LED_INTERNAL | 16 |
| 按键 UP / DOWN / PUSH | 1 / 3 / 2 |
| 3116 RST0 / RST1 | 14 / 26 |

</details>

## 🎮 键位映射

| 模式 | 分区 | 键位 |
| --- | --- | --- |
| Normal | 32 通道 × 2（原厂硬件位序） | 由 `chunihook` 插件按触摸 / Air 位图读取；`cfg1` 可将滑块 / Air 直接映射为键盘 |
| 4K | 8 通道 / 区 | 区 0 `K` · 区 1 `J` · 区 2 `F` · 区 3 `D` |
| 6K | 4 通道 / 区（CH 30–27、26–23、22–19、14–11、10–7、6–3） | 区 0 `L` · 区 1 `K` · 区 2 `J` · 区 3 `D` · 区 4 `S` · 区 5 `A` |

> 键位沿用 Nyanithm 的 NKRO 位图描述符（Report ID 0，15 字节），游戏侧无需额外映射。

## 🚀 快速开始

### 1. 烧录固件

1. 从 [Releases](https://github.com/Rachellwell/ChuniDeck/releases/latest) 下载 `ChuniDeck.uf2`
2. 按住 Pico 的 `BOOTSEL` 插入 USB，出现 `RPI-RP2` 磁盘
3. 将 `ChuniDeck.uf2` 拖入该磁盘，设备自动重启

也可以使用在线控制台的「进入 BOOTSEL」按钮（发送 `0xB8`）直接重启到烧录模式。

### 2. 打开 Web 控制台

- 在线版：<https://rachellwell.github.io/ChuniDeck/>（GitHub Pages）
- 离线版：用 Chrome / Edge 直接打开 `docs/index.html`

点击「连接设备」选择 `ChuniDeck CDC` 所在串口。支持：

- 32 通道触摸 + 6 Air 实时状态
- 硬件型号、模式、Air 阈值、偏移、亮度、延迟
- 触摸 / Air 键盘、左右反转、16 灯映射、触摸光效、LampArray 开关
- 彩虹 / 纯色灯效测试，恢复默认，进入 BOOTSEL

### 3. 从源码构建

需要 Raspberry Pi Pico SDK **2.2.0** 与 Arm GNU Toolchain **14.2.Rel1**（CMake ≥ 3.13，Ninja 可选）：

```bash
git clone https://github.com/Rachellwell/ChuniDeck.git
cd ChuniDeck
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S . -B build -G Ninja -DPICO_BOARD=pico
cmake --build build -j
# 产物：build/ChuniDeck.uf2
```

仓库内置 [GitHub Actions workflow](.github/workflows/build.yml)，每次推送自动编译并上传 `ChuniDeck-firmware` 构建产物。

## 🖥️ 串口协议

串口为 USB CDC 虚拟串口（115200 8N1），命令为单字节 + 定长载荷。

| 命令 | 值 | 方向 | 响应 | 说明 |
| --- | --- | --- | --- | --- |
| `CMD_GET_API_LEVEL` | `0xAF` | 上位机 → 设备 | 1 B：`0x11` | 协议版本 |
| `CMD_DEV_DETECT` | `0xB0` | 上位机 → 设备 | 1 B：`0xB0` | 握手 / 探活 |
| `CMD_GET_INPUT` | `0xB1` | 上位机 → 设备 | 33 B | 32 路触摸（`>0` 为激活）+ 1 B Air 位图（bit0–5） |
| `CMD_SET_LED` | `0xB2` | 上位机 → 设备，96 B | — | 31 组 `B,R,G`；受 `lightLimit` 与间隙减亮约束 |
| `CMD_CFG_READ` | `0xB3` | 上位机 → 设备 | 128 B | 从 Flash 读取并校验、清洗配置 |
| `CMD_CFG_SAVE` | `0xB4` | 上位机 → 设备 | — | 将 RAM 配置写入 Flash（环形分页 + 回读校验） |
| `CMD_CFG_ERASE` | `0xB5` | 上位机 → 设备 | — | 擦除配置扇区并立即恢复默认值 |
| `CMD_CFG_SET` | `0xB6` | 上位机 → 设备，128 B | — | 校验 XOR 后写入 RAM |
| `CMD_LOAD3116CONFIG` | `0xB7` | 上位机 → 设备，129 B | — | 地址 + 128 B，烧录 CY8CMBR3116 配置 |
| `CMD_FLASHING` | `0xB8` | 上位机 → 设备 | — | 重启进入 USB BOOTSEL |

### 配置布局（`controller_config`，128 字节，小端序）

| 偏移 | 字段 | 说明 |
| --- | --- | --- |
| 0 | `magic` | `0x88` |
| 1 | `cfgVer` | `0x03` |
| 2 | `hwVer` | `3` = 27" v2（4 ToF），`4` = 32" v2（5 ToF） |
| 3 | `cfg0` | bit0 16 灯映射 · bit1 间隙减亮 · bit2 LampArray · bit3 触摸光效反馈 |
| 4 | `cfg1` | bit0 滑块键盘 · bit1 Air 键盘 · bit2 左右反转触摸 |
| 5 | `cfg2` | bit0 左右反转 Air（ChuniDeck 扩展，旧配置为 0 时行为不变） |
| 6 | `cfg3` | 保留 |
| 7 | `controller_mode` | `0` Normal · `1` 4K · `2` 6K |
| 8–9 | `airMax` | Air 上限（mm，默认 400） |
| 10–11 | `airMin` | Air 下限（mm，默认 50） |
| 12–21 | `heightOffset[5]` | 5 路 ToF 高度偏移（mm） |
| 22 | `lightLimit` | 亮度 0–255 |
| 23 | `latency` | 附加输入延迟，单位 2 ms，0–15 |
| 24–126 | `reserved[103]` | 保留，写 0 |
| 127 | `xorSum` | 前 127 字节 XOR |

## 🛠️ 相比上游的稳定性与逻辑改进

- **修复 16 灯模式从未生效** — `FORCE16LEDS` 现在通过 `flushMapped(16)` 将 31 灯逻辑帧均匀映射到 16 颗物理灯珠
- **真正实现触摸光效反馈开关** — `rainbow` 的触摸白色反馈由 `cfg0 bit3` 控制，不再恒开
- **输入延迟统一 2 ms 帧管线** — 修复原先延迟只在串口轮询时移动、HID 报告不可见的问题；`Normal / 4K / 6K` 的键盘报告全部由 core 1 以固定 2 ms 节拍发送，避免双核并发调用 TinyUSB HID API 的竞态
- **4K / 6K 主循环降载** — 每轮 `sleep_ms(1)`，不再满载刷灯与高频发送 HID
- **配置存储加固** — 读取时校验 XOR；越界字段自动清洗；修复擦除后下一次保存写到 page 1 导致配置丢失的问题；首次写入先擦除；写入后回读校验
- **串口帧超时** — 配置 / 灯效 / 3116 载荷读取均带超时，截断帧直接丢弃，不阻塞主循环；移除协议输出中的 `printf` 调试文本
- **硬件初始化不卡死** — CY8CMBR3116 等待限时 6 秒并给出状态灯（白 / 蓝 / 绿 / 红），ToF 逐路探测记录在位状态，缺失传感器不再阻塞启动
- **修复 32" 硬件判断错误** — 原代码 `hwVer == 2 || hwVer == 4` 修正为 `HW_32_V2`，并按实际探测到的 ToF 掩码读取
- **WS2812 驱动** — `delete[]` 修正、`setColor` 越界保护、缓冲清零
- **新增左右反转 Air** — `cfg2 bit0`
- **新增 Web Serial 控制台** — 零依赖单文件，带请求串行化和定长响应校验

## 📁 目录结构

```
ChuniDeck/
├─ src/            # 固件源码（HID / CDC / 配置 / 传感器 / 灯效）
├─ include/        # 头文件（device / config / share / software / usb）
├─ docs/           # Web Serial 控制台与资源（GitHub Pages）
├─ .github/        # CI 自动构建
├─ CMakeLists.txt
├─ LICENSE         # MPL-2.0
└─ NOTICE.md       # 上游署名与修改说明
```

## ❓ FAQ

- **状态灯含义**：白 = 探测中；蓝 = 双触摸芯片就绪；绿 = 仅检测到单芯片（触摸不可用）；红 = 未检测到触摸芯片。
- **插上后设备名**：`ChuniDeck Controller`（CDC / HID 键盘 / HID LampArray 三个接口）。
- **换模式后没变化**：写入配置后重新插拔 USB。
- **灯效测试没反应**：灯效测试仅在 Normal 模式且未启用 LampArray 时生效。

## 🙏 致谢与许可

- 上游固件：[Catium2006/Nyanithm_firmware](https://github.com/Catium2006/Nyanithm_firmware)，作者 **Catium2006**，MPL-2.0
- TinyUSB、Raspberry Pi Pico SDK 及 VL53L0X / WS2812 相关驱动作者
- 二次开发：[Rachellwell](https://github.com/Rachellwell)

本仓库依据 **Mozilla Public License 2.0** 发布，原始版权声明保留在各源文件头部，修改说明见 [NOTICE.md](NOTICE.md)。
