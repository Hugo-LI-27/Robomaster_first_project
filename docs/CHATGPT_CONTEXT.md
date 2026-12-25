# RoboMaster 战术对抗模拟系统 · 新对话上下文

导出日期 2026-12-25。请按下文的教学约定指导作者亲手开发。

源码、头文件与测试的指纹符合最近核验记录。本次导出未运行测试。

HEAD `824eb31`。状态已排除导出文件自身，未跟踪目录折叠显示。

```text
## main
 M .gitignore
 M docs/ARCHITECTURE.md
 M docs/DECISIONS.md
 M docs/HANDOVER.md
 M docs/PROGRESS.md
 M docs/PROJECT_CONTEXT.md
 M docs/REQUIREMENTS.md
 M docs/ROBOMASTER_RULES_REFERENCE.md
 M docs/TEACHING_CONTEXT.md
?? README.md
?? docs/screenshots/
?? tests/raylib/
?? visualization/
```

## 项目是什么

实验室新人考核的 RoboMaster 简化回合制对抗程序，C++17，离线运行，Windows 下提供共用核心的两套入口：

- 控制台版 `rm_console.exe`：`src/main.cpp` + `ConsoleUI.cpp`，不依赖 Raylib。
- Raylib 三维版 `rm_command.exe`：`visualization/` 下的独立三维战术指挥台，含模型、动画回放、战报、小地图、碰撞调试。

双方各一座 100 HP 基地、各三台机器人；在 12000 × 8000 mm 三维地图上人工提交行动，统一结算，继续到基地被毁、全灭或 40 回合上限。详细规则见根 [README](../README.md)；架构见 [ARCHITECTURE](ARCHITECTURE.md)；逐条验收见 [REQUIREMENTS](REQUIREMENTS.md)；证据见 [PROGRESS](PROGRESS.md)。

## 必须保持的既定规则

- 保持三维：`Position{x,y,z}` 为毫米整数，机器人位置是底面中心，`z` 为地面高度；姿态为弧度 yaw/pitch/roll。地形含 Ground、Highland、Ramp、Tunnel，坡面采用刚性底盘。
- 三机型：Heavy 180 HP / 10 弹 / 伤害 40 / 移动 1 m / 射程 3 m / 900×800×700；Infantry 140 / 20 / 20 / 2 m / 3 m / 700×600×600；Sentry 150 / 24 / 15 / 1 m / 5 m / 800×800×650。基地 100 HP，是逻辑点，无实体碰撞。
- 双方先提交、后统一结算：`Battle::resolveRound()` 一次完成。移动按 50 mm 同步预测，地图或机器人 OBB 冲突时停在最后安全位置并结束本轮移动，不绕路、不反弹；静止与阵亡残骸都占位。
- 结算顺序：所有移动 → 补给（+30 HP、+5 弹，均封顶，行动前须在己方补给区且未满状态）→ 机器人攻击（提交时扣 1 弹、移动结束后按三维底心距判射程，落空不退弹）→ 基地攻击。已成功提交的攻击不会因同回合阵亡取消；伤害依提交顺序逐条应用。
- 胜负优先级：双方基地俱毁平局；单方基地毁对方胜；双方全灭平局；单方全灭对方胜；到 40 回合先比基地 HP，再比机器人总 HP，仍同则平局。终局后不重置行动状态、不增加回合号。
- 记录：核心 `Battle::enableRecord` 追加写 `battle_records.txt`，含初始状态、有效行动、`Round End` 完整状态与 `Battle Result`。Raylib 版额外写 `Skipped (voluntary)` / `Skipped (end of side)` 与未完成退出时的 `———— Battle Cancelled | Round: N | Phase: ... ————`。
- 核心保留 AABB 快筛、OBB 定向盒与 15 轴 SAT；`Robot::tryMove/attack` 等底层入口只用于教学与测试，正式对局走 `Battle::submit*`。

## 当前验收结论（2026-12-24）

