# RoboMaster 战术对抗模拟系统的项目背景

这是实验室新人考核的 C++ 综合项目。作者有 C 基础、正在学习 C++，由本人选择规则并编写核心业务逻辑；ChatGPT/Codex 等 AI 辅助工程审查、测试与 Raylib 三维可视化开发以及文档整理。项目已完成并通过 2026-12-24 最终独立验收，现处于最终交付收尾。

**快速入口**　整体功能、规则、构建运行、操作与截图见根 [README](../README.md)。架构见 [ARCHITECTURE](ARCHITECTURE.md)，交付状态与已知限制见 [HANDOVER](HANDOVER.md)，逐条验收见 [REQUIREMENTS](REQUIREMENTS.md)，测试与验收证据见 [PROGRESS](PROGRESS.md)，规则取舍见 [DECISIONS](DECISIONS.md)，真实赛规背景见 [ROBOMASTER_RULES_REFERENCE](ROBOMASTER_RULES_REFERENCE.md)，教学约定见 [TEACHING_CONTEXT](TEACHING_CONTEXT.md)。[CHATGPT_CONTEXT](CHATGPT_CONTEXT.md) 是由 `tools/export_chatgpt_context.py` 生成的单文件摘要，不手改。

## 原始资料（仓库上一级，未纳入 Git）

以下路径相对 Git 根 `E:\Robomaster_first_project\project`。原始资料存放在上一级工作区。

| 文件 | 用途 |
|---|---|
| `../RoboMaster_CPP_Project_Brief(1).docx` | 考核唯一原始依据。17 个正文段落含 1 个空段，无表格/图/修订。原文见 [REQUIREMENTS](REQUIREMENTS.md) 附录。 |
| `../RoboMaster 2027 机甲大师高校联盟赛比赛规则手册 V1.0.0（20261015）.pdf` | 真实赛规背景参考（68 页）；项目只借鉴 RoboMaster 背景，不要求复刻官方赛规。 |
| `../RoboMaster_项目交接文档_2026-12-16.md` / `.docx` | 历史快照（项目早期），不再代表当前状态。 |

## 最终目录与工具边界

| 路径 | 内容 |
|---|---|
| `README.md` | 最终交付主文档：功能、三型属性、三维地图、OBB/SAT、同时结算、行动规则、胜负、记录、环境、命令、操作、截图、限制。 |
| `include/`、`src/` | 核心 C++17：12 个头文件与 13 个实现文件（含独立控制台入口 `src/main.cpp` 与 `ConsoleUI.cpp`）；只依赖标准库。 |
| `tests/` | 46 项核心断言测试，各自独立 `main`，逐项编译运行。 |
| `tests/raylib/` | 2 项独立图形验收程序（`visual_acceptance_test.cpp`、`presented_frame_test.cpp`），按验收报告单独编译，不进入根 CMake。 |
| `visualization/` | Raylib 6.2 三维可视化：独立 CMake、`build.ps1`、`Start.cmd`、源码、原创模型/着色器、`tests/VisualCheck.cpp` 与说明。 |
| `docs/` | 架构、交接、需求、进度、决策、赛规参考、教学约定、单文件上下文与 `screenshots/` 运行截图。 |
| `tools/` | `export_chatgpt_context.py` 文档导出器（只读源码与 Git，不运行游戏）；独立环境检查工程。 |
| `environment/` | 早期工具链预设/工作区配置（历史配置，不再代表当前构建入口）。 |
| `.vscode/`、`AGENTS.md` | 编辑器任务与协作规范。 |
| `build/` | 本地构建输出，已被 `.gitignore` 忽略，不纳入提交。 |

## 验证环境与约定

- 2026-12-24 独立验收环境：Windows、PowerShell、MSYS2 UCRT64 GCC 16.2.0、C++17、CMake 4.5.0、Ninja、Raylib 6.2、Intel Iris Xe、OpenGL 3.3。默认终端 `g++`/`cmake` 不一定是这套工具链，复现时显式使用 `C:\msys64\ucrt64\bin`（`visualization/build.ps1` 已处理）。
- 坐标单位 mm，姿态单位弧度；机器人位置是底面中心。`Position` 三个 `int`，`RobotOrientation` 三个 `double`。
- 阵营与机型：蓝/红各 1 座 100 HP 逻辑基地与 3 台机器人（Heavy、Infantry、Sentry）；`Team` 用 `vector<unique_ptr<Robot>>` 独占多态对象。
- 地图 12000 × 8000 mm，由 `setupBattlefield(Map&)` 构建：2 段 X 向坡道、1 块高台、2 条不同净空隧道（625/675 mm）、4 个立柱障碍、2 个队伍专属补给区。详细坐标与区间语义见根 README。
- 核心战斗：蓝方先、红方后提交；红方结束后 `Battle::resolveRound()` 一次结算；移动 50 mm 同步预测、OBB 碰撞回退停在安全点；随后补给 → 机器人攻击（三维射程，移动后判定）→ 基地攻击 → 裁决（基地摧毁 > 全灭 > 40 回合到限比较基地 HP → 机器人总 HP → 平局）。全部可执行规则与边界见 README 与 DECISIONS。
- 记录：`Battle::enableRecord` 追加写工作目录 `battle_records.txt`；Raylib 版另补主动/自动跳过与未完结退出的取消标记。控制台 EOF 取消标记为已知限制。
- 交付边界：核心规则、数值、地图布局已冻结；剩余只有作者侧 GitHub 推送与群链接。其他优化均延期。
