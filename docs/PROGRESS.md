# 验收与回归证据

本页记录最终交付状态。最后一次全量独立验收为 **2026-12-24**；**2026-12-25** 仅针对最终交付修改做了定向编译与回归，没有重复全面审计。核心 `include/`、`src/` 与已有测试自验收以来未修改。

<!-- context:start -->
## 最终独立验收　2026-12-24

- 验收基准：提交 `824eb31b1f8c168bb52de2949f1cc465a38ea86a`（102 个跟踪文件逐一对照一致）。验收时工作树仅有 32 个 `visualization/` 文件与 2 个 `tests/raylib/` 文件未跟踪、未暂存；未改核心、配置或文档。报告原件：`D:\DSH_DATA\temp\rm-ray-accept-1224-172341\final-acceptance.log`、`final-results.csv`。
- 环境：Windows、MSYS2 UCRT64 GCC 16.2.0、C++17、Raylib 6.2、Intel Iris Xe、OpenGL 3.3；`-Wall -Wextra -Wpedantic`，核心测试保留断言，三次构建与两个独立测试编译无警告。
- 结果：**去重后 49/49 通过**。`Core` 构建 46/46 核心测试通过（无 Raylib 依赖）；`Check` 构建 47/47（同一批 46 项 + `graphical_match`，两组不能相加）；正式版 `Build` 成功，`rm_command.exe --demo` 180 帧退出 0，结束读数 60 FPS（仅代表该次短时测试）；另行编译的 `visual_acceptance_test` 与 `presented_frame_test` 均通过。报告结论：核心回归、能运行的图形交互、三维几何和完整对局结算通过。
- 几何与数据一致性：独立程序 7 组用例全部通过。核对 38,801 个地面网格点、5 片地形逐毫米剖面、102 组 OBB 的 816 个角点、4 个障碍与 2 个补给区、102 个车身外廓；重装停在 675 mm 隧道口 x=4050，步兵通过 625 mm 隧道；坐标 `(x,y,z) → (x,z,-y)/1000`。相向移动回退到 x=5650/6350；7 轮互射同时阵亡且残骸占位；第 9 回合双方基地同毁判平；第 19 回合单方全灭而基地完整时红胜；移动入/出射程、延迟补给、同回合命中均与说明一致。
- 完整对局：图形版三场分别在第 11 回合摧毁红方基地蓝胜、第 40 回合按机器人 HP 红胜、第 40 回合平局；控制台重放四场（10 回合基地、19 回合全灭、40 回合平局、40 回合到限）记录逐字节对齐；图形与控制台逐场对齐初始状态、91 个回合结束状态与 62 条指令及结算事件（保留重复次数，提交顺序可不同）。
- 交互与显示：前台可见窗口六场景（初始、旋转、调试/顶盖、红方、结算后、战报）各 3600 个采样点全部落在当前前台窗口，客户区与桌面图像一致；正式版经 Windows 消息驱动核对了选机、确认、跳过、取消、回合交接、攻击、补给、战报、相机、顶盖、调试线框与截图；控制台版 EOF 安全退出 0。主要检查图位于报告目录 `combined/arena-720.png`、`ramp-debug.png`、`tunnel-roof.png`、`tunnel.png`、`events.png`、`victory.png` 等，仓库 `docs/screenshots/` 收录其中 7 张。
- 验收列出的交付阻碍：① 图形源码、测试与资源未跟踪，需由作者纳入 Git 后从干净环境重建再发布；② `docs/ARCHITECTURE.md`、`docs/HANDOVER.md` 与 `visualization/README.md` 仍含旧版描述、规则说明不全。两项在本轮交付中处理。
- 验收非阻断项：Raylib 跳过无独立记录（本轮修复）；窗口退出无取消标记（本轮在 Raylib 修复，控制台入口仍缺）；F12 自定义截图与 Raylib 默认截图同时触发产生两张相同 PNG（保留）；核心记录回合数字与标签连写、可视化按精确文本解析（保留并注明）；地图可视化只适配固定 4/2/5 布局（保留并注明）；记录文件打开失败只在 stderr 提示（保留并注明）。
<!-- context:end -->

## 本次交付修改与定向验证　2026-12-25

### 基线

- 修改前 `HEAD = 824eb31b1f8c168bb52de2949f1cc465a38ea86a`，`git status --short` 仅 `?? tests/raylib/`、`?? visualization/`（34 个未跟踪文件）。
- 已记录 `include/`、`src/` 共 30 个核心文件的 SHA-256 基线（保存在被忽略的 `build/delivery-audit-20261225-121442/baseline.txt`）。提交前复核全部一致，核心零改动。

### 代码修改

- `visualization/Match.h` / `Match.cpp`：新增 `robotLabel()`、`note()`、`cancel()`、`cancelled`。`submit()` 在主动跳过成功后写 `Round: N<标签> Skipped (voluntary)` 且只写一次；`endSide()` 仅对余下 `ready()` 单位写 `Skipped (end of side)` 并立即 flush；`cancel()` 仅在核心 `isBattleOver()` 为 false 且未写过时，追加 `———— Battle Cancelled | Round: N | Phase: Blue planning/Red planning/Replay ————`。回放阶段写 `report.number`（正在回放的回合），规划阶段写 `battle.getRoundNumber()`。
- `visualization/VisualizationApp.cpp`：`run()` 在窗口循环结束后调用 `match->cancel()`；核心已结束或已写过时不输出。
- 未修改 `include/`、`src/`、原有测试断言、构建脚本、CMake 配置、规则、数值或地图布局。

### 实际执行的定向验证

