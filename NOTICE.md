# 轻栏的来源与改动

## TraySense

Copyright (C) 2026 DMTWEAKS

本项目基于 [TraySense v1.3](https://github.com/DMTWEAKS/TraySense/tree/bfd970ba70552521c16278eabe5b717fa75f4fbb) 的 Windows 版本。原版提供硬件采集、任务栏与托盘显示、曲线、布局、传感器保护及可选的网络测速。原版的名称和标志归上游所有，衍生版使用独立名称 QingBar（轻栏）和圆形勾选图标。

保留上游 [GNU Affero General Public License v3.0](LICENSE) 全文和原始 [THIRD_PARTY.md](THIRD_PARTY.md)。后者保留了上游跨平台贡献记录，其中 [m0uz00 的 TraySense-Linux](https://github.com/m0uz00/TraySense-Linux) 是上游 Linux 版本的起点。轻栏仓库仅含 Windows 版本。

## 轻栏 1.0.4 开源版

Copyright (C) 2026 umln

- 2026-12-22，新增 Clash 0.3x 倍率检查、当前选择与活动连接合并判断、任务栏圆标、状态卡片、提醒及静态订阅筛选。整合中文菜单、独立点击区域、高 DPI 布局和详情入口。
- 2026-12-25，发布独立开源副本。分离程序设置与启动项目，加入源码入口，默认不检查原版更新。筛选脚本不预设订阅，动态提供者配置保持原样。编译产物集中在 `build/`，去除专用旧版更新器。任务栏预览由 `render.c` 直接绘制。

本项目采用 GNU AGPL-3.0。软件按现状提供，不提供担保。许可条款及保留声明的要求见 [LICENSE](LICENSE)。

## 其他组件

| 组件 | 贡献者、版本与用途 | 许可 |
| --- | --- | --- |
| [cJSON](https://github.com/DaveGamble/cJSON/tree/v1.7.19) | Dave Gamble 和 cJSON contributors，1.7.19，解析本机控制器返回的数据 | [MIT](cjson/LICENSE) |
| [PawnIO.Modules](https://github.com/namazso/PawnIO.Modules/tree/3cba9cbcbf01824c39d0bfd1ca33f72f98e9d2e6) | namazso，0.2.9，IntelMSR 和 AMDFamily17 两个已签名传感器模块 | [LGPL-2.1-or-later](pawnio/COPYING)，头文件为 0BSD |
| [PawnIO.Setup](https://github.com/namazso/PawnIO.Setup/releases/tag/2.2.0) | namazso，2.2.0，按用户选择从官方发布页下载的驱动安装程序 | 由独立项目提供，不随本仓库分发 |

`pawnio/` 保留上游两个原始签名传感器模块，[pawnio/src](pawnio/src) 同时提供与 0.2.9 对应的 Pawn 源文件和头文件。各文件原有的版权和许可声明均予保留。轻栏编译前校验两个模块的 SHA-256，见 [BUILD.md](BUILD.md)。重新分发编译产物时，请同时提供对应源码和重新构建所需材料。