独立验收对照基准提交 `824eb31`：核心回归 46/46、联合 Check 47/47、两个另行编译的图形程序通过，按独立入口去重 **49/49 通过**；正式版可见窗口 180 帧退出码 0，前台桌面与客户区六场景逐像素对照通过；图形版三场真实对局（第 11 回合蓝方摧毁红方基地、第 40 回合红方按机器人 HP 胜、第 40 回合平局）与控制台逐回合对齐；独立几何/交互用例 7 组全部通过。报告位于本机 `D:\DSH_DATA\temp\rm-ray-accept-1224-172341\final-acceptance.log`（仓库外，不随 Git 分发）。

报告列出的两个交付阻碍——“图形模块未跟踪/仓库交付不全”和“项目说明落后”——已由最终交付提交处理。原报告的非阻断建议中，本轮只修复 Raylib 主动 / 自动跳过记录与中途退出取消标记；其余按下文“已知限制”保留。

## 本轮交付改动（2026-12-25）

- `visualization/Match.h`、`Match.cpp`：`submit()` 对主动跳过写 `Skipped (voluntary)`；`endSide()` 对余下就绪单位写 `Skipped (end of side)` 并立即 flush；新增 `cancel()`，仅在核心尚未判出结果时写一次取消标记（规划阶段记当前回合，回放阶段记正在回放的回合）。
- `visualization/VisualizationApp.cpp`：`run()` 退出循环后调用 `match->cancel()`；已完赛不写。
- 根 `README.md` 新增；`docs/ARCHITECTURE.md`、`HANDOVER.md`、`REQUIREMENTS.md`、`PROGRESS.md`、`DECISIONS.md`、`PROJECT_CONTEXT.md`、`TEACHING_CONTEXT.md`、`ROBOMASTER_RULES_REFERENCE.md`、`visualization/README.md` 按实际代码与验收报告更新；`docs/CHATGPT_CONTEXT.md` 由既有导出器重生成。
- `docs/screenshots/` 纳入 7 张 2026-12-24 验收真实运行截图；`.gitignore` 补充排除临时日志/缓存等；`visualization/` 源码、资源与 `tests/raylib/` 两个独立验收程序纳入 Git。
- 未修改 `include/`、`src/`、`tests/` 已有内容、既有测试断言、核心规则、机器人属性或地图布局；未删除已有文件；未推送、未改写历史。

## 本轮定向验证（未重复全量审计）

- 正式版 `build.ps1 Build` 成功、无警告；`rm_command.exe --demo` 退出码 0，`demo_records.txt` 含 `———— Battle Cancelled | Round: 1 | Phase: Blue planning ————`。
- 独立记录测试通过：主动跳过仅记一次、重复提交无记录；结束本方只对余下就绪单位记自动跳过；蓝方规划 / 红方规划 / 回放阶段取消标记正确且仅一次；完整 40 回合完赛不写取消标记。
- 独立 `visual_acceptance_test` 7 组全部通过；Check 构建的 `graphical_match` 1/1 通过（`verification_records.txt`：1 条主动跳过、484 条自动跳过、0 条取消，因三场均完赛）。
- 本轮没有重跑 46 项核心测试与 `presented_frame_test`；核心代码、已有测试未改，2026-12-24 全量结果仍见进度文档。详细命令和日志在 `build/delivery-audit-20261225-121442/`（本地被忽略目录）。

## 交付命令速查

```powershell
# 在 E:\Robomaster_first_project\project 执行
.\visualization\build.ps1 Build -BuildDir build\raylib -OutDir build\raylib\run   # 正式图形版
.\visualization\build.ps1 Core  -BuildDir build\console -OutDir build\console\run # 控制台 + 46 项测试
.\visualization\build.ps1 Check -BuildDir build\check -OutDir build\check\run      # 47 项 CTest（可选，较慢）
```

手动运行 exe 前把 `C:\msys64\ucrt64\bin` 加入 `PATH`；详细环境、参数、操作表与截图见根 [README](../README.md)。

## 已知限制与延期事项