| 项目 | 命令（在仓库根，项目内 `build\` 目录） | 结果 |
|---|---|---|
| 正式版编译 | `.\visualization\build.ps1 Build -BuildDir build\delivery-verify\release -OutDir build\delivery-verify\out` | 退出 0；26 个编译/链接步骤全部成功，无警告；日志 `build\delivery-audit-20261225-121442\release-build.log` |
| 记录行为定向测试 | UCRT64 `g++ -std=c++17 -g -Wall -Wextra -Wpedantic -I include -I visualization record_behavior_test.cpp visualization\Match.cpp librm_core.a`，随后运行 | 编译退出 0，无警告；运行输出 `PASS record behavior: voluntary skip, end-of-side skip, cancel in Blue/Red/Replay, finished no-op`。覆盖：主动跳过仅一行、重复跳过被拒且无新记录；Blue 自动跳过只记 Blue#2/#3；Replay 取消记 Round 1；Blue/Red 规划取消记 Round 1 且仅一次；40 个空回合打完为 Draw 且 `cancel()` 不追加。测试源码与日志在同一 `build\delivery-audit-20261225-121442\`（被忽略） |
| 正式版真实退出 | `Start-Process -Wait` 等待 `rm_command.exe --demo`（工作目录 `build\delivery-verify\demo-out`） | 退出码 0；`demo_records.txt` 末尾为 `———— Battle Cancelled | Round: 1 | Phase: Blue planning ————`，取消标记计数 1 |
| 图形自检 | `Check` 配置（`-DRM_GRAPHICS=ON -DRM_CHECK=ON`）后仅构建 `rm_command`，运行 `ctest -R "^graphical_match$"` | 1/1 通过，6.08 秒；`verification_records.txt` 三场共 1 条 `Skipped (voluntary)`、484 条 `Skipped (end of side)`、0 条取消（三场均打到终局）；日志 `graphical-match-test.log` |
| 独立图形验收 | 按验收报告同一组对象与参数重新编译 `tests/raylib/visual_acceptance_test.cpp` 并运行（链接本次修改后的 `Match.cpp.obj`、`Field/EffectsRenderer/InputController/CameraController` 对象与 `librm_core.a`、`-lraylib`） | 编译退出 0，7 组全部 PASS：几何、控制器/跳过、非法指令、碰撞与全灭、补给与射程、基地同毁、单方全灭。日志 `independent-compile.log`、`independent-run.log` |

本轮**没有**重跑 46 项核心回归与 `presented_frame_test`：核心与既有测试未改，2026-12-24 全量结果见上节。`tests/raylib/` 两个独立程序按验收报告单独编译，不进入根 `CMakeLists.txt`。

本次定向验证的源码/测试指纹（`include/`、`src/`、`tests/`，共 78 个 C++ 文件）与 2026-12-24 验收时一致；可视化源码不在该指纹内。导出器据此仅提示“未运行测试”，本次交付的验证范围以本节表格为准。

<!-- tested-sha256: d2a51b6b19f59547517cd31fca9353209a20dcf779a59c799405ddb0057661d0 -->

## 现有测试与证据索引

| 范围 | 说明 | 最近结果 |
|---|---|---|
| 46 项核心测试 | `tests/*.cpp`，各自独立 `main`，断言保留；`Core` 构建运行 | 2026-12-24 全部通过 |
| 图形自检 `graphical_match` | `Check` 构建的 `rm_command --verify`，`visualization/tests/VisualCheck.cpp` 经正式控制器热区/射线跑三场并生成 21 张检查图 | 2026-12-24 通过；2026-12-25 修改后定向复跑通过 |
| `tests/raylib/visual_acceptance_test.cpp` | 独立链接图形对象 + `rm_core` + Raylib 的 7 组隐藏窗口验收 | 2026-12-24 通过；2026-12-25 修改后定向复跑 7/7 通过 |
| `tests/raylib/presented_frame_test.cpp` | 可见窗口交换后读取 `GL_FRONT`，验证真实呈现与固定色对照 | 2026-12-24 通过；本轮未改显示代码，未复跑 |
| 控制台四场与图形三场 | 见上节完整对局 | 2026-12-24 逐场对齐通过 |
| 本轮记录定向测试 | 见本节表格 | 2026-12-25 通过 |

## 已知限制（当前）

1. 控制台 `src/main.cpp` 输入 EOF 中断只打印 `Input ended. Battle cancelled!`，不写取消标记；需改核心入口，不在本轮授权范围，保留。
2. `F12` 可能同时产生自定义 `rm-<毫秒>.png` 与 Raylib 默认 `screenshotNNN.png` 两张内容相同的截图，未在本轮修改。
3. 可视化按核心记录精确文本解析命中/落空/补给；核心格式改变需同步修改 `Match::readEvents`。
4. `visualization/Field.cpp` 只适配当前 4 障碍 / 2 补给区 / 5 地形布局，数量不符时抛异常；换图需更新可视化或核心提供只读集合接口。
5. 物理模型为刚性单点接地近似；无任意 yaw 贴坡、多点接地、连续碰撞检测、悬挂；无中途存档、联机、AI 对手、音效；未做长时间压力测试。
6. 图形版记录文件打不开时只在窗口创建前写 `stderr` 并返回 1，桌面无错误提示对话框。

## 交付后仍需作者完成

1. 核对远端后推送本地 `main` 到 GitHub（未执行、未强推、未改写历史）。
2. 在 GitHub 确认提交内容与可见性，随后在群内发送仓库链接。
3. 演示时由本人说明负责的核心设计与规则；AI 辅助测试与 Raylib 可视化开发如实标注。
