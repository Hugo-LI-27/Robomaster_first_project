# Raylib 三维战术指挥台（visualization/）

这是项目的独立 C++17 三维前端，由 AI 辅助开发；核心战斗规则仍在原 `include/`、`src/`，可视化只读取核心公开接口与记录流。完整项目功能、规则、三型属性、三维地图、OBB/SAT、同时结算、胜负裁决、记录说明与运行截图见根 [README](../README.md)；架构见 [ARCHITECTURE](../docs/ARCHITECTURE.md)，验收证据见 [PROGRESS](../docs/PROGRESS.md)。

## 构建与运行

所有命令在仓库根 `E:\Robomaster_first_project\project` 执行；也可直接双击 `visualization\Start.cmd`（源码目录会构建后启动；分发目录无 `build.ps1` 时直接启动同目录 exe）。构建脚本不会修改原工程源码。

```powershell
Set-Location -LiteralPath 'E:\Robomaster_first_project\project'
.\visualization\build.ps1 Run -BuildDir build\raylib -OutDir build\raylib\run
```

| 命令末尾参数 | 作用 |
|---|---|
| `Build` | 只编译正式图形程序，缺省即此项 |
| `Run` | 构建并在 `-OutDir` 工作目录运行图形程序 |
| `Core` | 单独在 `BuildDir\core` 构建原控制台和全部 46 项原测试并运行，无需 Raylib |
| `Check` | 构建图形端、原控制台和原测试，执行 46 项原测试及 1 项实际图形测试 `graphical_match` |

- 参数：`-BuildDir`（默认 `D:\DSH_DATA\temp\rm-visual-1223`）、`-OutDir`（默认 `D:\DSH\DSH_MOREN\RM-Command`）、`-Toolchain`（默认 `C:\msys64\ucrt64`）。本机验收环境为 Windows、UCRT64 GCC 16.2.0、CMake 4.5.0、Ninja、Raylib 6.2、OpenGL 3.3（Intel Iris Xe）。构建脚本临时设置 `PATH/TMP/TEMP`，退出后恢复。
- 编译出的 `rm_command.exe` 从自身所在目录加载 `assets/metal.vs`、`assets/metal.fs` 和构建时生成的 `assets/glyphs.txt`；手动运行 exe 时需把 `C:\msys64\ucrt64\bin` 加入当前进程 `PATH`。中文字体优先读取 `C:\Windows\Fonts\Dengb.ttf`，缺失时尝试 `simhei.ttf`、`msyh.ttc`；数字优先 `Bahnschrift`。中文界面需要至少一种可用中文字体。
- `Run` 的工作目录是 `-OutDir`（默认 `D:\DSH\DSH_MOREN\RM-Command`）：正常对局追加写入 `battle_records.txt`，`F12` 截图也存到该目录。若手动启动 exe，两者写入当前工作目录。
- 正式版支持 `rm_command.exe --demo`：打开可见窗口，运行 180 帧后退出并写入工作目录的 `demo_records.txt`，用于短时冒烟测试。`Check` 版本（`-DRM_CHECK=ON`）额外支持 `--verify`：隐藏真实 Raylib 窗口运行三场比赛、读取帧缓冲并生成检查截图，记录写入 `verification_records.txt`。两者都需要图形环境。
- 直接双击 `visualization\Start.cmd` 在源码目录调用 `build.ps1 Run`（默认输出到 D 盘目录），会使用本机 UCRT64 环境。

## 操作

蓝方先选机并提交，点击“结束本方”后交给红方；红方结束后由 `Battle::resolveRound()` 一次性结算。回放期间不能再提交或结束。每轮一台车只接受一次确认，确认前可以取消或更换目标。双方共用同一屏幕。

| 操作 | 功能 |
|---|---|
| 左键点己方模型、编号、名册，或 `Tab` | 选机或轮换到下一台就绪单位 |
| 左键点地面 | 选择移动目标，默认吸附至 50 mm 网格，按住 `Shift` 取消吸附 |
| 左键点敌方车、编号、名册或基地 | 选择攻击目标，基地也可用专门的行动按钮锁定 |
| `1` `2` `3` `4` `5` | 移动、攻击、攻击基地、补给、跳过 |
| `Enter`、`Esc` | 确认指令、取消当前选择或关闭战报 |
| `空格` 或“结束本方” | 尚有就绪单位时需再按一次，余下单位自动跳过 |
| 右键拖动、滚轮、中键拖动或 `W` `A` `S` `D` | 旋转、缩放、平移相机 |
| `F`、`R`、`T`、`B` | 聚焦当前单位、复位相机、切换隧道顶盖、切换碰撞调试 |
| `L` 或点击战报 | 展开最近一回合的完整事件，点击或 `Esc` 关闭 |
| `F12` | 保存当前画面 |
| 终局时 `Enter` 或“重新开始” | 创建新的一场比赛，历史记录保留 |

