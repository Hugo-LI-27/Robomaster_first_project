# 当前架构与一回合的数据流

以 2026-12-25 交付工作树与 2026-12-24 最终独立验收为准。核心业务在 `include/`、`src/`；Raylib 三维前端是独立的 `visualization/`，只读取核心公开接口与记录流，不复制、不绕过规则。

## 分层总览

```mermaid
flowchart LR
    subgraph Core["核心业务（include/ + src/）"]
        R["Robot / HeavyRobot / InfantryRobot / SentryRobot"]
        T["Team（unique_ptr&lt;Robot&gt; + Base）"]
        M["Map / Terrain / SupplyZone / AABB / OBB"]
        B["Battle（提交、结算、裁决、记录）"]
        B --> R
        B --> T
        B --> M
        T --> R
        R --> M
    end
    subgraph CLI["控制台入口"]
        CM["src/main.cpp"] --> CU["ConsoleUI.cpp"]
        CU --> B
    end
    subgraph GUI["Raylib 前端（visualization/）"]
        VM["Match：包装 Battle，缓冲并解析记录"]
        IN["InputController / CameraController"]
        FX["EffectsRenderer：回放与特效"]
        RD["Field / SceneRenderer / RobotRenderer / BattleHUD / assets"]
        VM --> B
        IN --> VM
        FX --> VM
        RD --> VM
    end
```

- 核心只依赖 C++17 标准库；Raylib 仅用于展示层。
- 控制台与图形版共用 `Battle`、`Map`、`Team`、机器人派生类等全部业务对象。`visualization/CMakeLists.txt` 直接把 `src/` 中除 `main.cpp` 外的实现编为 `rm_core`；`src/main.cpp` 与 `ConsoleUI.cpp` 只在 `RM_CHECK=ON` 时构成 `rm_console`。
- 地图由 `setupBattlefield(Map&)` 统一构建，两个入口使用同一份布局与初始阵容。

## 对象关系与生命周期

```mermaid
classDiagram
    class Robot
    Robot <|-- HeavyRobot
    Robot <|-- InfantryRobot
    Robot <|-- SentryRobot
    Team "1" *-- "0..*" Robot : vector~unique_ptr~
    Team "1" *-- "1" Base
    Battle --> "2" Team : borrows
    Battle --> "1" Map : borrows
    Battle *-- "0..*" MoveOrder
    Battle *-- "0..*" AttackOrder
    Battle *-- "0..*" BaseAttackOrder
    Battle *-- "0..*" SupplyOrder
    MoveOrder --> Robot
    AttackOrder --> Robot
    BaseAttackOrder --> Robot
    BaseAttackOrder --> Base
    SupplyOrder --> Robot
    Map *-- Terrain
    Terrain *-- "0..*" TerrainRegion
    Map *-- "0..*" AABB : obstacles
    Map *-- "0..*" SupplyZone
    Robot *-- Position
    Robot *-- RobotOrientation
    Robot ..> AABB
    Robot ..> OBB
```

- `Team` 用 `std::vector<std::unique_ptr<Robot>>` 独占多态机器人，`addRobot` 忽略空指针并转移所有权；`getRobot` 的 const / 非 const 重载返回引用，索引用 `at`，越界抛 `std::out_of_range`。`Team` 同时按值持有 `Base`。
- `Battle(Team& blue, Team& red, Map& map, int maxRounds = 40)` 借用两队与地图，调用者保证它们比 `Battle` 存活更久。订单保存 `Robot*`，不拥有对象。`visualization::Match` 中 `field`、`blue`、`red` 先声明，`battle` 后声明，因此析构顺序安全；重开一局时整组替换 `Match`，不保留旧车指针。
- `Robot` 可直接实例化，析构为虚函数；三个派生类覆写 `getRobotType`、`getAttackDamage`、`getMoveRange`、`getAttackRange`、`getRobotLength/Width/Height`。`Team` 的容器与 `Battle` 只通过 `Robot&` / `const Robot&` 访问，所有机型差异都经虚函数分派进入业务。
- `MoveSimulationState` 是 `Battle::resolveRound` 内的临时结构，含当前 / 目标 / 预测位置、当前 / 预测姿态、`hasMoveOrder`、`stopped`、`finished`。