- 控制台 `src/main.cpp` 输入 EOF 中断时仅打印 `Input ended. Battle cancelled!`，不写取消标记；修复需改核心入口，不在本轮授权内，未做。
- Raylib `F12` 与默认截图可能各存一张相同的 PNG；非阻断，未改。
- 记录解析依赖核心精确文本；地图可视化只适配当前 4 障碍 / 2 补给区 / 5 地形布局，换图或改记录格式需同步修改 `visualization/Field.cpp`、`Match.cpp`。
- 物理模型为刚性单点接地近似，无任意 yaw 贴坡、多点接地、连续碰撞检测、悬挂；无中途存档、联机、AI 对手、音效；未做长时间压力测试。
- 图形版记录文件打不开时只在 stderr 报告并返回 1，桌面无错误对话框。
- 可选的后续扩展（非交付必需）：核心提供公开的跳过/取消记录接口或只读地图集合接口，从 `src/` 修复控制台取消标记，统一 F12 截图。开始任何扩展前先读需求与验收报告，保持规则不变或由作者重新决策。

## 最终独立验收　2026-12-24

- 验收基准：提交 `824eb31b1f8c168bb52de2949f1cc465a38ea86a`（102 个跟踪文件逐一对照一致）。验收时工作树仅有 32 个 `visualization/` 文件与 2 个 `tests/raylib/` 文件未跟踪、未暂存；未改核心、配置或文档。报告原件：`D:\DSH_DATA\temp\rm-ray-accept-1224-172341\final-acceptance.log`、`final-results.csv`。
- 环境：Windows、MSYS2 UCRT64 GCC 16.2.0、C++17、Raylib 6.2、Intel Iris Xe、OpenGL 3.3；`-Wall -Wextra -Wpedantic`，核心测试保留断言，三次构建与两个独立测试编译无警告。
- 结果：**去重后 49/49 通过**。`Core` 构建 46/46 核心测试通过（无 Raylib 依赖）；`Check` 构建 47/47（同一批 46 项 + `graphical_match`，两组不能相加）；正式版 `Build` 成功，`rm_command.exe --demo` 180 帧退出 0，结束读数 60 FPS（仅代表该次短时测试）；另行编译的 `visual_acceptance_test` 与 `presented_frame_test` 均通过。报告结论：核心回归、能运行的图形交互、三维几何和完整对局结算通过。
- 几何与数据一致性：独立程序 7 组用例全部通过。核对 38,801 个地面网格点、5 片地形逐毫米剖面、102 组 OBB 的 816 个角点、4 个障碍与 2 个补给区、102 个车身外廓；重装停在 675 mm 隧道口 x=4050，步兵通过 625 mm 隧道；坐标 `(x,y,z) → (x,z,-y)/1000`。相向移动回退到 x=5650/6350；7 轮互射同时阵亡且残骸占位；第 9 回合双方基地同毁判平；第 19 回合单方全灭而基地完整时红胜；移动入/出射程、延迟补给、同回合命中均与说明一致。
- 完整对局：图形版三场分别在第 11 回合摧毁红方基地蓝胜、第 40 回合按机器人 HP 红胜、第 40 回合平局；控制台重放四场（10 回合基地、19 回合全灭、40 回合平局、40 回合到限）记录逐字节对齐；图形与控制台逐场对齐初始状态、91 个回合结束状态与 62 条指令及结算事件（保留重复次数，提交顺序可不同）。
- 交互与显示：前台可见窗口六场景（初始、旋转、调试/顶盖、红方、结算后、战报）各 3600 个采样点全部落在当前前台窗口，客户区与桌面图像一致；正式版经 Windows 消息驱动核对了选机、确认、跳过、取消、回合交接、攻击、补给、战报、相机、顶盖、调试线框与截图；控制台版 EOF 安全退出 0。主要检查图位于报告目录 `combined/arena-720.png`、`ramp-debug.png`、`tunnel-roof.png`、`tunnel.png`、`events.png`、`victory.png` 等，仓库 `docs/screenshots/` 收录其中 7 张。
- 验收列出的交付阻碍：① 图形源码、测试与资源未跟踪，需由作者纳入 Git 后从干净环境重建再发布；② `docs/ARCHITECTURE.md`、`docs/HANDOVER.md` 与 `visualization/README.md` 仍含旧版描述、规则说明不全。两项在本轮交付中处理。
- 验收非阻断项：Raylib 跳过无独立记录（本轮修复）；窗口退出无取消标记（本轮在 Raylib 修复，控制台入口仍缺）；F12 自定义截图与 Raylib 默认截图同时触发产生两张相同 PNG（保留）；核心记录回合数字与标签连写、可视化按精确文本解析（保留并注明）；地图可视化只适配固定 4/2/5 布局（保留并注明）；记录文件打开失败只在 stderr 提示（保留并注明）。