界面提示：青色实线是移动距离，琥珀色虚线是射程的水平投影。移动提示中的静态站位使用 `Map::canRobotStandAt`，不保证路径可达，也不预测其他车的动作。攻击预览按当前位置查询，提交成功时核心就会扣弹，移动结束后才判定命中。跳过沿用控制台的空指令语义，界面锁定该机本轮的选择；核心没有 `submitSkip`。

## 记录补充（2026-12-25）

核心没有公开的跳过或取消记录接口，因此 `visualization/Match.cpp` 复用 `Battle::enableRecord` 打开的同一记录流，按核心的 `Round: N<标签> <事件>` 行格式补记仅属于界面的行为：

- 主动跳过：`Round: N<标签> Skipped (voluntary)`；
- “结束本方”时余下就绪单位自动跳过：`Round: N<标签> Skipped (end of side)`；
- 窗口关闭时核心尚未判出结果：`———— Battle Cancelled | Round: N | Phase: Blue planning / Red planning / Replay ————`，同一局只写一次；规划阶段 N 为当前回合，回放阶段 N 为正在回放的回合；已完赛不写。

正式版 `run()` 在窗口循环结束后调用 `match->cancel()`，因此 `--demo` 提前结束也会在 `demo_records.txt` 留下 `Battle Cancelled`。控制台版 `src/main.cpp` 的 EOF 中断仍不写取消标记（需改核心，不在本轮授权范围）。详见根 README“比赛记录”“已知限制”。

## 数据、模型和界面

- 入口按 `src/main.cpp` 的配置创建两队、基地、六台车、12000 × 8000 mm 地图和 40 回合比赛；场地只通过 `setupBattlefield` 初始化。核心保存指向地图和队伍的引用；重开时整组替换 `visualization::Match`，渲染缓存不保存指向旧车的指针。
- 坐标变换：项目空间到 Raylib 使用 `(x, y, z) → (x, z, -y) / 1000`。车身采用 `Robot::getCollisionOBB()` 的中心和三根轴，遵守核心 yaw、pitch、roll，红方也不强制转向。`B` 键显示绿色实际 OBB、金色地形检测 AABB、粉色旋转外接 AABB；调试线框指向核心当前实值，回放时可能先于动画到达终点。
- `Map` 和 `Terrain` 没有集合读取接口。`Field` 在开局时用 100 mm 网格寻找当前独立矩形内部的点，按 1 mm 查询真实边界及净空；障碍和补给区按半开区间、地形按闭区间；只适配当前固定 4 障碍 / 2 补给区 / 5 地形布局，数量不符会抛异常。四个障碍的警示纹由着色器直接印在表面。基地没有实体碰撞尺寸，靠近时收起信标；顶盖与支架只有显示用途。
- 运动使用核心 `getNextMovementPosition` 与 `Terrain` 的公开读数。当前核心每一步只沿到原目标的直线前进，受阻便停止，因而真实终点唯一确定这条采样序列的已走部分。回放使用原目标逐步核对到实际落点和最终姿态，只在相邻采样间平滑平移，不改变核心状态；若无法一致则只显示落点并标注。姿态来自核心刚体模型，坡折处无独立车轮贴地模拟。
- 事件来自 `Battle::enableRecord` 当轮实际写出的命中、落空和补给行，生命变化以核心前后读数核对。记录格式若改变，无法识别的事件会提示查阅原始记录并省略对应特效；核心战斗规则、伤害、弹药和裁决全部保留。
- 机器人、场地、灯光、图标全部自行构造。步兵采用外露俯仰电机、独立轮组和开放式云台；哨兵有双云台、中心雷达和摄像头；重装是本项目的原创宽底盘分层装甲机型。几何外廓按各机型实际长宽高标定。

| 机型 | 长 × 宽 × 高（mm） | 单台三角形数 |
|---|---|---|
| Heavy | 900 × 800 × 700 | 11840 |
| Infantry | 700 × 600 × 600 | 11412 |
| Sentry | 800 × 800 × 650 | 13148 |

