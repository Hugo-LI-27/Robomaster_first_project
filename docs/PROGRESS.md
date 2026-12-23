# 开发进度与回归证据

本页记录 2026-12-16 的工作树。源码大部分未纳入 Git，单靠 HEAD 无法复现。下次更新保留本次结论的日期，并把导出区移到新证据上。

<!-- context:start -->
## 最近一次核验　2026-12-16

使用 UCRT64 g++ 16.2.0，C++17，启用 assert。8 个非入口单元均编译成功，`Map` 有初始化顺序警告。`tests/` 共 32 项，**28 项编译和运行均为 0，4 项编译返回 1、未运行**。无运行失败。`src/main.cpp:21` 另计，构建返回 1，仍用双参数构造，未演示整局。

- 通过的 28 项含旧交接列出的全部 15 项。本次实测 `map_obb_obstacle_test.cpp` 三组通过，`battle_obb_collision_test.cpp` 停在 (4930,3070,0)，`battle_map_boundary_test.cpp` 停在 x=300，`battle_ramp_movement_test.cpp` 到 z=250。坡道用例不验证 Battle 写回 pitch/roll。
- 未运行的 `battle_test.cpp` 和 `team_test.cpp` 仍按值传机器人，前者还缺地图参数。`map_test.cpp` 和 `map_terrain_test.cpp` 将 Position 传给要求 AABB 的 `addObstacle`。攻击与胜负的旧断言没有本次运行证据。
- `tests/battle_obb_map_test.cpp` 不存在，不在上述 32 项内。`tools/environment` 独立 CTest 另有 2 项通过，仅验证 C++ 与 Raylib 环境。根预设不可用。推荐在 project 下显式调用 `C:\msys64\ucrt64\bin\g++.exe`，用 8 个非 main 源文件分别链接单个测试。

当前能验证三型阵容、机器人状态和移动碰撞，尚不能进行完整对战。`Robot::attack` 与 `Battle::submitAttack` 都接受调用方指定的正伤害，未检查距离。`Map` 仅存精确坐标补给点。现有终局只看存活情况。没有基地、到限裁决、补给行动、双方手动输入或保存对局记录。`main` 仍是自动选择目标的旧示例。

建议地图联动后先恢复测试与主程序调用，再按任务书补攻击约束、基地与到限、补给、命令行操作和记录。全量回归及验收后再做图形界面。本地源码与测试尚未被 Git 跟踪，不能靠 HEAD 恢复。
<!-- context:end -->

本次测试的源码指纹包含 `include/`、`src/`、`tests/` 的路径和文件内容。导出器会在变更后提醒，禁止只改指纹冒充复测。

<!-- tested-sha256: 5f40430db06d93efe19aee331a1a2219fb9cf19e565d3b92d20c8c6d0f1d2866 -->

## 当前断点与模块证据

| 模块 | 已证实的进展 | 未验证或缺口 |
|---|---|---|
| Robot 与派生类 | 状态、扣血、恢复、弹药、即时攻击、移动和多态参数有测试 | 攻击距离与机型伤害未强制，`heal` 从 0 恢复是否允许待定 |
| Team | 3 对 3 的三型阵容、虚函数分派通过 | 旧索引、const 和异常用例编译失败，未限制最小阵容 |
| 几何和 Terrain | AABB、OBB、SAT、坡角、斜坡和隧道若干场景通过 | 任意 yaw、坡脚、跨台阶、细小障碍连续运动未覆盖 |
| Map | 障碍盒、补给点互斥、OBB 独立查询通过 | 区域补给规则缺失，两个点障碍旧测试失效 |
| Battle 移动 | 同步预测、车辆间 OBB、AABB 地图阻挡、移动后重置和回合递增通过 | 无 OBB+AABB 联合通行，坡角没有随步更新，缺 `battle_obb_map_test.cpp` |
| Battle 攻击与终局 | 代码有扣弹、队列扣血、按全灭判胜负和双灭平局 | 旧 `battle_test` 不可执行，无基地、上限或到限判定，不能声称整轮战斗已验证 |
| 实局与交付 | `main` 有双方各三型、自动选目标及状态打印的旧示例 | 无法构建，出生坐标仍是个位数，按 mm 解释会重叠且车身越界。缺人工操作、完整场景和对局文件 |
| 可视化 | 独立立方体检查通过 | 业务无 Raylib 接入，留作后续阶段 |

