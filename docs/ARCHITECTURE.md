# 当前架构与一回合的数据流

以 2026-12-16 工作树为准。下图描述现有类型与运行中的测试。`src/main.cpp:21` 沿用旧构造函数，尚不能把它当作可执行入口。基地、交互输入、补给指令和对局记录没有对应实现。

## 对象关系与生命周期

```mermaid
classDiagram
    Robot <|-- HeavyRobot
    Robot <|-- InfantryRobot
    Robot <|-- SentryRobot
    Team "1" *-- "0..*" Robot : unique_ptr
    Battle --> "2" Team : borrows
    Battle --> "1" Map : borrows
    Battle *-- "0..*" MoveOrder : waitingMoves
    Battle *-- "0..*" AttackOrder : waitingAttacks
    MoveOrder --> Robot : robot
    AttackOrder --> Robot : attacker and target
    Map *-- Terrain
    Terrain *-- "0..*" TerrainRegion
    Map *-- "0..*" AABB : obstacles
    Map *-- "0..*" Position : supplyZones
    Robot *-- Position
    Robot *-- RobotOrientation
    Robot ..> AABB : builds
    Robot ..> OBB : builds
    OBB ..> AABB : enclosing box
```

- `Team` 通过 `std::vector<std::unique_ptr<Robot>>` 独占机器人。`addRobot` 忽略空指针并转移所有权。`getRobot` 有可写和 const 引用版本，用 `at` 检查索引，越界会抛 `std::out_of_range`。`Robot` 可直接实例化，析构为虚函数。
- `Battle(Team& blue, Team& red, Map& map)` 借用对象，初始第 1 回合、未结束。调用者必须保证三个对象活得更久。订单存 `Robot*`，不拥有对象。vector 扩容会移动智能指针，堆上的 Robot 地址保持不变。若将来移除机器人，应先处理尚未结算的指针。
- `MoveOrder` 存对象和目标，`AttackOrder` 存攻击者、目标和传入的伤害。`MoveSimulationState` 是 `resolveRound` 内临时向量的元素，含当前、目标、预测位置，当前和预测姿态，以及 `hasMoveOrder/stopped/finished`。停止表示本次不能再前进，到达表示已走完目标路径。
- `Map` 按值持有 `Terrain`、障碍盒和补给点。`getTerrain` 提供可变和只读引用。`addObstacle` 验证尺寸、范围、重叠、补给点冲突，`addSupplyZone` 检查范围、重复、障碍。`isSupplyZone` 要求 x、y、z 完全相同。

## Robot 的状态与多态

以下来自 `src/Robot.cpp:204–230`、三个派生类的构造函数和覆写方法。碰撞尺寸由 `robot_collision_box_test` 核对。移动上限按 `getMoveRange() × 1000 mm` 计算。射程只列 getter 原值，尚无生效单位。

| 类 | HP / Ammo 初值 | 伤害 getter | 移动上限 mm | 射程 getter | 长 × 宽 × 高 mm |
|---|---|---:|---:|---:|---|
| Robot | 构造传入 | 20 | 1000 | 1 | 600 × 600 × 500 |
| HeavyRobot | 180 / 10 | 40 | 1000 | 3 | 900 × 800 × 700 |
| InfantryRobot | 140 / 20 | 20 | 2000 | 3 | 700 × 600 × 600 |
| SentryRobot | 150 / 24 | 15 | 1000 | 5 | 800 × 800 × 650 |

`markActed` 只让存活且 Ready 的机器人进入 Acted。`resetActionState` 只重置存活者。`takeDamage` 将 HP 下限截至 0，`heal` 允许从 0 恢复、一般正值加到上限为止。`consumeAmmo` 拒绝非正数量和余额不足。构造函数直接采用传入的上限值。`moveTo`、`setOrientation` 和状态重置不检查对战规则，界面若直接调用会绕过提交流程。

## 统一结算的实际顺序

```mermaid
flowchart TD
    C["双方多次调用提交接口"] --> M["submitMove 验证并标记 Acted"]
    C --> A["submitAttack 验证并标记 Acted"]
    M --> Q["waitingMoves"]
    A --> B{"扣 1 弹成功"}
    B -->|否| X["恢复 Ready 并拒绝"]
    B -->|是| T["waitingAttacks"]
    Q --> S["resolveRound 建立全员临时状态并取走移动订单"]
    S --> N["预测下一步 XY 和地面 z，沿用原姿态"]
    N --> L["地图 AABB 通行检查，失败则停"]
    L --> P["逐对 OBB 检查，统一撤销碰撞步"]
    P --> U["推进其余机器人的临时位置"]
    U --> H{"仍有移动未结束"}
    H -->|是| N
    H -->|否| W["写回移动者位置和当前姿态"]
    W --> D["遍历待结算攻击并扣 HP，清空队列"]
    T --> D
    D --> E{"任一队无存活者"}
    E -->|是| F["标记结束并返回"]
    E -->|否| R["重置存活者行动状态，回合加一"]
```

图中队列是数据依赖。双方通过同一接口依次提交，由调用方显式触发结算，不要求每台都有订单，也没有线程同步机制。已结束时提交被拒，`resolveRound` 直接返回。