结构调研参考了[厦门大学嘉庚学院与厦门大学联队的步兵](https://bbs.robomaster.com/article/4738)、[深圳大学 RobotPilots 的双云台哨兵](https://bbs.robomaster.com/article/9462)和[中科大 RoboWalker 的哨兵](https://bbs.robomaster.com/article/26577)。部分原图直链已不可访问，仅使用可访问的公开资料作设计参考。没有引入、改造或再分发参赛队的 CAD、照片、商用游戏资源、系统字体或音频。

## 验收状态与截图

2026-12-24 最终独立验收：46 项核心测试与 `graphical_match` 通过；独立图形验收程序 `tests/raylib/visual_acceptance_test.cpp` 的 7 组用例（几何、控制器、非法指令、碰撞与全灭、补给与射程、基地同毁、单方全灭）与 `tests/raylib/presented_frame_test.cpp` 均通过；按独立入口去重共 49/49。前台窗口显示已经桌面/客户区逐像素复核，检查图覆盖 1120×630、1280×720、1440×900、1920×1080。完整记录见根 [PROGRESS](../docs/PROGRESS.md)。

2026-12-25 本次交付只改了记录补充与文档：正式版 `Build` 成功无警告；独立记录行为测试通过（主动/自动跳过、蓝红规划/回放取消、完赛不写取消）；`rm_command.exe --demo` 退出 0 且 `demo_records.txt` 正确出现取消标记；`graphical_match` 1/1、`visual_acceptance_test` 7/7 复跑通过；未重跑 46 项核心测试（核心未改）。

真实运行截图已纳入仓库 `docs/screenshots/`（初始全景、碰撞调试、坡道 OBB、隧道、回合战报、终局裁决），并在根 README 展示。截图来源及原始验收报告路径见根 README“运行截图”。旧版说明中的 D 盘截图/日志路径与 `window-before.png` 等历史对照图不再作为当前交付引用。

## 可选的核心只读接口建议（延期，未实施）

下表仅列建议，现有代码没有改动。若将来地图、移动策略、记录文本格式或默认回合数变化，建议由核心作者评估以下只读入口，再移除对应的布局查询、路径校验或事件解析。

| 声明所在文件 | 建议声明 | 用途 |
|---|---|---|
| `include/Map.h` | `const std::vector<AABB>& getObstacles() const noexcept;` | 供地形与小地图直接读取，替代 100 mm 网格边界探测 |
| `include/Map.h` | `const std::vector<SupplyZone>& getSupplyZones() const noexcept;` | 读取归属和上下界 |
| `include/Terrain.h` | `const std::vector<TerrainRegion>& getRegions() const noexcept;` | 读取区域端点、方向、净空 |
| `include/Battle.h` | `int getRoundLimit() const noexcept;` | 与核心共享回合上限 |
| `include/Battle.h` | 只读的回合事件/报告接口，或公开的跳过/取消记录接口 | 替代对核心记录文本的精确解析，控制台与图形都能结构化记录跳过关 |

## 文件清单

共 32 个源码/资源文件（相对 `visualization/`）；另有仓库级 `docs/screenshots/` 运行截图与 `tests/raylib/` 两个独立图形验收程序。构建输出、日志与临时产物不入库。

| 文件 | 作用 |
|---|---|
| `CMakeLists.txt`、`build.ps1`、`Start.cmd` | 独立配置、构建测试、启动 |
| `README.md`、`main.cpp` | 模块说明、程序入口与窗口 |
| `VisualizationApp.h`、`VisualizationApp.cpp` | 生命周期、帧循环、截图、退出取消标记 |
| `Match.h`、`Match.cpp` | 比赛对象、提交包装、记录补充与解析、回放采样 |
| `Field.h`、`Field.cpp` | 坐标、场地读数、三维拾取 |
| `Geometry.h`、`Geometry.cpp` | 网格、材质和阴影 |
| `SceneRenderer.h`、`SceneRenderer.cpp` | 场地、基地、范围、调试 |
| `RobotRenderer.h`、`RobotRenderer.cpp` | 车身姿态、头像、碰撞框 |
| `CameraController.h`、`CameraController.cpp` | 相机和视角 |
| `InputController.h`、`InputController.cpp` | 输入和共用布局热区 |
| `BattleHUD.h`、`BattleHUD.cpp` | 界面、战报、小地图 |
| `EffectsRenderer.h`、`EffectsRenderer.cpp` | 回放、血条与事件特效 |
| `assets/Arena.h`、`assets/Arena.cpp` | 场地和基地模型 |
| `assets/Robots.h`、`assets/Robots.cpp` | 三种机器人机械模型 |
| `assets/metal.vs`、`assets/metal.fs` | 原创顶点和片段着色器 |
| `tests/VisualCheck.cpp` | 图形比赛与几何验收 |