## 旧交接与本次逐项对照

历史列仅来自 2026-12-16 交接 §4 的终端回传。右列为本次从源文件重新编译、运行取得的数据。所有表内文件在 `tests/` 下。通过只代表用例内的断言和输出。

| 测试 | 历史回传 | 本次构建 / 运行及关键结果 |
|---|---|---|
| `battle_movement_test.cpp` | PASS | 0 / 0，1050、7050 的预测及静止 4000，回合 2 |
| `battle_robot_collision_test.cpp` | PASS | 0 / 0，x=2700、3300，第三台 2000 |
| `battle_static_robot_collision_test.cpp` | PASS | 0 / 0，2900 与 3500 |
| `battle_diagonal_collision_test.cpp` | PASS | 0 / 0，(2175,2175) 与 (2825,2175) |
| `battle_map_obstacle_test.cpp` | PASS | 0 / 0，墙前 x=2200 |
| `battle_map_boundary_test.cpp` | PASS | 0 / 0，边界 x=300 |
| `battle_ramp_movement_test.cpp` | PASS | 0 / 0，(2500,2000,250) |
| `battle_highland_movement_test.cpp` | PASS | 0 / 0，(2000,2000,500) |
| `battle_tunnel_movement_test.cpp` | PASS | 0 / 0，安全 x=2000、低隧道 1700 |
| `battle_robot_type_tunnel_test.cpp` | PASS | 0 / 0，步兵 2000、重装 1550 |
| `terrain_ramp_orientation_test.cpp` | PASS | 0 / 0，X 坡 pitch 与 Y 坡 roll 各 26.5651° |
| `robot_obb_test.cpp` | PASS | 0 / 0，排除外接盒误报，检出真实重叠 |
| `battle_obb_collision_test.cpp` | PASS | 0 / 0，蓝方 (4930,3070,0)，最终不重叠 |
| `terrain_obb_collision_test.cpp` | PASS | 0 / 0，X 坡、Y 坡、坡平交接、不同倾斜共四组 |
| `map_obb_obstacle_test.cpp` | 最后确认 PASS | 0 / 0，假碰撞、真碰撞、越界。仅链接 Map、Terrain 再跑亦为 0 / 0 |

以下 13 项未列入旧文 §4，本次各项均为构建 0 / 运行 0。

| 主题 | 本次通过的文件 |
|---|---|
| AABB 与障碍 | `aabb_overlap_test.cpp`、`aabb_test.cpp`、`map_obstacle_collision_test.cpp` |
| 机型参数 | `heavy_robot_test.cpp`、`infantry_robot_test.cpp`、`sentry_robot_test.cpp` |
| 移动和车身 | `path_collision_test.cpp`、`robot_body_obstacle_test.cpp`、`robot_collision_box_test.cpp`、`robot_movement_test.cpp` |
| 状态、阵容、地形 | `robot_test.cpp`、`team_roster_test.cpp`、`terrain_test.cpp` |

### 编译失败，均未运行

| 文件与首个相关行 | 构建退出码 | 诊断与影响 |
|---|---:|---|
| `tests/battle_test.cpp:15,18` | 1 | `Robot` 无法转换成 `std::unique_ptr<Robot>`，且 `Battle(Team&,Team&)` 缺 `Map&`。多回合、空弹、互毁与胜负断言都未执行。 |
| `tests/team_test.cpp:11` | 1 | 同样向 `addRobot` 传 `Robot`，未进入断言。 |
| `tests/map_test.cpp:26` | 1 | `addObstacle` 需要 `const AABB&`，实参仍为 `Position`。 |
| `tests/map_terrain_test.cpp:25` | 1 | 同一处接口变化，点与地形组合用例未执行。 |
| `src/main.cpp:21`（单独统计） | 1 | `include/Battle.h:41` 要求两队和地图，调用只提供两队。 |

这些失败发生在编译阶段。没有通过改断言、改实现、定义 NDEBUG 或执行旧 `build/*.exe` 来绕过。部分测试直接在 `assert` 内提交行动或添加地形，禁用断言还会跳过这些操作。

