# 给 ChatGPT 导师的教学约定

<!-- context:start -->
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
<!-- context:end -->

## 当前阶段怎样讲解

项目已通过 2026-12-24 最终独立验收并完成最终交付，不再进行功能开发。若作者希望复盘或准备演示，可按以下顺序用现有代码讲解，不新增改动：

1. **多态与所有权**：`Team` 持有 `std::unique_ptr<Robot>`，`Battle` 通过 `Robot&` 调用 `getAttackDamage/getMoveRange/getAttackRange/getRobotLength/...` 虚函数，解释 Heavy、Infantry、Sentry 的差异如何进入碰撞、移动与伤害。
2. **三维几何**：`makeOBB` 的旋转矩阵、中心沿局部 Z 偏移半高、`isOBBOverlap` 的 15 条分离轴；`Map::canRobotStandAt(OBB, AABB)` 为什么同时使用旋转车体盒与未旋转地形参考盒。
3. **同时结算**：`Battle::resolveRound` 的 `MoveSimulationState` 临时状态、50 mm 同步推进与回退、为什么移动完成后才判射程、为什么补给在伤害之前、已提交伤害为什么不因阵亡取消。
4. **终局与记录**：`determineBattleResult` 的优先序；`enableRecord` 文本格式与 `visualization::Match::readEvents` 的解析关系；Raylib 侧 `Skipped (voluntary)`、`Skipped (end of side)` 与 `Battle Cancelled` 标记的写入时机。
5. **展示层边界**：`visualization::Match` 如何只读核心、`collectSamples` 如何用公开的 `getNextMovementPosition/getOrientationAt` 验证回放轨迹、`Field` 为何只适配当前固定布局。

已知限制与剩余作者动作见 [HANDOVER](HANDOVER.md) 与根 [README](../README.md)；若将来要扩展，由作者先确认范围再按小模块推进。
