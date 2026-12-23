# BlogVT

BlogVT 是一个面向 Windows x64 的 Intel VT-x / EPT 实验项目。项目基于 TinyVT 改进，包含内核驱动端的虚拟化初始化、EPT 相关逻辑，以及一个用于演示用户态与内核态交互的示例程序。

> **注意：**这是涉及内核和 CPU 虚拟化的实验性代码。错误使用可能导致系统崩溃、数据丢失或系统无法启动。请仅在自有且可恢复的测试设备或虚拟机中评估，提前备份数据；不要在生产环境或未经授权的设备上使用。稳定性测试记录极少，请勿将其视为可直接用于生产的驱动。

## 项目内容

- **BlogVT**：WDM 内核驱动项目，包含 VT 初始化、VMCS/EPT 管理、VM-exit 处理及 EPT hook 相关实现。
- **GuestRing3**：用户态示例项目，展示与驱动交互的代码结构。

## 环境与限制

- 面向 Windows x64 和支持 Intel VT-x/EPT 的平台；请在固件设置中确认虚拟化功能可用。
- 驱动入口会检查虚拟化支持，并明确拒绝启用五级分页（LA57）的环境；处理器、固件、Windows 版本及驱动环境都可能影响结果。
当前代码应按 x64 Intel 平台评估。
## 已测试系统

| 操作系统 | 测试结果 |
| --- | --- |
| Windows 11 25H2 | 连续运行数小时，未观察到异常 |
| Windows 10 22H2 | 连续运行数小时，未观察到异常 |
## 构建

使用安装了 **Visual Studio C++ 工具链、Windows SDK 和 WDK** 的 Windows 开发环境：

1. VS2022 or VS2026 打开 `BlogVT.sln`。
> 2026可能导致依赖 immintrin.h 或 ammintrin.h 头的驱动程序构建失败，并出现编译器警告 C4392。
>
> 这是微软的问题 https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk
2. 选择 `x64` 平台，并按需选择 `Debug` 或 `Release` 配置。
3. 生成解决方案。若出现工具集或 SDK 版本不匹配，请根据本机安装情况调整项目配置。


## 目录结构

```text
BlogVT.sln                 Visual Studio 解决方案
BlogVT/                     内核驱动、VT/EPT 与 hook 实现
GuestRing3/                 用户态交互示例
docs/TESTED_ENVIRONMENTS.md 测试环境记录
```

## 安全与使用范围

本项目仅供学习、研究和经授权的兼容性测试。请遵守适用法律、组织政策及设备所有者要求。使用者需自行评估稳定性与风险，并承担由此产生的后果。