## 复现与工程状态

- 本轮工作目录 `E:\Robomaster_first_project\project`。用 `-std=c++17 -g -Wall -Wextra -Wpedantic -I include`，分别 `-c` 编译 8 个非入口 `src/*.cpp`，每个测试和 `main` 分别与这 8 个新对象链接。测试超时 12 秒，无超时。`include/Map.h:12–13` 声明顺序与 `src/Map.cpp:24–25` 初始化列表相反，出现 `-Wreorder`。具体命令见 [AGENTS](../AGENTS.md)。
- 原始证据在本机 `D:\DSH_DATA\codex-bridge\runs\rm-ctx-20261216-202222\`。`results.json` 含逐项退出码，`*-build.stderr` 为诊断，`*-run.stdout` 为原始输出，`*.log` 含命令或环境日志，`sha256.json` 记录 53 个输入文件。构建产物在 `D:\DSH_DATA\temp\rm-ctx-20261216-202222\`，不依赖它们再导出。
- `cmake --list-presets -S project`（由上级执行）退出 1，缺根 `CMakePresets.json`。`tools/environment.ps1` 仍在根目录找预设。显式选 `-S environment -DROBOMASTER_WITH_RAYLIB=OFF` 生成退出 1，找不到其相对路径下的 `tools/environment/console_check.cpp`。
- 独立 `cmake -S tools/environment -B <D盘新目录> -G Ninja -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64`（指定同套 gcc/g++）配置、构建和 `ctest --test-dir <同目录> -V` 分别退出 0、0、0。`cpp_runtime`、`raylib_3d_render` 通过，后者隐藏窗口渲染 10 帧、红色像素采样 5812。与旧环境文档的历史验证分开记录。
- 审计前本地 `main` 仅有 `70dce88`（2026-11-15 Initial project structure），只跟踪根 `.gitignore` 和空 `CMakeLists.txt`，均已在工作树删除且未暂存。`.vscode/`、`build/`、`environment/`、`include/`、`src/`、`tests/`、`tools/` 共 202 个文件未跟踪。仅复制 HEAD 会丢失当前实现。
- 本地已有 GitHub 远端配置。本地缓存的 `origin/main` 是 `f0b00b6`（上传任务书与手册），此前 `f48d846` 仅 README，均为 2026-11-14。`git merge-base main origin/main` 退出 1，当前本地历史找不到共同祖先，左右独有提交数 1 和 2。未联网刷新，也无法证明最新发布状态。先由作者确认如何保留双方历史和排除 build，不能直接覆盖任一侧。本次未还原、暂存、提交、合并或推送。

## 下一轮优先级建议

1. **P0 第一个小步**。先按 [交接](HANDOVER.md) 把地图 OBB 联动及坡角传播作为一个教学单元。历史提案尚未落地。边界、坡度、隧道、回合的移动用例已获基线。需先讨论倾斜盒的 z 下界。
2. **P0 恢复可验证入口**。建议作者将 4 个旧测试和 `main` 的调用方迁移前移到对应规则开发之前，保留各用例原意。处理实际出生点与地图配置。优先恢复 `battle_test` 对回合和终局的验证能力。
3. **P0 完成硬约束**。攻击范围、可信伤害、行动额度、补给条件或代价、基地及其受损、到限和终局。同步确定冲突规则。把人工控制双方、战况与反馈、非法输入恢复、生成并保存四类记录纳入完整 CLI。建议先定记录字段，再逐个接入结算点，依据为二.2–4、三。
4. **P1**。各步小范围回归，收尾跑全量测试、修复缺陷、演示前冻结规则，逐条对照要求和实局日志，确认 Git 交付方式。**P2**。多点接地、任意 yaw 贴坡、CCD。**独立后续阶段**。Raylib 模型、交互及战况展示。基础命令行交互是必做，不能等图形阶段。

[需求矩阵](REQUIREMENTS.md) 已对四节 71 个条目逐项标注。当前最集中的缺口是 R4-01 至 R4-09 的终局与持久化。S 组需要独立的发布确认。以上为建议，未替作者批准规则变更。