1. **提交移动**。`src/Battle.cpp:15–79` 检查存活、归属、Ready、重复订单、目标中心 XY、非零位移和水平欧氏距离。目标 z 不参与距离，完整车身与路径留到结算。成功即占用行动，即使后来受阻。
2. **提交攻击**。`81–145` 拒绝自身、死亡、非正伤害、非对手或已行动。成功时扣 1 弹并入队。没有距离校验，未按派生类锁定伤害。`src/Robot.cpp:170–202` 的 `attack` 立即扣弹扣血，不检查阵营，同样未校验距离或限制正伤害来源。
3. **预测移动**。`147–219` 先蓝后红收集全员，含静止者和零血量者，匹配订单并清空移动队列。每步按剩余方向取标称 50 mm，两轴分别 `lround`，末步直接到目标。地面 z 随位置更新。`nextOrientation` 从当前姿态复制，仅再次赋 yaw，没有按新位置调用 `getOrientationAt`。
4. **筛选与写回**。`220–289` 先用未旋转的 `getCollisionBoxAt` 做地图检查。再遍历至少一方在移动的对象对，按预测位置与姿态生成 OBB，先标记再统一停止碰撞的移动者。失败时恢复本步位置和姿态。成功分支只推进 `currentPosition`，没有令 `currentOrientation` 跟随新坡度。最后 `moveTo` 和 `setOrientation` 写回。回退后未对其他对象重新检查，多车紧跟需要回归。
5. **伤害与终局**。`291–325、337–366` 逐条向目标应用已提交伤害，未复查攻击者存活或距离。先被扣至零的攻击者仍能贡献已排队的伤害。任一队无人存活即结束，跳过重置和加一。双方全灭返回 Draw，单边存活返回对应胜方。无基地判定和回合上限。

## 两条移动入口的边界

| 检查点 | `Battle::submitMove → resolveRound` | `Robot::tryMove`（`src/Robot.cpp:106–168`） |
|---|---|---|
| 路径 | 全员按剩余距离逐步推进，检查机器人对 | 单机从起点均分为 `max(2, ceil(distance/50))` 段，不检查他机 |
| 地图 | `Battle.cpp:229–230`，预测位置的 AABB | `Robot.cpp:153–155`，采样位置的 AABB |
| 受阻 | 保留前进到的最后安全点，本轮行动已用 | 整次返回 false，位置、行动状态不变 |
| 姿态 | 用旧姿态做预测与写回 | 完成后 `updateOrientation` 取地形角并保留 yaw |

两个入口均未调用 `Map::canRobotStandAt(OBB,AABB)`。该重载尚不存在。共用地图判据不自动统一路径分段、受阻语义或行动消耗。

## 三维几何与地形

- `include/Position.h` 是三个初值 0 的 int。x、y 在水平面，z 向上，单位 mm。`RobotOrientation.h` 为 double 的 yaw、pitch、roll，单位弧度。水平车体的 AABB 从底面中心按长宽各取一半，z 从地面到地面加车高。
- `include/AABB.h:14–19` 要求三个轴都有严格正重叠。仅贴面不相交。点障碍检测包含端点。`include/OBB.h:21–53` 按 `Rz(yaw) · Ry(-pitch) · Rx(roll)` 生成三条局部轴，几何中心沿局部 Z 偏移半高。外接 AABB 下取整最小值、上取整最大值。
- `isOBBOverlap` 先用外接 AABB 排除，再按 SAT 检查双方各 3 个轴与 9 个叉积轴。绝对旋转矩阵加 `1e-8`，任一分离轴即可排除。近接触时需区分轴对齐筛选与旋转投影的容差。历史修正的 B 轴列索引与叉积半径在 `OBB.h:110–129` 可见。
- `Map.cpp:39–102` 的 OBB 边界实际委托 `isInside(AABB)`，除 XY 还要求合法盒和 `minZ >= 0`。倾斜车体在坡脚可能被误拒。`isObstacle(OBB)` 通过 `makeObstacleOBB` 将静态 AABB 转为轴对齐 OBB 后做 SAT。`165–185` 的两个通行入口各自组合边界、障碍和地形。
- `Terrain.cpp:5–64` 管理不相交的 XY 区域，共边也拒绝。未覆盖处高 0。Ground、Highland、Tunnel 取 `startHeight`，Ramp 沿 X 或 Y 整数插值。`66–112` 检查底面中心落地和隧道净空，AABB 还查整个 XY 投影。底心 x 使用 minX。`114–135` 由 `atan2(高差, 水平距离)` 得到 X 坡 pitch、Y 坡 roll。未求任意 yaw 下的坡面姿态、完整接地点或连续碰撞。

## 后续可视化可直接读取什么

`Team::getRobotCount/getRobot`、`Robot::getPosition/getOrientation/getCollisionOBB`、HP 与弹药 getter、`Battle` 的回合与结果查询可供显示。`Map` 有尺寸和点查询，未公开完整障碍、区域和地形集合的只读遍历。没有场景、摄像机、模型、动画轨迹或渲染适配层。`tools/environment/raylib_check.cpp` 仅演示立方体。毫米到显示单位、坐标轴转换及结算事件的暴露方式留待后续讨论。