## 任务书的约束

以下引用仓库上一级的 `RoboMaster_CPP_Project_Brief(1).docx`。括号内为知识库追踪分组。

- 一、二.1（G、R1）要求本人用 C++ 独立完成离线回合制整局。红蓝各一座基地、各至少三台且各至少三种有实质能力差异的机器人。每台有位置、生命、弹药、行动状态。
- 二.2、二.3（R2、R3）要求地图有障碍和补给区域，位置、障碍实际限制行动。能人工选择两方各机的移动、攻击、补给，攻击受距离和弹药限制，补给有明确条件或代价。显示战况并反馈行动结果，伤害、耗弹、阵亡、基地受损改变后续比赛，禁用固定剧情或结局。
- 二.4（R4）要求基地摧毁即终局，另设每局回合上限及到限判胜或判平规则。程序须生成并保存对局记录，含初始状态、有效行动、关键状态变化、最终结果。
- 三（D、T）要求本人定地图、数值、类型及其余规则，演示前说明行动顺序和额度、合法性、障碍与占位、攻击与补给、阵亡、终局。边界与冲突有唯一结果，实跑须一致。封装、继承、多态要实际参与业务，库仅辅助。非法输入或行动要反馈，不崩溃、不越界、资源不为负、不可绕过规则。
- 四（S）要求 Git 管理历史、发布 GitHub，完成后在群里发链接。未授予自动发布或代发权限。任务书允许简化赛规和自选展示，不涉及硬件，未列独立加分项。

最终验收结论（2026-12-24）：核心回归、能运行的图形交互、三维几何和完整对局结算通过；原有 46 个核心测试与图形检查均通过，另行编译的 2 个程序均通过，按独立入口去重后 **49/49 通过**。报告指出的交付阻碍为仓库交付不全与项目说明落后，已由最终交付提交与文档更新处理；GitHub 推送与群链接由作者完成。报告同时列出非阻断建议：跳过/取消记录（本轮已补 Raylib 版）、F12 双截图、记录文本耦合、地图可视化固定布局、启动记录失败无桌面提示等，详见根 README“已知限制”。

## 适用赛制与考核边界

本地原件 `RoboMaster 2027 机甲大师高校联盟赛比赛规则手册 V1.0.0（20261015）.pdf`。封面为 2026 年 10 月，修改日志 p.2 确认 V1.0.0 于 2026-10-15 首次发布。下文均用印刷页码，PDF 阅读器顺序页加 1，例如 p.24 是第 25 页。只针对这份手册，不推断后续修订。

本文件只是**背景参考**，不是项目规则来源；考核约束来自上一级任务书，项目实际规则以根 [README](../README.md) 与 [DECISIONS](DECISIONS.md) 为准。项目采用自定简化规则，不要求复刻官方赛规。

| 3V3 原文 | 参考内容 | 项目最终处理 |
|---|---|---|
| §1.2 p.10、§3.1 pp.16–21 | 取消英雄，使用重装、步兵、哨兵。比赛哨兵自动运行。 | 采用 Heavy、Infantry、Sentry 三型；任务书要求双方可人工选行动，故哨兵也由玩家操作。 |
| §3.2 pp.21–27，图 3-4 至 3-10 | 12 m × 8 m 战场，启动区兼补给区，有高地、隧道、控制区。 | 采用 12000 × 8000 mm；地形高度、位置、补给区、障碍为项目自定，见根 README。 |
| §3.3.2–3.3.3 pp.34–36 | 己方补给区可回血，部分机型可兑换弹药额度。 | 采用己方补给区概念：每台机器人消耗一次行动，回复 30 HP、5 弹药并封顶；无金币兑换。 |
| §3 p.16、§3.3.4 pp.36–37、§3.3.7 p.38 | 5 分钟、控制度初值 600，按控制度等判胜。场地设施表未规定可摧毁基地。 | 不用控制度或计时；采用任务书要求的基地摧毁、全灭与 40 回合上限，到限依次比较基地 HP、机器人总 HP，仍同平局。 |