## Robot 的状态与多态

| 类 | HP / 弹药初值 | 伤害 | 移动上限 | 射程 | 长 × 宽 × 高（mm） |
|---|---|---:|---:|---:|---|
| `Robot`（基类默认） | 构造传入 | 20 | 1000 mm | 1 m | 600 × 600 × 500 |
| `HeavyRobot` | 180 / 10 | 40 | 1000 mm | 3 m | 900 × 800 × 700 |
| `InfantryRobot` | 140 / 20 | 20 | 2000 mm | 3 m | 700 × 600 × 600 |
| `SentryRobot` | 150 / 24 | 15 | 1000 mm | 5 m | 800 × 800 × 650 |

- 坐标：`Position` 三个 `int`，单位 mm；机器人 `position` 是底面中心，`z` 等于所在地面高度。`RobotOrientation` 为三个 `double`（弧度）：`yaw` 绕 z，`pitch` 绕局部 y，`roll` 绕局部 x。
- `ActionState` 只有 `Ready` / `Acted`。`markActed()` 仅当存活且 `Ready` 时转为 `Acted`；`resetActionState()` 只重置存活者；阵亡者保持原状态但所有提交接口都会因 `hp <= 0` 拒绝。
- `takeDamage` 忽略非正伤害并把 HP 下限截至 0；`heal` 忽略非正量且不允许从 0 恢复，结果不超过上限；`consumeAmmo` 拒绝非正数或余额不足；`restoreAmmo` 忽略非正量且结果为 0 的机器人不恢复，不超过上限。`moveTo`、`setOrientation`、`updateOrientation` 是底层操作，不检查回合规则；实际对局由 `Battle` 的结算写回。
- 独立方法 `Robot::tryMove`、`Robot::attack` 保留给单元测试与教学，分别实现了“整次采样全部合法才移动、否则整次失败”和即时攻击；正式控制台与图形对局只调用 `Battle::submit*` + `resolveRound`。

## 三维几何、碰撞与地形

- `AABB`：轴对齐包围盒；`isAABBOverlap` 要求 x、y、z 三轴严格重叠，贴面不算。
- `makeOBB(position, length, width, height, orientation)`：按 `Rz(yaw) · Ry(-pitch) · Rx(roll)` 计算旋转矩阵，三列是局部轴；中心在底面中心沿局部 z 方向偏移半高；半尺寸为长宽高的一半。`Robot::getCollisionBoxAt` 是未旋转的轴对齐参考盒（从底面到车高）；`Robot::getCollisionOBBAt` 是定向车体盒。
- `isOBBOverlap`：先用两者的外接 AABB（下取整最小、上取整最大）快速排除，再检查 15 条分离轴：A/B 各 3 条局部轴与 9 条叉乘轴。绝对旋转矩阵加 `1e-8`，只要存在一条分离轴就无碰撞；否则视为重叠。
- 地图障碍：存储为静态 `AABB`，`Map::isObstacle(const OBB&)` 通过 `makeObstacleOBB` 转成轴对齐 OBB 后做 SAT；`Map::isObstacle(const AABB&)` 直接用 AABB。
- `Map::canRobotStandAt(const OBB& robotBox, const AABB& terrainBox)` 是移动使用的联合判据：
  1. `getAABBFromOBB(robotBox)` 的 `x/y` 范围必须在场地内；
  2. 未旋转的 `terrainBox` 必须有效且 `minZ ≥ 0`；
  3. 定向车体 OBB 不得与障碍 OBB 重叠（SAT）；
  4. `terrainBox` 必须通过 `Terrain::canStandAt(const AABB&)`（底面中心地面高度、隧道净空、任何与隧道 XY 重叠的参考盒顶部不得穿出顶盖）。
