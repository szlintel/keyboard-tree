# 🎄 键盘小树 · keyboard tree

**把键盘敲成圣诞树：按一次键，树身回弹、星星上飞、偶尔掉礼物。**

键盘小树是一个 Windows 桌面小挂件，角色是一棵手绘圣诞树。它监听你的真实键盘输入（Raw Input 硬件级，游戏里也收得到），把每一次击键变成树上的星星与礼物。代码源自 [chanke17/KuroCat](https://github.com/chanke17/KuroCat) 的 Windows 原生实现，把「小黑猫」角色换成了圣诞树。

单文件可执行程序，零运行时依赖，常驻系统托盘。

<p align="center">
  <img src="docs/screenshots/tree-classic.png" width="360" alt="经典圣诞绿"/>
  <img src="docs/screenshots/tree-snow.png" width="360" alt="雪夜蓝"/>
</p>

---

## ✨ 功能

### 打字互动

| 行为 | 效果 |
| :--- | :--- |
| 按任意键 | 树身回弹并轻微摇摆，树冠随机位置向上弹出一颗星星 |
| 连续敲击 | 每次按键约 9% 概率额外掉出一件礼物：礼物盒 / 手机 / 游戏机 / 笔记本电脑，抛物线落地后消失 |
| 快速连打 | 1.25 秒内累计 ≥14 次按键 → 触发**喷泉**：持续约 1 秒，从树身中部向四周斜上方喷出大量星星与礼物，冷却 4.5 秒 |
| 单击树身 | 从点击位置向上扇形喷出 8 颗星星（只向上，不坠落） |

### 鼠标仙女棒拖尾

鼠标移动时在光标轨迹上撒出细碎的闪光颗粒（暖金 / 粉 / 青白三色），颗粒带随机抖动、上浮与闪烁，快速淡出；静止时不出粒子。独立透明覆盖层渲染，帧率上限 60fps，空闲开销几乎为零。

<p align="center">
  <img src="docs/screenshots/christmas/state-trail.png" width="300" alt="拖尾颗粒"/>
  <img src="docs/screenshots/christmas/live-trail.png" width="300" alt="实机拖尾"/>
</p>

<p align="center">
  <img src="docs/screenshots/tree-state-star.png" width="300" alt="单颗星"/>
  <img src="docs/screenshots/tree-state-gift.png" width="300" alt="礼物粒子"/>
  <img src="docs/screenshots/tree-state-fountain.png" width="300" alt="中部喷泉"/>
</p>

### 树本身

- 5 层下垂式冷杉枝条，深色线稿描边 + 暖绿渐变 + 针叶碎笔，枝梢翻卷。
- 33 颗圆形装饰球，按层疏密分布（顶层 2 颗、底层 12 颗），位置经确定性伪随机打散，逐帧稳定不闪烁；越靠下越大颗。
- 两段奶白色绒球彩带斜挎、5 处红色小蝴蝶结、7 处金色碎闪（呼吸式闪烁）。
- 树顶八角射线星微微脉动，棕色底座，树底三只礼物盒。

### 换肤与外观

- 4 套内置配色：**经典圣诞绿 / 雪夜蓝 / 粉金铃铛 / 暗夜霓虹**（右键菜单或设置窗口切换）。
- 支持导入社区 `.kurocat` 皮肤（树体各部位颜色由 `SkinSpec.palette` 映射，格式见 [docs/skin-format.md](docs/skin-format.md)）。
- 键盘皮肤（`.kurokb`）、5 档尺寸缩放、白色描边开关、左右翻转。

<p align="center">
  <img src="docs/screenshots/tree-rose.png" width="300" alt="粉金铃铛"/>
  <img src="docs/screenshots/tree-neon.png" width="300" alt="暗夜霓虹"/>
</p>

### 窗口与系统集成

- **点击穿透**：透明区域不挡鼠标；开启「完全鼠标穿透」后仍可用 `Ctrl + Alt + Shift + P` 或按住 `Alt` 临时解锁。
- 系统托盘常驻、开机自启、OBS 采集模式（绿幕/透明）、今日击键数与实时 KPM 统计。
- 硬件级键盘监听（Raw Input `RIDEV_INPUTSINK`），不读字符、不写日志、不联网。

---

## 📦 使用

1. 运行 `windows/KuroCat-Tree.exe`（无需安装，零依赖）。
2. 首次启动会自动置顶并注册托盘图标；右键树身或托盘图标打开菜单。
3. 菜单里可切换配色、开关穿透、缩放尺寸、查看击键统计。
4. 「完全鼠标穿透」开启后操作方式：
   - `Ctrl + Alt + Shift + P` 一键切换穿透；
   - 按住 `Alt` 临时解锁，可右键菜单或左键拖动；
   - 点击任务栏托盘图标，或再次双击 exe 自动解除穿透并弹出菜单。
5. 游戏内收不到按键时，请以管理员身份重新启动（右键 →「以管理员身份重新启动」）；独占全屏游戏请改为无边框窗口。

---

## 🔧 构建

### 环境

- Windows 7 SP1 / 8 / 10 / 11 x64
- MSVC（Visual Studio 2019/2022/2026 Build Tools，含「使用 C++ 的桌面开发」）或 MinGW-w64 g++
- CMake ≥ 3.20（可选）

### 方式一：一键脚本（推荐）

```powershell
# 仓库根目录执行；脚本会自动定位 Visual Studio 并调用 windows/build.bat
powershell -ExecutionPolicy Bypass -File .\build.ps1
# 同时构建离屏渲染测试工具
powershell -ExecutionPolicy Bypass -File .\build.ps1 -WithRenderTest
```

或者在「x64 Native Tools Command Prompt for VS」中：

```bat
cd windows
build.bat
```

### 方式二：CMake

```bat
cd windows
cmake -B build
cmake --build build --config Release
```

### 方式三：手动编译（等价于 build.bat 的 MSVC 命令）

```bat
cd windows
rc /nologo /fo resource.res resource.rc
cl /nologo /std:c++17 /O2 /MT /EHsc /utf-8 /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /W3 ^
   src\main.cpp resource.res /Fe:KuroCat-Tree.exe ^
   /link /SUBSYSTEM:WINDOWS,6.01 /MANIFEST:EMBED /MANIFESTINPUT:app.manifest ^
   user32.lib gdi32.lib gdiplus.lib shell32.lib advapi32.lib winhttp.lib wtsapi32.lib ole32.lib
```

产物：`windows/KuroCat-Tree.exe`（约 1.06 MB）。

### 渲染截图与逻辑自检

```bat
cd tests\tree-render
render_tree.exe
```

会在当前目录生成 `tree_*.png` / `state_*.png` 并把树形命中和粒子逻辑的自检结果打印到控制台：

```text
hitTree=1 hitTrunk=1 hitEmpty=0 tapStars=8 stars=24 gifts=1 fountain=1.00
```

`docs/screenshots/` 下的树体截图即由该工具生成。

---

## 🆚 与上游 KuroCat 的差异

| 项目 | 上游 [chanke17/KuroCat](https://github.com/chanke17/KuroCat) | 键盘小树 |
| :--- | :--- | :--- |
| 桌面角色 | 小黑猫（多款猫皮肤、2.5D 转头、摸头、打瞌睡） | 圣诞树（4 套配色，猫咪角色代码保留但不启用） |
| 打字反馈 | 猫身动作、键盘跑马灯流光 | 树身回弹 + 星星上飞 + 随机礼物 + 连打喷泉 |
| 平台 | macOS / Windows / Linux / 统信 UOS | 仅 Windows（保留上游 Windows 原生 C++17 实现） |
| 自动更新 | 检查并下载官方新版本 | **已关闭**，避免官方版本覆盖本改版 |
| 版本号 | 1.5.x | `1.5.4-tree`（跟随上游版本号，自更新关闭） |
| 皮肤生态 | 皮肤工坊、MCP Server、社区广场 | 保留 `.kurocat` / `.kurokb` 导入，不含在线生态入口 |
| 鼠标特效 | 无 | 鼠标仙女棒拖尾（细碎闪光颗粒 + 随机抖动 + 快速淡出，静止不出粒子） |

---

## 📁 目录结构

```text
keyboard tree/
├── build.ps1                  # 一键构建（自动定位 VS）
├── windows/
│   ├── build.bat              # MSVC / MinGW 编译脚本
│   ├── CMakeLists.txt
│   ├── resource.rc            # 版本信息与图标资源
│   ├── app.manifest           # DPI / UAC 清单
│   ├── KuroCat-Tree.exe       # 预编译产物
│   ├── Baseline_Original.exe  # 上游原版基线（对照用）
│   └── src/
│       ├── main.cpp           # 窗口、菜单、托盘、穿透、设置
│       ├── TreeRenderer.hpp   # 圣诞树绘制（树体/彩灯/礼物盒/树顶星）
│       ├── CatPhysics.hpp     # 物理与粒子（打字弹星、礼物、喷泉、弹簧回弹）
│       ├── CatRenderer.hpp    # 角色渲染总调度（含保留的猫咪绘制）
│       ├── InputEngine.hpp    # Raw Input 键鼠监听
│       ├── KeyMap.hpp         # 扫描码映射
│       └── SkinLibrary.hpp    # 皮肤读写
├── shared/                    # 皮肤格式与调色板（三端通用）
├── skins/                     # 内置与示例皮肤
├── tests/tree-render/         # 离屏渲染 + 逻辑自检工具
└── docs/                      # 皮肤格式说明与截图
```

---

## ❓ 常见问题

- **打字没反应？** 目标程序以管理员权限运行时，需要同样以管理员身份运行本程序。
- **进游戏后消失？** 独占全屏会抢占顶层窗口，请改为无边框窗口化全屏。
- **星星/礼物太多卡顿？** 粒子上限为星星 220、礼物 24，菜单中可降低尺寸或关闭高帧率。

---

## 📄 License

MIT License。原项目 Copyright (c) 2026 [chanke17](https://github.com/chanke17)，圣诞树改版与后续维护 Copyright (c) 2026 Allen Mai。详见 [LICENSE](LICENSE)。

原始项目：<https://github.com/chanke17/KuroCat>
本仓库：<https://github.com/szlintel/keyboard-tree>（下载：<https://github.com/szlintel/keyboard-tree/releases/latest>）
