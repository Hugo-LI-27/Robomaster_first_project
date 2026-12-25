# 项目交接（最终交付）

2026-12-25。项目已通过 2026-12-24 最终独立验收，现处于交付收尾阶段：不再新增功能。核心 C++ 业务逻辑由本人负责；AI 辅助测试与 Raylib 可视化开发（含文档整理）。剩余动作只有作者侧的 GitHub 推送与群内发送链接，以及可选的后续改进。

<!-- context:start -->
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
<!-- context:end -->

## 作者待办

1. `git remote -v` 核对远端后推送本地 `main` 到 GitHub（本会话不执行远程推送；若远端已有不相关历史，不强制推送）。
2. 确认 GitHub 可见性与最新提交内容后，在群内发送仓库链接。
3. 演示时由本人说明自己负责的核心逻辑与设计取舍（AI 辅助测试与 Raylib 可视化开发应如实说明）。
