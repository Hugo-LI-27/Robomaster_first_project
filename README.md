# RM Tactical Command

**RoboMaster 三维回合制战术对抗模拟器**

`C++17` · `Raylib` · `CMake` · `Windows`

面向 RoboMaster 实验室新人考核的离线双人战术模拟项目。红蓝双方分别指挥三种机器人，在包含坡道、高台、隧道和补给区的三维战场上对抗。

项目提供控制台版和三维图形版，两者共用同一套 C++ 战斗核心。地图通行、射程、弹药、碰撞以及胜负均由实际规则计算，结果随玩家的行动而变化。

**[下载 Windows x64 免编译运行包（ZIP）](https://github.com/Hugo-LI-27/Robomaster_first_project/releases/download/1/RM-Tactical-Command-v1.0.0-Windows-x64.zip)** · [查看发布版本](https://github.com/Hugo-LI-27/Robomaster_first_project/releases/tag/1)

下载后完整解压压缩包，按包内运行说明启动三维版，无需配置 C++ 开发环境。

![RM Tactical Command 三维战场](docs/screenshots/start.png)

## 核心特性

- **三维地图**：12 × 8 m 战场，使用整数毫米坐标；坡面高度与车体俯仰、横滚姿态联动。
- **碰撞检测**：AABB 快速排除 + OBB 定向包围盒 + SAT 分离轴定理（15 条候选轴），支持机器人与障碍物及机器人之间的碰撞检测。
- **同时结算**：双方先规划、后统一执行。移动采用标称 50 mm 的同步采样与迭代回退，受阻时停在最后安全位置。
- **差异化机器人**：重装、步兵、哨兵拥有不同的生命值、攻击能力、机动性与车体尺寸，通过继承和虚函数实现多态。
- **图形交互**：鼠标拾取、三维相机、小地图、血量与弹药 HUD、行动范围提示、回合战报和碰撞盒调试。
- **对局记录**：自动追加保存初始状态、有效指令、结算事件、回合状态与最终胜负至 `battle_records.txt`。

## 对局规则

红蓝双方各拥有一座 100 HP 基地和三台机器人。每回合，每台存活机器人可以选择移动、攻击机器人、攻击基地、补给或跳过。

蓝方下令 → 红方下令 → **统一结算移动、补给、机器人攻击、基地攻击** → 判定胜负。

攻击在提交时消耗一发弹药，在移动结束后依据三维距离判断命中；已提交的攻击不因同回合阵亡而取消。机器人在本方补给区可恢复 30 HP 和 5 发弹药，均不超过对应上限。

优先按基地摧毁结果判定胜负，其次判断机器人是否全灭。若达到 40 回合上限，则依次比较基地剩余 HP、机器人总剩余 HP，仍相同则平局。双方基地同回合被摧毁或双方机器人同时全灭且基地未被摧毁时为平局。

### 机器人属性

| 机型 | HP | 弹药上限 | 单发伤害 | 每回合移动 | 射程 | 可通行隧道 |
| :--- | ---: | ---: | ---: | ---: | ---: | :--- |
| Heavy 重装 | 180 | 10 | 40 | 1 m | 3 m | 均不可 |
| Infantry 步兵 | 140 | 20 | 20 | 2 m | 3 m | 625 / 675 mm |
| Sentry 哨兵 | 150 | 24 | 15 | 1 m | 5 m | 675 mm |

以上为本项目自行制定的模拟规则与数值，并非 RoboMaster 官方比赛规则。完整规则及地图参数见 [比赛规则](docs/RULES.md)。

## 运行展示

| 坡道与三维碰撞盒 | 隧道与净空限制 |
| :---: | :---: |
| ![坡面车体 OBB](docs/screenshots/ramp-debug.png) | ![隧道净空](docs/screenshots/tunnel-roof.png) |
| **回合战报** | **终局裁决** |
| ![攻击结算战报](docs/screenshots/events.png) | ![蓝方获胜](docs/screenshots/victory.png) |

以上为实际验收运行截图。

## 快速开始

### 1. 准备环境

已在 Windows 10/11 x64、MSYS2 UCRT64 GCC 16.2.0、Raylib 6.2 环境完成验收。图形版需要支持 OpenGL 3.3 的显卡及可用的中文字体；控制台版不依赖 Raylib。

在 MSYS2 的 **UCRT64** 终端安装依赖：

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-raylib
```

### 2. 获取源码

在 PowerShell 中执行：

```powershell
git clone https://github.com/Hugo-LI-27/Robomaster_first_project.git
cd Robomaster_first_project
```

后续命令均在仓库根目录运行。脚本默认使用 `C:\msys64\ucrt64`；若安装位置不同，请追加 `-Toolchain` 参数指定 UCRT64 路径。以下命令显式使用仓库内的构建和运行目录。

### 3. 构建并启动三维版

```powershell
.\visualization\build.ps1 Run -BuildDir build\raylib -OutDir build\raylib\run
```

将 `Run` 换为 `Build` 可仅编译。对局记录及运行截图保存在指定的运行目录。

### 4. 构建并启动控制台版

```powershell
.\visualization\build.ps1 Core -BuildDir build\console -OutDir build\console\run
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
.\build\console\core\rm_console.exe
```

`Core` 同时运行核心测试。控制台版通过数字菜单选择行动，赛后记录保存在当前工作目录。

## 操作指南

| 操作 | 功能 |
| :--- | :--- |
| 左键点击己方机器人 / Tab | 选择机器人 |
| 左键点击地面 / 敌方机器人或基地 | 选择移动或攻击目标 |
| 1 / 2 / 3 / 4 / 5 | 移动 / 攻击 / 攻击基地 / 补给 / 跳过 |
| Enter / Esc | 确认 / 取消当前选择 |
| Space 或“结束本方” | 结束本方行动，双方结束后进入结算 |
| 右键拖动 / 滚轮 / 中键或 WASD | 旋转 / 缩放 / 平移相机 |
| F / R | 聚焦选中机器人 / 复位相机 |
| T / B | 切换隧道顶盖 / 显示碰撞盒 |
| L / F12 | 展开战报 / 保存截图 |

移动圆与射程圆仅用于距离提示，实际通行与命中结果均以核心结算为准。比赛结束后可以重新开始新的一局。

## 工程结构

```text
include/          核心类与几何、碰撞接口
src/              机器人、地图、地形、战斗结算及控制台入口
visualization/    Raylib 场景、模型、相机、交互与 HUD
tests/            核心回归测试与独立图形验收
docs/             规则、架构、测试记录及截图
environment/      环境配置与工作区预设
```

`Robot` 及其派生类由 `Team` 通过 `std::unique_ptr` 管理；`Battle` 负责指令提交、回合结算与胜负判定，`Map` 和 `Terrain` 提供空间及地形约束。控制台和 Raylib 前端均接入同一个战斗核心，详见 [系统架构](docs/ARCHITECTURE.md)。

## 测试与验收

2026-12-24 独立验收记录：去重后 **49/49 项测试通过**（46 项核心回归、1 项图形自检、2 项独立图形验收）。2026-12-25 对图形版记录功能完成定向复测，未重新运行全部核心测试。

运行 CTest 完整构建检查（核心测试及图形自检）：

```powershell
.\visualization\build.ps1 Check -BuildDir build\check -OutDir build\check\run
```

完整的测试范围、独立验收结果与证据见 [项目测试记录](docs/TESTING.md)。

## 已知限制

本项目为回合制简化模拟，不包含连续碰撞检测、悬挂物理、自动寻路、AI 对手或网络联机。三维可视化目前针对固定地图布局，战报解析依赖核心日志格式；控制台中途输入结束不记录取消事件，F12 在图形版中可能重复保存截图，日志文件无法打开时图形版暂无窗口提示。

## 开发说明

核心 C++ 类型、战斗规则、几何算法与业务代码由本人设计并编写。AI 用于 C++ 学习指导、复杂语法解释、功能测试与工程审查、Raylib 可视化实现及md文档整理。

本项目为 RoboMaster 算法组学习与培养项目。
