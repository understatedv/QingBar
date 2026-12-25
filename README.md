# 轻栏 · 倍率助手

**在 Windows 任务栏看一眼，就知道当前连接有没有用上标注 0.3x 的节点。**

轻栏把 Clash Verge Rev 的倍率提醒和 CPU、内存、温度等硬件读数放在一起。切换策略组后，旧连接可能还在走原来的节点。轻栏同时检查**当前选择**和**仍然活跃的连接**，点开圆标就能看到具体是哪一条。

| 已确认 0.3x | 需要查看 |
| --- | --- |
| ![浅色任务栏，绿色对勾及硬件读数](docs/safe.png) | ![深色任务栏，黄色问号及硬件读数](docs/question-dark.png) |
| ![连接按节点分组，全部标注为 0.3x](docs/safe-card.png) | ![明细将非 0.3x 的连接排在前面](docs/danger-card.png) |

## 怎么看

- **绿色对勾**表示这次检查中涉及的代理节点都有明确的 0.3x 标签，例如 `[0.3X]`、`[0.30×]`、`【0.3倍】`。
- **黄色问号**表示需要看详情。其他倍率、缺少标签、标签冲突、直连、没有可判断的连接或控制器离线，都可能显示问号。发现其他倍率时，详情卡用红色标出对应节点。
- **每分钟检查一次**。切换节点后可以点圆标立即检查。上次检查过期后，旧的绿勾会失效。倍率取自节点名称，实际流量计费以服务商为准。

## 开始使用

1. 在 Windows 10 或 11 x64 上下载并解压 [源码 ZIP](https://github.com/understatedv/QingBar/archive/refs/heads/main.zip)。按 [编译说明](BUILD.md) 准备 MinGW-w64，在源码目录的 PowerShell 中离线运行 `.\build.ps1`。
2. 双击 `build\QingBar.exe`。硬件监控可以单独使用。要查看倍率，请先启动 Clash Verge Rev，确保本机控制器可用。
3. 鼠标悬停在圆标上查看摘要，点击查看节点、策略组和连接数。鼠标悬停在硬件读数上可看曲线，点击读数会打开任务管理器。
4. 右键可选择硬件读数、任务栏位置、刷新间隔和异常提醒。硬件刷新可选 1、2、5 秒，倍率检查间隔独立。

## 数据与可选功能

倍率检查只向本机 `127.0.0.1` 发起只读请求。控制器端口和访问密钥从当前用户的 Clash Verge Rev 配置中读取，供本次请求使用。轻栏不上传节点、密钥或连接记录。请避免在公开问题中贴出完整配置和真实节点截图。

| 功能 | 什么时候启用 |
| --- | --- |
| CPU 温度 | 可从右键菜单启用。部分处理器需要管理员权限和已签名的 PawnIO 驱动，安装前会询问。 |
| 测速 | 手动选择后向 Cloudflare 传输测速数据，会消耗流量。 |
| 原版更新 | 默认关闭。开启后检查 TraySense 上游版本，轻栏不会自动替换程序。 |
| 开机自启 | 默认关闭。开启后使用独立的 QingBar 启动项。 |
| 0.3x 筛选脚本 | 需要手动复制并配置。仅查看倍率时完全不需要。 |

<details>
<summary>可选的静态订阅筛选</summary>

右键选择「倍率助手 → 复制 0.3x 限制脚本」，也可以查看 [guard.js](guard.js)。先备份已有的扩展脚本，在脚本开头将 `targetProfile` 设置为需要处理的完整订阅名称，再在 Clash Verge Rev 的扩展脚本中应用。

默认留空时不做任何改动。名称不匹配或配置使用动态提供者时也会跳过。命中指定的静态订阅后，脚本只保留标签明确的目标节点。没有合适候选项时，受影响的策略组可能会拒绝连接。要撤销，恢复原有脚本并重新应用配置。此操作不修改订阅源。

</details>

## 作者与许可

- **Clash 0.3x 倍率助手**由 [umln](https://github.com/understatedv) 原创，包括倍率识别、活动连接与策略组检查、提醒和可选筛选脚本。轻栏整合了中文菜单、状态卡片与任务栏交互。
- **硬件监控与任务栏基础**来自 [DMTWEAKS 的 TraySense v1.3](https://github.com/DMTWEAKS/TraySense/tree/v1.3)。Copyright (C) 2026 DMTWEAKS。感谢原作者及[上游贡献者](https://github.com/DMTWEAKS/TraySense/graphs/contributors)。
- **JSON 解析**使用 Dave Gamble 和 cJSON 贡献者的 [cJSON](https://github.com/DaveGamble/cJSON/tree/v1.7.19)。**CPU 传感器支持**使用 namazso 的 [PawnIO.Modules](https://github.com/namazso/PawnIO.Modules/tree/0.2.9)。

轻栏是独立维护的 Windows 中文衍生版，按 [GNU AGPL-3.0](LICENSE) 发布。请保留原作者和各组件的声明，分发修改版时一并提供相应源码。详见[修改和贡献说明](NOTICE.md)及[上游第三方声明](THIRD_PARTY.md)。
