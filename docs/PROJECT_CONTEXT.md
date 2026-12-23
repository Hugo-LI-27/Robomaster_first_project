# RoboMaster 战术对抗模拟系统的项目背景

这是实验室新人考核的 C++ 综合项目。作者从 C 转向 C++，由本人设计简化规则、编写核心逻辑并向考核方解释。近期目标是离线运行一局可由人操控红蓝双方、可裁决、能保存比赛记录的三维回合制对战。命令行是首个展示方式。图形界面在核心验收之后。

**快速入口**　新对话先读 [交接](HANDOVER.md) 和 [教学约定](TEACHING_CONTEXT.md)。逐条验收用 [需求矩阵](REQUIREMENTS.md)，了解当前能否运行用 [进度和测试](PROGRESS.md)，跟踪调用用 [架构](ARCHITECTURE.md)。[决策记录](DECISIONS.md) 区分共识与提案，[赛规摘录](ROBOMASTER_RULES_REFERENCE.md) 只提供背景。上传用 [单文件上下文](CHATGPT_CONTEXT.md) 由工具生成。

## 2026-12-16 核实的原始资料

以下路径相对 Git 根 `E:\Robomaster_first_project\project`。原件存放在上一级工作区，不随本地 `main` 自动分发。

| 文件 | 用途与核对结果 |
|---|---|
| `../RoboMaster_CPP_Project_Brief(1).docx` | 考核唯一原始依据。17 个正文段落含 1 个空段，0 张表，无嵌入图、修订或附加批注。完整正文见需求矩阵附录。 |
| `../RoboMaster 2027 机甲大师高校联盟赛比赛规则手册 V1.0.0（20261015）.pdf` | 13,455,593 字节，68 个 PDF 页面。核对封面、修改日志、相关章节和图纸。重点采用第 3 章作背景参考。 |
| `../RoboMaster_项目交接文档_2026-12-16.md` | 主要历史快照。保留决策、导师偏好、用户当时回传的 15 组结果和未实施提案。 |
| `../RoboMaster_项目交接文档_2026-12-16.docx` | 同日 Word，含 4 表。逐节比对正文、表格和代码，并去掉排版及列表标记比对中英文数字序列，均为 8,503 字符且一致。页眉、页脚仅含标识、快照日期和页码，未发现额外设计或测试。 |

在工作区和相邻的 `E:\RoboMaster_Simulator` 未找到指定的 `RoboMaster_项目交接文档_2026-12-16(1).md` 和 `RoboMaster_项目交接文档_2026-12-16(1).docx`。本次使用上表不带 `(1)` 的两份，无法确认与未找到的副本逐字相同。任务书与 PDF 的 Git 对象哈希分别与本地缓存的 `origin/main` 对应文件一致。

## 目录与工具边界

| 路径 | 内容 |
|---|---|
| `include/`、`src/` | 12 个头文件。8 个核心实现文件和独立入口 `src/main.cpp`。几何运算是头文件内联实现。 |
| `tests/` | 32 个自带 `main` 的 C++ 断言测试，逐个编译链接。现有用例含旧接口，具体见进度。 |
| `docs/`、`AGENTS.md` | 知识库和工程协作规范。首次审计前仓库没有同职责的 `docs/`。 |
| `tools/export_chatgpt_context.py` | 独立文档导出器，不调用模拟器，不写入源码。用法见 [AGENTS](../AGENTS.md)。 |
| `environment/`、`tools/environment.ps1` | 早期配置、预设、工作区和 [环境说明](../environment/ENVIRONMENT_SETUP.md)。说明中的“源码为空”、根目录预设等均属旧快照。 |
| `tools/environment/` | 独立 CMake 工程，只做 C++ 运行库与 Raylib 立方体检查。 |
| `.vscode/`、`../.vscode/` | 子目录默认任务调用环境脚本，上级默认任务仅生成活动文件，另有旧 MinGW 和缺少当前依赖的 Team 构建任务。 |
| `build/` | 已有 33 个顶层 exe、配置备份、缓存、旧 CTest 日志和图形检查截图。未作为本次通过证据。未发现模拟器模型、贴图或音频资源。 |
| `../study/` | C++ 入门练习，含继承、多态、vector 和对象交互，不参与对战构建。 |

核对到 Windows NT 10.0.26200、PowerShell 7.6.9、VS Code 命令入口、Git 2.56.0.windows.4。使用 MSYS2 UCRT64 的 GCC 16.2.0、CMake 4.5.0、Ninja 1.13.2、Raylib 6.2。核心使用 C++17 标准库。当前终端默认 `g++` 指向 `D:\下载\mingw64\bin`，`cmake` 未在默认 PATH 中，复现时显式选择 `C:\msys64\ucrt64\bin`。

## 模拟约定与接口速查

- `Position` 的 `int x,y,z` 单位为 mm。机器人坐标落在底面中心，z 是该处地面高度。`RobotOrientation` 存弧度。保留三维、刚性底盘、AABB、OBB 与 SAT。
- `Team` 用 `vector<unique_ptr<Robot>>` 保存多态对象。`getRobot` 返回引用。派生类为 Heavy、Infantry、Sentry。Hero 已取消。
- `Map` 持有 `Terrain`、静态 AABB 和精确坐标补给点。常用测试地图为 `12000 × 8000`，地图大小由构造参数决定。`getSurfaceHeight` 查询高度，`getOrientationAt` 查询坡角，`canRobotStandAt` 当前支持点加高度、AABB 两种方式。
- `Battle` 借用两队与地图，收集双方意图，再以标称 50 mm 步长同步推进。碰撞前停在上一个可接受位置，写回后再结算攻击。`Robot::tryMove` 为独立路径。两条路径的差异见架构。
- 首版保留 Ground、Highland、Ramp、Tunnel。完整对战优先于更精细的接触建模、任意朝向贴坡、连续碰撞检测和 Raylib 展示。新增规则须由作者与导师讨论，尤其是终局、补给和回合内冲突。