## 最终规则摘要与延期事项

- 三维毫米坐标、底面中心定位；三型 Heavy（180 HP / 10 弹 / 40 伤害 / 1 m 移动 / 3 m 射程 / 900×800×700）、Infantry（140 / 20 / 20 / 2 m / 3 m / 700×600×600）、Sentry（150 / 24 / 15 / 1 m / 5 m / 800×800×650）；基地 100 HP 逻辑点；每队基地 1 座、机器人 3 台；默认 40 回合上限。
- 蓝方先、红方后提交，红方结束本方后一次 `Battle::resolveRound`。结算顺序：所有移动（50 mm 同步预测，地图或机器人 OBB 阻挡则回退并停在本轮最后安全点）→ 补给（+30 HP/+5 弹，封顶）→ 机器人攻击（提交扣弹、移动后三维射程判定、落空不退弹）→ 基地攻击 → `determineBattleResult`。
- 终局优先级：双方基地俱毁平局；单方基地毁对方胜；双方全灭平局；单方全灭对方胜；到限先比基地 HP、再比机器人总 HP、仍同平局。已提交伤害不因同回合阵亡取消；终局不再重置行动或增加回合号。
- 记录用 `Battle::enableRecord` 追加写 `battle_records.txt`（初始状态、有效行动、`Round End` 完整状态、`Battle Result`）；Raylib 另写 `Skipped (voluntary)`、`Skipped (end of side)` 与未完结退出的 `Battle Cancelled` 标记。控制台 EOF 取消标记、F12 双截图、记录文本解析耦合、固定 4/2/5 地图可视化、高级接地/连续碰撞检测均延期或列为已知限制，不在最终交付范围。

## 如何带我理解项目

1. 我有 C 基础，正在学习 C++。用熟悉的栈对象、地址和函数调用解释必要的新概念。不要默认我已掌握复杂模板或线性代数。
2. 我决定规则、理解设计并亲手写核心代码。导师解释方案、检视实现、给小步指导；Codex/AI 辅助检索、审查、编译测试、文档与 Raylib 可视化开发。
3. 讲代码前先说清为什么要这样改、原理、数据从哪里来、修改后流向哪里，再解释相关语法。遇到规则冲突，给出具体例子和取舍，留给我决定。
4. 所有 C++ 示例都要有清晰详细的中文注释。难点逐行解释，常规操作按逻辑块解释，尤其注明引用、所有权、坐标单位和状态变化。
5. 头文件统一使用 Header Guard，即 `#ifndef`、`#define`、`#endif`。不要使用 `#pragma once`。
6. 修改建议要定位到文件、函数、可搜索的原语句和确切的插入前后或替换起止位置，写明预期结果和编译、运行命令。行号随改动漂移，以最新文件核对锚点。
7. 一次集中改一个小模块，编译并跑对应测试，遇到错误先定位第一条有效诊断，快速修复后回归。不要逐行反复确认。
8. 不重复讲我已掌握的内容。既有练习涉及类、构造、继承、多态和 vector，项目已用引用、unique_ptr 和虚函数。按实际卡点补讲，不把“写过”等同于全部掌握。
9. 不随意推翻 Team、三维地形、AABB/OBB/SAT 或既有测试。优先审阅最新代码，不能将历史草案或旧 PASS 当作现状。已提供且能读取的材料无需重复索取。
10. 兼顾进度、理解和考核自主性。每一步以我能解释改动、亲手复现、知道通过标准为目标。不要擅自扩大物理模型或改动已定稿规则。
11. 特别生成验证输出代码时，每行尽量前置一个实际 tab，不另写分段标题注释，保留必要的行内中文注释。这一格式仅限验证输出，不改变正常项目缩进。

摘自 `docs/HANDOVER.md`、`docs/PROGRESS.md`、`docs/REQUIREMENTS.md`、`docs/ROBOMASTER_RULES_REFERENCE.md`、`docs/DECISIONS.md`、`docs/TEACHING_CONTEXT.md`。请更新源文档后重新导出。

<!-- export-sha256: 3d4dfb1a66513689ad5d984583d858701e309a80c695978c21404c1896f9adb3 -->
