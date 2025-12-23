# RT-Thread 以太网授时模块

基于 RT-Thread 操作系统和 STM32F407ZG 开发的以太网 NTP (Network Time Protocol) 授时模块，实现了通过以太网自动同步系统时间的功能。

## 项目简介

本项目实现了一个嵌入式网络时间同步系统，通过以太网连接 NTP 服务器获取准确的时间信息，并自动更新系统时间。支持自定义同步周期和手动同步功能。

## 硬件平台

- **主控芯片**: STM32F407ZG
- **Flash**: 1024 KB
- **RAM**: 128 KB
- **系统时钟**: 168 MHz
- **网络接口**: 以太网 (ETH)

## 软件框架

- **RTOS**: RT-Thread v4.x
- **网络协议栈**: LwIP 2.0.3
- **构建系统**: SCons
- **开发环境**: RT-Thread Studio / IAR EWARM / MDK

## 主要功能

### 1. 自动时间同步
- 支持定时自动同步 NTP 时间
- 可配置同步周期（1小时、6小时、12小时、24小时）
- 默认同步间隔：10 秒（可修改）

### 2. 手动时间同步
- 支持通过命令行手动触发一次时间同步
- 实时显示同步前后的时间信息

### 3. 网络配置
- 默认 IP 地址: 192.168.1.30
- 默认网关: 192.168.1.1
- 默认 NTP 服务器: 192.168.1.125
- NTP 端口: 123

## 快速开始

### 环境准备

1. 安装 [RT-Thread Studio](https://www.rt-thread.org/studio.html) 或配置 SCons 编译环境
2. 准备 STM32F407ZG 开发板，确保以太网接口已连接
3. 配置网络环境，确保开发板与 NTP 服务器在同一局域网

### 编译项目

使用 SCons 编译：
```bash
scons
```

或使用 RT-Thread Studio 导入项目后直接编译。

### 烧录程序

1. 连接 ST-Link 或 J-Link 调试器
2. 使用 RT-Thread Studio 或 STM32CubeProgrammer 烧录固件

### 运行测试

1. 上电启动后，系统会自动初始化以太网
2. 主程序会自动启动 NTP 同步线程（1小时周期）
3. 通过串口终端查看运行日志

## 使用说明

### 命令行接口

项目提供了 MSH (RT-Thread Shell) 命令用于控制 NTP 同步：

#### 1. 启动 NTP 自动同步线程
```bash
ntp_sync_start [周期]
```
参数说明：
- `周期`: 可选参数，单位为小时，支持 1、6、12、24，默认为 10 秒
- 示例：
  ```bash
  ntp_sync_start 1    # 每1小时同步一次
  ntp_sync_start 6    # 每6小时同步一次
  ntp_sync_start 12   # 每12小时同步一次
  ntp_sync_start 24   # 每24小时同步一次
  ```

#### 2. 手动同步一次
```bash
ntp_sync_once
```
立即执行一次 NTP 时间同步，并显示同步结果。

### 示例输出

```
[调试] ntp_sync_thread 线程已启动
同步前自定义系统时间: 1970-01-01 00:00:00
NTP: 2025-12-23 14:30:45
NTP: 自定义系统时间已同步
同步后自定义系统时间: 2025-12-23 14:30:45
```

## 配置说明

### 修改 NTP 服务器地址

编辑 [applications/ntp.c](applications/ntp.c)，修改以下宏定义：

```c
#define NTP_SERVER      "192.168.1.125" // 修改为你的NTP服务器地址
#define NTP_PORT        123
```

### 修改默认同步间隔

编辑 [applications/ntp.c](applications/ntp.c)，修改以下宏定义：

```c
#define NTP_SYNC_DEF_INTERVAL (10 * RT_TICK_PER_SECOND) // 默认同步间隔
```

### 修改网络配置

编辑 [rtconfig.h](rtconfig.h) 或使用 `menuconfig` 配置：

```c
#define RT_LWIP_IPADDR "192.168.1.30"    // 设备IP地址
#define RT_LWIP_GWADDR "192.168.1.1"     // 网关地址
#define RT_LWIP_MSKADDR "255.255.255.0"  // 子网掩码
```

## 项目结构

```
├── applications/
│   ├── main.c              # 主程序入口
│   └── ntp.c               # NTP客户端实现
├── drivers/
│   ├── board.c             # 板级支持包
│   ├── drv_eth.c           # 以太网驱动
│   └── ...                 # 其他外设驱动
├── cubemx/                 # STM32CubeMX配置文件
├── rt-thread/              # RT-Thread内核源码
├── libraries/              # STM32 HAL库
├── rtconfig.h              # RT-Thread配置文件
├── rtconfig.py             # SCons构建配置
└── SConstruct              # SCons构建脚本
```

## 技术特点

1. **高精度授时**: 通过 NTP 协议获取标准时间，精度可达毫秒级
2. **自动重连**: 支持网络断线后自动重连和同步
3. **低功耗**: 采用定时同步策略，减少网络通信频率
4. **易于集成**: 基于 RT-Thread 标准接口，便于移植到其他平台
5. **调试友好**: 提供详细的日志输出，方便开发调试

## NTP 协议说明

NTP (Network Time Protocol) 是用于互联网中时间同步的协议，本项目实现了简化的 SNTP (Simple Network Time Protocol) 客户端：

- **协议版本**: NTP v3
- **工作模式**: Client Mode (Mode 3)
- **传输协议**: UDP
- **端口号**: 123
- **时间精度**: 秒级
- **超时时间**: 2 秒

## 依赖组件

本项目依赖以下 RT-Thread 组件：

- **lwIP**: 轻量级 TCP/IP 协议栈
- **SAL**: Socket 抽象层
- **NETDEV**: 网络设备管理
- **MSH**: RT-Thread Shell
- **DFS**: 虚拟文件系统（可选）

## 常见问题

### 1. NTP 同步失败
- 检查网络连接是否正常（使用 `ping` 命令测试）
- 确认 NTP 服务器地址配置正确
- 检查防火墙是否阻止了 UDP 123 端口

### 2. 网络无法连接
- 检查以太网线缆连接
- 确认 IP 地址配置与网络环境匹配
- 使用 `ifconfig` 命令查看网络接口状态

### 3. 编译错误
- 确保已安装 RT-Thread 开发环境
- 检查 SCons 版本（推荐 3.x）
- 更新 RT-Thread 软件包：`pkgs --update`

## 许可证

本项目采用 Apache-2.0 许可证，详见 RT-Thread 开源协议。

```
Copyright (c) 2006-2025, RT-Thread Development Team

SPDX-License-Identifier: Apache-2.0
```

## 作者信息

- **开发者**: Song
- **创建日期**: 2025-12-11
- **平台**: RT-Thread on STM32F407ZG

## 参考资料

- [RT-Thread 官方文档](https://www.rt-thread.org/document/site/)
- [LwIP 官方文档](https://www.nongnu.org/lwip/)
- [NTP 协议 RFC 5905](https://tools.ietf.org/html/rfc5905)
- [STM32F4 参考手册](https://www.st.com/resource/en/reference_manual/dm00031020.pdf)

## 更新日志

### v1.0.0 (2025-12-11)
- 初始版本发布
- 实现基本的 NTP 客户端功能
- 支持自动和手动时间同步
- 添加 MSH 命令行接口

---

如有问题或建议，欢迎提交 Issue 或 Pull Request！