- `Terrain` 保存互不重叠的 `TerrainRegion`（闭合 XY 区间，共边也不允许重叠）。`getSurfaceHeight` 对 Ground / Highland / Tunnel 返回固定高度，对 Ramp 沿指定轴整数线性插值；未覆盖区域高度 0。`getOrientationAt` 对 X 方向坡道返回 `pitch = atan2(高差, 水平长度)`，对 Y 方向坡道返回 `roll`；非坡道返回零。`canStandAt(Position, height)` 要求位置 z 等于地面高度，并对包含该点的隧道检查 `z + robotHeight ≤ ceilingHeight`。
- 当前 `setupBattlefield` 布局：4 个 500 × 400 × 700 mm 障碍、2 个队伍补给区、5 片地形（X 方向上升坡道、高台、X 方向下降坡道、两条净空不同的隧道），具体坐标见根 [README](../README.md#三维地图)。

## 一回合的数据流

```mermaid
flowchart TD
    S["回合开始：存活者 Ready"] --> R0["蓝方逐台提交"]
    R0 -->|成功| Q["订单队列：waitingMoves / waitingAttacks / waitingBaseAttacks / waitingSupplies"]
    R0 --> R1["蓝方结束本方"]
    R1 --> R2["红方逐台提交"]
    R2 --> R3["红方结束本方：界面关闭提交入口"]
    R3 --> RS["Battle::resolveRound()"]
    RS --> ST["建立全员 MoveSimulationState，匹配取走 waitingMoves"]
    ST --> STEP["预测下一步 XY；剩余 ≤ 50 mm 直接到目标"]
    STEP --> Z["按地形求 z 与新 pitch/roll，保留 yaw"]
    Z --> MAP["地图检查：边界 + OBB 障碍 SAT + 地形参考盒"]
    MAP -->|失败| STOP["stopped=true，保留上一位置"]
    MAP -->|通过| PAIR["两两检查机器人 OBB（含静止/残骸）"]
    PAIR -->|重叠| ROLL["移动方回退本步并永久停止"]
    PAIR -->|无重叠| ADV["推进未停止的移动者临时位置"]
    ADV --> MORE{"还有未完成移动？"}
    MORE -->|是| STEP
    MORE -->|否| WRITE["写回移动位置与姿态；记录 Moved to"]
    WRITE --> SUP["结算补给：存活且仍在己方补给区 → +30 HP、+5 弹，封顶"]
    SUP --> ATK["按队列结算机器人攻击：射程在移动后判定，命中扣血"]
    ATK --> BATK["按队列结算基地攻击"]
    BATK --> RES["determineBattleResult()"]
    RES --> LOG["recordState(\"Round End\")；终局写 Battle Result"]
    LOG -->|未终局| NEXT["重置存活者行动状态，回合号 +1"]
    NEXT --> S
    LOG -->|已终局| OVER["结束：不再重置、不再加回合"]
```

### 提交流程

| 提交接口（`src/Battle.cpp`） | 主要检查 | 成功后动作 |
|---|---|---|
| `submitMove(robot, target, message)` | 未结束、存活、属于本场、`Ready`、未提交移动、目标在地图内（z 视作 0）、目标与当前位置不同、水平距离 ≤ `getMoveRange()×1000` mm | `markActed`，`waitingMoves.push_back`，记录 `Move to (x, y)` |
| `submitAttack(attacker, target, message)` | 未结束、不是自己、双方存活、伤害 > 0、属于敌对两队、攻击者未提交移动、`markActed`、`consumeAmmo(1)` 成功（失败则 `resetActionState`） | 扣 1 弹，`waitingAttacks.push_back({attacker,target,damage})`，记录 `Attack <目标>` |
| `submitBaseAttack(attacker, message)` | 未结束、存活、找到其敌方基地、敌方基地未毁、伤害 > 0、`markActed`、扣 1 弹成功（失败恢复 `Ready`） | 扣 1 弹，入队 `waitingBaseAttacks`，记录 `Attack enemy base` |
| `submitSupply(robot, message)` | 未结束、存活、属于本场、位于己方补给区（三维半开区间）、HP 与弹药不同时满、`markActed` | 入队 `waitingSupplies`，记录 `Supply` |

- 提交返回 `false` 时只写 `message`，不改订单、资源或行动状态（扣弹失败会恢复为 `Ready`）。不存在“先占位后扣资源”的半成功状态。
- 攻击与基地攻击**不检查距离**，距离在结算时检查；伤害使用机型虚函数 `getAttackDamage()` 并在入队时快照。基地攻击没有“已攻击者死亡就取消”的逻辑：队列中已成功提交的伤害都会执行。
- 核心里没有 `submitSkip`；跳过仅存在于界面层（控制台 `0` 不提交订单；Raylib 只写 `Choice`/订单表，不改变 `Robot::ActionState`）。

### 移动的同步预测与回退

- `getNextMovementPosition(current, target)`（`src/MovementStep.cpp`）取水平剩余距离：若 ≤ 50 mm，返回目标；否则按 `50/距离` 比例分别对 dx、dy 做 `std::lround` 后相加。它不保证欧氏步长恰为 50 mm，也没有寻路。
- 每步先为所有仍有订单且未停止/未完成的机器人计算下一步与姿态；某一步地图检查失败时把该机器人 `stopped=true` 并恢复本步位置和姿态，不再继续。
- 机器人对检查只针对“至少一方在本步仍在移动”的对，使用双方预测位置与预测姿态的 OBB；重叠则把仍在移动的一方标为停止并回退本步。因为回退可能让别的对象重新变得可移动，代码用 `do…while(hasNewstop)` 反复检查，直到一整轮没有新增停止者。
- 所有步结束后，`hasMoveOrder` 的机器人把 `currentPosition/currentOrientation` 写回真实对象；没有做“先到先得”的写回竞争。已停止者写回的是最后一个安全位置；到达目标者写回目标点。
- `Battle` 内部逐步检查地图使用 `Map::canRobotStandAt(OBB, AABB)`，姿态每步更新（`getOrientationAt` + 保留 yaw）；`Robot::tryMove` 是另一条独立入口，语义不同（整次成功或整次失败），不参与正式对局。

### 伤害、补给与终局

- 结算顺序固定为：移动写回 → 补给 → 机器人攻击 → 基地攻击 → `determineBattleResult()`。因此补给可抵消同回合后续伤害；射程按移动后的位置判定。
- 每回合结算后若未终局：所有存活机器人 `resetActionState()`（阵亡者重置无效果），`roundNumber++`。若本回合判出终局：直接返回，不重置行动状态，也不增加回合号。
- `determineBattleResult()` 顺序：双方基地全毁 → 平局；仅蓝基毁 → 红胜；仅红基毁 → 蓝胜；双方机器人总 HP 都为 0 → 平局；仅蓝方全灭 → 红胜；仅红方全灭 → 蓝胜；`roundNumber >= roundLimit` 时先比基地 HP，再比机器人总 HP，仍相同则平局；否则继续。完整表格见根 README“胜负裁决”。

## 对局记录管线

- 核心：`Battle::enableRecord(std::ostream&)` 保存流地址并写 `———— Battle Begin ————`、地图尺寸、回合上限与 `Initial State`。`recordEvent` 仅在有记录流时输出 `Round: N<标签> <事件>`（数字与标签直接相连是既有格式）；`recordState` 输出 `阶段 | Round: N`、双方基地与全车状态，终局时追加 `Battle Result: ...`。
- 控制台：`src/main.cpp` 以 `std::ios::app` 打开工作目录的 `battle_records.txt` 并调用 `enableRecord`；打不开则退出 1。
- Raylib：`visualization::Match` 构造时把 `battle.enableRecord(buffer)` 指向自身的 `std::ostringstream`，每次操作后 `flush()` 把原文追加到外部流（`main.cpp` 打开的工作目录 `battle_records.txt`、`demo_records.txt` 或 `verification_records.txt`）。`resolve()` 只把本轮 `resolveRound` 新产生的文本交给 `readEvents` 解析，结合核心前后读数生成回放轨迹与战报事件。
- 可视化补充记录（2026-12-25）：核心没有公开的跳过/取消记录接口，`Match::note()` 复用同一记录流和核心行格式，追加 `Skipped (voluntary)`、`Skipped (end of side)`；`Match::cancel()` 在核心未判出结果时写一次 `———— Battle Cancelled | Round: N | Phase: Blue planning/Red planning/Replay ————`。这些行为只改记录文本，不改任何核心状态或规则。控制台 EOF 取消标记仍缺失（需改核心，不在本轮授权内）。
- 记录解析是文本耦合：`Match::readEvents` 识别 `Round: N<标签> ` 开头的 `Hit/Missed/Supplied` 行；无法识别时战报提示核对原始记录，不生成虚假事件。

## Raylib 可视化架构（`visualization/`）

| 文件 | 职责 |
|---|---|
| `main.cpp`、`VisualizationApp.*` | 打开记录流、创建窗口、帧循环、F12 截图、正常退出后调用 `Match::cancel()`、`--demo` 帧数上限 |
| `Match.*` | 拥有地图、两队与 `Battle`；界面侧 `Choice`/`Phase` 状态机（Blue → Red → Replay → Finished）、提交包装、记录缓冲与解析、移动采样验证、补充跳过/取消记录 |
| `Field.*` | 毫米到米与坐标轴转换 `(x,y,z) → (x,z,-y)/1000`；在开局用 100 mm 网格经 `Map`/`Terrain` 公开查询重建当前布局的 4 障碍、2 补给区、5 地形；地面与单位/基地射线拾取 |
| `Geometry.*`、`SceneRenderer.*`、`RobotRenderer.*`、`assets/Arena.*`、`assets/Robots.*` | 网格、材质、阴影、场地/基地/三种原创机器人模型、范围与调试线框渲染 |
| `BattleHUD.*` | 顶部基地与回合栏、两侧编队卡、小地图、战报弹层、底部行动按钮与提示；加载 Windows 中文字体与 Bahnschrift 数字字体 |
| `CameraController.*`、`InputController.*` | 相机旋转/缩放/平移/聚焦；基于逻辑布局热区与三维射线的输入；50 mm 网格吸附（Shift 取消）；所有键盘/鼠标操作入口 |
| `EffectsRenderer.*` | 依据核心真实采样轨迹做相邻点光滑平移回放；血条、弹药、基地数值在正确的动画阶段变化；命中、落空、补给等特效 |
| `assets/metal.vs`、`metal.fs` | 原创顶点/片段着色器（金属材质、警示纹、光照） |
| `tests/VisualCheck.cpp` | `RM_VERIFY` 图形自检：通过正式控制器热区与射线交互打完三场，核对场景几何、模型包围盒、隧道、回放锁与终局结果 |

- 回放不持有可写 `Robot*`；`Match::resolve` 在核心结算后，用公开的 `getNextMovementPosition`、`getOrientationAt` 从记录起点重放到实际落点并核对终点姿态，只有完全一致才按采样动画，否则只显示落点（`verified == false`）。动画不写回核心。
- 事件来自核心记录文本（命中/落空/补给）与核心前后 HP、弹药读数；核心规则、伤害与裁决全部保留。
- `Field` 只适配当前固定的 4/2/5 布局，布局数量变化时抛异常，避免用不完整画面误导操作。地图、移动策略、记录文本若变更，需要同步更新可视化层（见根 README 已知限制）。
