# 在 Windows 上构建轻栏

适用系统为 Windows 10 或 11 x64。准备 PowerShell、MinGW-w64 x64 的 `gcc.exe` 与 `windres.exe`。已在 [w64devkit 2.12.1](https://github.com/skeeto/w64devkit/releases/tag/v2.12.1) 的 GCC 16.2.0 上验证。Node.js 只用于额外检查筛选脚本。

## 第一次编译

在下载并解压的源码目录打开 PowerShell。如果编译器已经在 PATH 中，可略过第一行。否则按实际安装位置修改路径。

```powershell
$env:QINGBAR_GCC = 'C:\w64devkit\bin'
.\build.ps1 -TestUI
```

两个传感器模块已随源码打包。脚本先核对文件摘要，再在本机离线编译。它会执行本地检查，不会启动主程序、读取正在运行的 Clash 配置、安装驱动或启用自启动。生成文件如下。

| 文件 | 用途 |
| --- | --- |
| `build\QingBar.exe` | 日常使用的程序，右键可退出 |
| `build\QingBarChecks.exe` | 检查标签、连接链、策略组和控制器配置解析 |
| `build\qa\` | 指定 `-TestUI` 时生成的布局检查程序和界面预览 |

## 检查传感器资源和筛选脚本

`pawnio/` 中的签名模块来自 TraySense v1.3，文件摘要与 [THIRD_PARTY.md](THIRD_PARTY.md) 一致。下列链接指向相同文件的固定版本，可供比对或恢复缺失文件。编译轻栏无需安装驱动或联网。

| 文件 | SHA-256 |
| --- | --- |
| [IntelMSR.bin](https://raw.githubusercontent.com/DMTWEAKS/TraySense/bfd970ba70552521c16278eabe5b717fa75f4fbb/pawnio/IntelMSR.bin) | `5bfda87500160076158befc77300f81a388d72b11df2c794a3939ebe66777098` |
| [AMDFamily17.bin](https://raw.githubusercontent.com/DMTWEAKS/TraySense/bfd970ba70552521c16278eabe5b717fa75f4fbb/pawnio/AMDFamily17.bin) | `099dc01d6db97ea997fec4a461e191cc64b9d7ce47c9d2153c451c56c2adcf50` |

```powershell
node .\guard_checks.js
```

模块缺失或摘要不一致时，构建会停止，不会尝试联网替换。界面检查覆盖 8 档缩放、2 种主题、2 种布局、3 组硬件显示组合和 6 种倍率状态，共 576 帧。筛选脚本检查包含空订阅名称、动态提供者、冲突标签、无匹配项和重复应用。

### 模块源码

[pawnio/src](pawnio/src) 保留两个模块在 [PawnIO.Modules 0.2.9](https://github.com/namazso/PawnIO.Modules/tree/0.2.9) 中的源文件与头文件。常规编译使用已有签名模块，无需自行编译 Pawn。若需复核源文件，可在该子目录使用上游指定的 Pawn 编译器，参照[上游构建流程](https://github.com/namazso/PawnIO.Modules/blob/3cba9cbcbf01824c39d0bfd1ca33f72f98e9d2e6/.github/workflows/ci.yml) 进行编译。

```powershell
pawncc IntelMSR.p '-iinclude' '-C64' '-;+' '-(+' '-p'
pawncc AMDFamily17.p '-iinclude' '-C64' '-;+' '-(+' '-p'
```

上述命令生成未签名的编译产物。官方签名来自上游发布流程。重新分发时需保留相应源码、声明和许可。

## 使用和移除

- 用普通用户权限启动即可查看倍率与大部分硬件读数。没有 Clash Verge Rev 时仍可查看硬件。倍率详情会提示控制器不可用。
- 倍率功能通过当前用户的 Clash Verge Rev 配置定位本机 HTTP 控制器。保持控制器仅限本机访问即可。程序不要求向局域网开放端口。
- 如果不再使用，请先在右键菜单中关闭曾经启用的「开机自启」，退出后再移除程序文件。管理员方式启用的启动项可能在 Program Files 下保留一份 QingBar 副本。设置位于当前用户的 `Software\QingBar`。可选的 PawnIO 驱动供多个程序共用，移除之前请先确认其他软件是否仍需使用。
