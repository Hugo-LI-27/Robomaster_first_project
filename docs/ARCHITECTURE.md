# 系统架构

项目将战斗规则与用户界面分离。控制台和 Raylib 前端共用同一个 `rm_core`，核心只依赖 C++17 标准库。

## 对象关系

```mermaid
classDiagram
    Robot <|-- HeavyRobot
    Robot <|-- InfantryRobot
    Robot <|-- SentryRobot
    Team "1" *-- "0..*" Robot
    Team *-- Base
    Battle --> Team
    Battle --> Map
    Map *-- Terrain
    Map *-- SupplyZone
    Map *-- AABB
    Robot ..> OBB
    Robot *-- Position
    Robot *-- RobotOrientation
```

| 模块 | 职责 |
|---|---|
| `Robot` / 三种派生类 | 封装 HP、弹药、位置、姿态和行动状态；通过虚函数提供机型属性 |
| `Team` / `Base` | 队伍管理与基地生命值 |
| `Map` / `Terrain` | 地图边界、障碍、坡面高度、隧道净空与补给区 |
| `AABB.h` / `OBB.h` | 几何包围盒与碰撞检测 |
| `Battle` / `MovementStep` | 指令校验、同步移动、资源结算、胜负判定与日志 |
| `ConsoleUI` / `visualization` | 输入、状态展示、三维渲染与回放 |

`Team` 通过 `std::vector<std::unique_ptr<Robot>>` 独占派生对象，按引用访问以避免对象切片。基类具有虚析构函数。Battle 借用两支队伍与地图，订单中的机器人指针不拥有对象，因此队伍和地图的生命周期必须覆盖 Battle。

## 三维几何

核心坐标为整数毫米，机器人位置表示底面中心，姿态为弧度。地形使用线性插值计算坡面高度，以 `atan2` 计算俯仰或横滚；移动过程中保留 yaw。

- **AABB**：轴对齐包围盒，三个轴必须严格重叠才算相交；用于快速排除。
- **OBB**：随姿态旋转的车体包围盒。采用旋转矩阵 `Rz(yaw) · Ry(-pitch) · Rx(roll)`，中心由底心沿局部 Z 轴向上移动半个车高。
- **SAT**：检查两个 OBB 的 6 条局部轴及 9 条叉乘轴；任一有效轴上投影分离即不碰撞。计算使用浮点容差。
- **联合通行判定**：旋转外接 AABB 检查水平地图边界，车体 OBB 对障碍做 SAT，未旋转的参考 AABB 检查地面高度和隧道净空。这样可避免把坡脚处倾斜盒的负 minZ 误判为不能站立。

## 一回合如何结算

```mermaid
flowchart TD
    A[蓝方提交指令] --> B[红方提交指令]
    B --> C[Battle resolveRound]
    C --> D[所有单位同步移动]
    D --> E[补给]
    E --> F[机器人攻击]
    F --> G[基地攻击]
    G --> H[裁决并记录状态]
    H --> I{比赛结束}
    I -->|否| J[重置存活单位并进入下一回合]
    I -->|是| K[显示最终结果]
```

移动每一步先计算全部单位的候选位置和姿态，检查地图约束，再检查单位间 OBB。如果发生重叠，移动方回退至该步前的位置并停止；重复检查直到没有新增停止者，处理连锁回退冲突。全部采样结束之后才写回最终位置与姿态。详见 `Battle::resolveRound`。

正式对局只走 `Battle::submit*` 与 `resolveRound`。底层 `Robot::tryMove` 保留独立的整次成功或失败语义，不用于正式回合。

## 三维前端

`Match` 持有地图、两队与 Battle，管理蓝方规划、红方规划、回放与终局状态。坐标转换为 Raylib 的 `(x, z, -y) / 1000`。

`Field` 重建当前地图布局并处理拾取，`SceneRenderer` 与 `RobotRenderer` 绘制场景，`BattleHUD` 展示数据，`CameraController` / `InputController` 处理交互。

`EffectsRenderer` 只做表现层动画。回放通过核心采样函数复核实际落点，无法匹配时只显示落点；命中与补给事件来自真实核心日志。动画不写回战斗数据。固定地图布局与日志解析耦合是当前版本的限制。

- [完整比赛规则](RULES.md)
- [测试与验收](TESTING.md)
