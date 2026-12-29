# 山河彼岸 · 观景优化版

从暮色中的河岸出发，穿过街灯和便利店，沿木桥走到云上。桥面第一次变宽时，回头可以看见小镇和水面。再往上，八处风景在同一座观景台四周展开。

**[下载游戏 · Windows x64](https://github.com/only307/shanhe-bian/releases/download/v1.0.0/shanhe-bian-windows-x64.zip)**　 ·　[v1.0.0 发布页](https://github.com/only307/shanhe-bian/releases/tag/v1.0.0)　 ·　[操作说明](docs/启动与操作.txt)　 ·　[台上八景](#台上八景)　 ·　[开发指南](工程/开发与复现.md)

![河岸街道与黄昏的天空](docs/screenshots/起点.jpg)

## 在 Windows 上游玩

只想游玩时，下载 **[Windows 游戏包](https://github.com/only307/shanhe-bian/releases/download/v1.0.0/shanhe-bian-windows-x64.zip)**（约 853 MB），完整解压后打开「山河彼岸」文件夹。游戏使用 Direct3D 11，可在 Windows x64 上离线运行。两个程序共用 `data` 和 `许可` 文件夹。

| 从哪里开始 | 双击打开 | 适合的玩法 |
| --- | --- | --- |
| 河岸街道 | `山河彼岸.exe` | 沿右手边的河岸向前走，经过便利店，顺着灯光上桥 |
| 山顶圆台 | `直达观景台.exe` | 按空格看一圈，约 50 秒。想在某处停下，移动鼠标即可 |

用 **WASD** 行走，鼠标环顾。按住 **Shift** 加速，**Ctrl** 慢走，**右键** 望远。**F8** 会把画面保存到程序旁的「照片」文件夹。**Esc** 退出。另见[完整按键表](docs/启动与操作.txt)。

## 台上八景

| 江南水乡 | 桂林山水 |
| :---: | :---: |
| ![江南水乡](docs/screenshots/景01.jpg) | ![桂林山水](docs/screenshots/景02.jpg) |
| **张家界** | **西藏雪山** |
| ![张家界](docs/screenshots/景03.jpg) | ![西藏雪山](docs/screenshots/景04.jpg) |
| **新疆草原** | **敦煌大漠** |
| ![新疆草原](docs/screenshots/景05.jpg) | ![敦煌大漠](docs/screenshots/景06.jpg) |
| **长城秋色** | **上海都市** |
| ![长城秋色](docs/screenshots/景07.jpg) | ![上海都市](docs/screenshots/景08.jpg) |

画面取自游戏实录，详见[画面署名](署名.txt)。玩家可以沿河岸、桥面和圆台往返。远处的城市、山峰与牧场供眺望，地形和位置按画面重新编排。

## 仓库导航

| 目录 | 内容 |
| --- | --- |
| [工程/src](工程/src/) | C++ 场景、行走控制、声音与 HLSL 着色器 |
| [工程/tools](工程/tools/) | 构建、素材转换、性能测试与录制脚本 |
| [工程/third_party](工程/third_party/) | 随工程提供的开源组件和许可 |
| [docs](docs/) | 操作说明、实机截图和校验清单 |
| [Releases](https://github.com/only307/shanhe-bian/releases) | Windows 成品与开发用原始素材，按版本分开下载 |

## 从源码构建

1. 下载 [v1.0.0 源码](https://github.com/only307/shanhe-bian/archive/refs/tags/v1.0.0.zip) 和[开发素材包](https://github.com/only307/shanhe-bian/releases/download/v1.0.0/shanhe-bian-assets.zip)（约 1.41 GB）。先解压源码，再将素材包里的「工程」和「素材包许可」解压到仓库根目录。「工程」应与已有目录合并，解压后能找到 `工程/raw/observatory.ico`。
2. 准备 Windows x64、PowerShell 7、Visual Studio 2022 的 C++ 工具链、Windows SDK、Python 3.11（NumPy、Pillow、OpenCV）和 Node.js。离线光照构建使用 AVX2。完整复查建议预留 20 GB 磁盘空间。
3. 在仓库根目录用独立的 PowerShell 7 窗口运行以下命令。

```powershell
. '.\工程\tools\env.ps1'
& "$proj\tools\build.ps1" all
& "$proj\tools\build.ps1" verify
```

程序输出到 `交付/山河彼岸/`，通行检查结果在 `制作记录/build/pathcheck.txt`。构建会更新本地输出。源码、着色器和场景生成代码见 [src](工程/src/)，素材处理与测试脚本见 [tools](工程/tools/)。具体依赖版本和增量构建方法见[开发与复现](工程/开发与复现.md)。

## 下载校验

在下载目录运行 `Get-FileHash .\shanhe-bian-*.zip -Algorithm SHA256`，将需要的文件与[本版 SHA-256 清单](docs/SHA256SUMS.txt)比对。

## 许可与署名

© 2026 山河彼岸 · only+astra 6.3。项目原创代码采用 [MIT 许可证](LICENSE)。

[第三方组件](工程/third_party/)、模型、字体、地理数据、录音等各自保留原许可。详见[素材来源及授权](工程/素材来源及授权.md)。分发游戏时请保留 `LICENSE` 和整个「许可」目录。分享截图或录像时请附上[署名](署名.txt)。
