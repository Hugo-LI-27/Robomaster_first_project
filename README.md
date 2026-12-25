# RoboMaster 战术对抗模拟系统

离线、回合制、三维的 RoboMaster 简化对抗程序，使用 C++17 编写。红蓝双方各有一座基地和三台不同机型，在带坡道、高台、隧道、障碍和补给区的战场上人工下达移动、攻击、攻击基地、补给或跳过指令；双方都结束后由核心一次性结算，直到基地被摧毁、全灭或达到 40 回合上限。

程序提供两种展示方式，共用同一套核心规则：

- **控制台版** `rm_console.exe`：原 `src/main.cpp` 与 `ConsoleUI.cpp` 的交互入口，不依赖 Raylib。
- **Raylib 三维可视化版** `rm_command.exe`：独立的全景三维战术指挥台，含鼠标拾取、三维相机、动画回放、回合战报、小地图、三种原创机器人模型与碰撞盒调试。

> **分工说明**：本人负责核心 C++ 业务逻辑（规则选择、类型与数值设计、`include/` 与 `src/` 的核心实现）；AI 辅助测试与 Raylib 可视化开发（含独立验收用例、工程审查和文档整理）。

## 目录

- [功能概览](#功能概览)
- [三种机器人属性](#三种机器人属性)
- [三维地图](#三维地图)
- [OBB / SAT 碰撞检测](#obb--sat-碰撞检测)
- [同时结算机制与行动规则](#同时结算机制与行动规则)
- [胜负裁决](#胜负裁决)
- [比赛记录](#比赛记录)
- [环境配置](#环境配置)
- [构建与运行](#构建与运行)
- [操作说明](#操作说明)
- [运行截图](#运行截图)
- [目录结构](#目录结构)
- [验收状态](#验收状态)
- [已知限制](#已知限制)

## 功能概览

| 功能 | 说明 |
|---|---|
| 完整离线对局 | 红蓝双方各 1 座基地、3 台机器人（重装 / 步兵 / 哨兵），从初始状态打到终局并由核心裁决。 |
| 三维地图 | 12000 × 8000 mm 平面，`x`、`y` 水平，`z` 向上；包含 2 段坡道、1 块高台、2 条不同净空的隧道、4 个障碍、2 个队伍专属补给区。 |
| 真实三维碰撞 | 车身使用带 yaw / pitch / roll 的 OBB，障碍物转换为轴对齐 OBB，使用 SAT（15 条分离轴）判定；AABB 先做快速排除。 |
| 双方同时结算 | 蓝方先提交、红方后提交，红方结束本方后只调用一次 `Battle::resolveRound()`；移动按 50 mm 同步预测并统一回退，之后依次结算移动、补给、机器人攻击、基地攻击。 |
| 人工交互 | 控制台逐台选择行动；Raylib 版支持鼠标点选、热区按钮、键盘快捷键和实时反馈。 |
| 动画回放与战报 | Raylib 版按核心公开的 `getNextMovementPosition` 采样验证并回放移动；从真实对局记录解析命中、落空、补给、生命变化，显示回合战报。 |
| 持久化记录 | 每局追加写入 `battle_records.txt`：初始状态、每条有效指令、每次结算后的完整状态与最终结果。 |
| 封装 / 继承 / 多态 | `Robot` 基类与 `HeavyRobot`、`InfantryRobot`、`SentryRobot` 派生类通过 `std::unique_ptr<Robot>` 由 `Team` 独占；伤害、移动、射程、尺寸均通过虚函数分派。 |
| 非法输入 / 行动反馈 | 控制台与图形界面都会拒绝非法目标、越界坐标、超距移动、重复行动、弹药不足、条件不满足的补给等并给出反馈，状态不变。 |

## 三种机器人属性

| 机型 | 生命值 | 初始 / 上限弹药 | 单发伤害 | 每回合移动上限 | 射程 | 长 × 宽 × 高（mm） | 可通过隧道 |
|---|---:|---:|---:|---:|---:|---|---|
| Heavy 重装 | 180 | 10 | 40 | 1000 mm | 3 m | 900 × 800 × 700 | 均不可（太高） |
| Infantry 步兵 | 140 | 20 | 20 | 2000 mm | 3 m | 700 × 600 × 600 | 675 mm、625 mm 均可 |
| Sentry 哨兵 | 150 | 24 | 15 | 1000 mm | 5 m | 800 × 800 × 650 | 仅 675 mm 高隧道 |

- 每台机器人具有位置 `Position{x,y,z}`（整数，mm）、当前 / 上限生命、当前 / 上限弹药、行动状态 `Ready / Acted`、三维姿态 `RobotOrientation{yaw,pitch,roll}`（弧度）。
- 机器人位置是**底面中心**，`z` 为该点地面高度；碰撞盒从底面向上取车高。
- 基地当前不具实体碰撞尺寸，是逻辑点：蓝方 `(1000, 4000, 0)`、红方 `(11000, 4000, 0)`，各有 100 HP。
- 上述伤害、射程、移动与尺寸是**本项目自定参数**，仅借鉴真实赛规背景，不等同于官方赛规。

## 三维地图

地图尺寸 `12000 × 8000 mm`，坐标原点在场地一角，`x ∈ [0, 12000]`、`y ∈ [0, 8000]`，`z ≥ 0`。当前地图由 `setupBattlefield(Map&)` 一次构建（`src/BattlefieldSetup.cpp`），控制台与图形版共用。

### 地形（闭区间，含端点）

| 区域 | x 范围（mm） | y 范围（mm） | 高度 / 净空 | 说明 |
|---|---|---|---|---|
| 左坡道（沿 X） | 4000 – 4999 | 3000 – 5000 | 0 → 500 mm | 高度按 x 线性插值取整数毫米，约 26.6°；pitch 由 `atan2(高差, 水平跨度)` 计算 |
| 高台 | 5000 – 7000 | 3000 – 5000 | 500 mm | 平顶 |
| 右坡道（沿 X） | 7001 – 8000 | 3000 – 5000 | 500 → 0 mm | 下坡 |
| 低隧道 | 4500 – 7500 | 5600 – 6800 | 顶高 625 mm | 仅 Infantry（高 600）可进入 |
| 高隧道 | 4500 – 7500 | 1200 – 2400 | 顶高 675 mm | Infantry、Sentry 可进入，Heavy（高 700）被挡在入口外 |

未覆盖地形按地面 0 mm 处理。坡道、高台、隧道均参与真实移动判定：`Terrain::getSurfaceHeight` 求地面高度，`Terrain::getOrientationAt` 求坡面 pitch / roll，`Terrain::canStandAt` 检查底面高度与隧道净空。地形区域两端都包含（闭区间）。

### 障碍与补给区

- **障碍物 4 个**（半开区间，上界不含）：`[3400,3900) × [2600,3000)`、`[8100,8600) × [2600,3000)`、`[3400,3900) × [5000,5400)`、`[8100,8600) × [5000,5400)`，高度均为 `[0, 700)` mm，即 500 × 400 × 700 mm 的立柱。
- **补给区 2 个**（按队伍归属，半开区间）：蓝方 `[1300,2700) × [3400,4600) × [0,100)`；红方 `[9300,10700) × [3400,4600) × [0,100)`。仅自己的机器人位于自己的补给区才可补给。
- 地图边界：车体旋转后的外接 AABB 必须完全位于场地 `x/y` 范围内，未旋转的地形参考盒 `minZ` 不得为负；每个候选步都要通过地图障碍（车体 OBB 与障碍 OBB 的 SAT）、边界与地形参考盒（高度、隧道净空）检查。

### 出生位置

| 队伍 | 基地 | Heavy | Infantry | Sentry |
|---|---|---|---|---|
| 蓝方 | (1000, 4000, 0) | (2000, 2000, 0) | (2000, 4000, 0) | (2000, 6000, 0) |
| 红方 | (11000, 4000, 0) | (10000, 2000, 0) | (10000, 4000, 0) | (10000, 6000, 0) |

红蓝双方初始朝向 yaw / pitch / roll 均为 0。自定义地图大小由 `Map(lengthX, widthY)` 决定；当前地图布局通过 `setupBattlefield` 统一构建。

## OBB / SAT 碰撞检测

- **AABB**（`include/AABB.h`）：轴对齐包围盒，`isAABBOverlap` 要求三个轴都严格重叠（只贴面不算重叠）。用于地图障碍的快速检查、地形参考盒与 OBB 的快速排除。
- **OBB**（`include/OBB.h`）：车身定向包围盒。由 `Robot::getCollisionOBBAt(position, orientation)` 调用 `makeOBB` 生成：旋转矩阵 `Rz(yaw) · Ry(-pitch) · Rx(roll)` 的三列即三个局部轴；几何中心从底面中心沿局部 Z 轴偏移半高；半尺寸为 `(长/2, 宽/2, 高/2)`。
- **SAT 判定** `isOBBOverlap(a, b)`：
  1. 先计算两个 OBB 的外接 AABB，用 `isAABBOverlap` 快速排除；
  2. 计算相对旋转矩阵并检查 15 条分离轴：A 的 3 条局部轴、B 的 3 条局部轴、两两叉乘的 9 条轴；
  3. 任一轴上投影区间分离（`distance > ra + rb`）即不重叠；所有轴都重叠则判定碰撞。投影带 `1e-8` 浮点容差。
- **机器人 vs 地图**：用旋转后的真实车体 OBB 与静态障碍做 SAT（`Map::isObstacle(const OBB&)`）；用旋转车体的外接 AABB 检查场地 `x/y` 越界（`Map::canRobotStandAt(const OBB&, const AABB&)` 中的 `getAABBFromOBB`）；用未旋转的参考 AABB 检查地面高度与隧道净空。`Map::isInside(const OBB&)` 也基于外接 AABB 判断。
- **机器人 vs 机器人**：结算时对预测位置的机器人两两调用 `isOBBOverlap` 检查真实旋转车体，静止机器人（包括已阵亡残骸）同样参与占位。碰撞时移动方整步回退并停止本轮移动，不穿模、不反弹。
- 调试显示：Raylib 版按 `B` 绘制线框——薄荷绿色为实际机器人 OBB，金色为地形参考 AABB，粉色为旋转外接 AABB（另有障碍盒与补给区线框）；线框取自核心当前实值，回放期间可能先于动画到达终点。

## 同时结算机制与行动规则

### 回合流程

1. 回合开始，存活机器人恢复为 `Ready`（`Battle::resolveRound` 在非终局回合结束时重置存活者行动状态并把回合号加一；首回合从 1 开始）。
2. **蓝方规划**：为蓝方每台存活且未行动的机器人提交一次指令。界面内确认前可更换选择或取消。
3. **红方规划**：蓝方结束本方后由红方提交，规则相同。
4. 红方结束本方后，核心 `Battle::resolveRound()` **一次性结算整个回合**；动画回放期间界面锁定输入，不得再次提交或结束本方。
5. 回放完成后：未终局则进入下一回合；已终局则进入结束界面（可重新开始，新局追加记录并保留历史）。

同一台机器人在一回合内只接受一次成功提交（`Ready → Acted`）。提交失败不会消耗行动机会。控制台与 Raylib 版都按“先蓝后红”提交；核心本身不限制调用顺序，界面固定这一流程。

### 各行动规则

| 行动 | 提交条件 | 提交时效果 | 结算时效果 |
|---|---|---|---|
| **移动** | 存活、己方、`Ready`、本回合未提交过其它行动；目标在地图内；目标与当前位置不同；水平直线距离 ≤ 移动上限（Heavy/Sentry 1000 mm，Infantry 2000 mm） | 标记已行动并入队 | 见下方移动结算 |
| **攻击机器人** | 存活、敌方不同队伍、目标存活、非自己、伤害 > 0、`Ready`、本回合未移动、弹药 ≥ 1 | 标记已行动并**立即扣 1 发弹药**，记录攻击者与目标 | 全部移动写回后，按射手与目标**三维中心距**（底心坐标）判定是否 ≤ 射程（3 m / 5 m）；命中则目标扣当前机型伤害，落空不扣血；**不退还弹药** |
| **攻击基地** | 存活、己方、敌方基地未被摧毁、伤害 > 0、`Ready`、弹药 ≥ 1 | 标记已行动并**立即扣 1 发弹药**，记录攻击敌方基地 | 移动写回后，按射手到敌方基地点的三维距离判定射程；命中扣基地 HP，落空不扣血；不退还弹药 |
| **补给** | 存活、己方、当前位置属于己方补给区、且 HP 与弹药**不同时满**；不消耗弹药 | 标记已行动并入队 | 移动写回后、攻击结算前：回复 **+30 HP** 与 **+5 弹药**，各自不超过上限 |
| **跳过** | 存活、`Ready` 的己方机器人 | 只锁定本回合界面选择，不调用 `markActed`，不改核心状态 | 无核心结算；Raylib 记录为 `Skipped (voluntary)` |
| 结束本方时仍未行动 | 该方还有 `Ready` 机器人 | 界面把这些单位记为跳过 | Raylib 记录为 `Skipped (end of side)` |

补充说明：

- **射程在结算时判定**：移动全部完成后才检查射手与目标的实际位置，因此目标可能“走进射程后被命中”，也可能因离开发射范围而落空。射程是三维欧氏距离（含 z 高差），`≤ 射程 × 1000 mm` 视为在范围内；判定点为机器人底面中心与目标底心（基地为基地逻辑点）。
- **已提交的攻击不会因同回合阵亡而取消**：攻击/基地攻击在提交时已扣弹并入队，结算时按队列逐条应用；后结算的已排队伤害仍会生效。两个机器人可以同回合互相击中并同时归零。
- **结算顺序固定**：所有移动 → 补给 → 机器人攻击 → 基地攻击 → 判定终局。所以同一回合的补给先生效，可以抵消随后的一部分伤害；移动结束时单位所在位置决定是否能补给成功（补给要求结算时仍位于己方补给区且存活）。
- **跳过与 UI**：跳过不产生核心订单；Raylib 版由界面锁定该单位，核心行动状态仍为 `Ready`，回合结束重置时不受影响。核心 `Battle` 没有 `submitSkip` 接口。
- **非法行动**：例如非己方、已阵亡、已行动、目标重复、目标越界、原地移动、超出移动距离、弹药不足、不在己方补给区、HP 与弹药已满时补给等，提交返回 `false` 并给出提示；资源与位置不变。

### 移动的逐步结算

1. `Battle::resolveRound` 为所有机器人建立临时 `MoveSimulationState`（当前位置、目标、预测位置、当前/预测姿态、是否有移动订单、是否停止、是否完成）。
2. 每一步按 `getNextMovementPosition(current, target)` 计算：剩余水平距离 ≤ 50 mm 时直接到达目标；否则沿当前到目标的直线方向前进标称 50 mm（两轴分别 `std::lround`）。不会绕路、不寻路。
3. 预测位置按地形求 `z = getSurfaceHeight`，按 `getOrientationAt` 更新 pitch / roll 并**保留当前 yaw**。
4. 对每个预测位置先用旋转车体 OBB 与障碍 SAT 检查、用外接 AABB 检查边界、用未旋转地形参考 AABB 检查地面与隧道净空；不通过则停在上一位置并永久停止本轮移动。
5. 再两两检查机器人之间的 OBB（至少一方在移动才检查该对）；发生重叠则该步所有移动方回退到本步之前的位置并停止。反复检查直到本轮没有新增停止者。
6. 所有步结束后，把移动者的最终位置与姿态写回真实机器人（一次只推进一个 50 mm 步长，循环直到到达或受阻）。
7. 受阻后保留已经走过的位置（“停在最后安全点”），本轮行动仍视为已使用；不会退回起点。

## 胜负裁决

核心在每回合所有伤害结算完成后调用 `Battle::determineBattleResult()`，判定优先级如下（从高到低）：

1. **双方基地都被摧毁** → 平局（`Draw`）。
2. **仅蓝方基地被摧毁** → 红方胜（`RedWin`）。
3. **仅红方基地被摧毁** → 蓝方胜（`BlueWin`）。
4. **双方机器人总剩余生命值都为 0** → 平局。
5. **仅蓝方机器人总生命值为 0**（蓝方全灭）→ 红方胜。
6. **仅红方机器人总生命值为 0**（红方全灭）→ 蓝方胜。
7. **到达回合上限（默认 40 回合）且以上都未发生**：
   - 先比较双方基地当前 HP，较高者胜；
   - 基地 HP 相同，再比较双方所有机器人当前 HP 之和，较高者胜；
   - 仍相同 → 平局。
8. 否则对局继续（`Inprogress`）。

即优先级为：**基地摧毁 > 机器人全灭 > 回合上限比较（基地 HP → 机器人总 HP → 平局）**。基地摧毁和全灭在同回合触发时以基地结果为准；双方同回合基地归零直接平局。终局后不再重置行动状态、不再增加回合号，后续提交被拒绝，记录追加 `Battle Result: ...`。

界面结果文本与核心一致：`Blue Team wins!`、`Red Team wins!`、`Draw!`；未结束时为 `Battle is still in progress!`。

## 比赛记录

- 控制台版 `rm_console.exe` 在**当前工作目录**以追加方式写 `battle_records.txt`；Raylib 正式版 `rm_command.exe` 默认也在启动时的工作目录写 `battle_records.txt`（`visualization/build.ps1 Run` 默认工作目录为 `D:\DSH\DSH_MOREN\RM-Command`，可通过 `-OutDir` 指定）。已有文件不会被覆盖，每局依次追加。
- 写入接口：核心 `Battle::enableRecord(std::ostream&)`；双方与 GUI 均使用同一核心记录器。`--demo` 写 `demo_records.txt`，`--verify` 写 `verification_records.txt`；记录文件无法打开时程序返回 1。
- 记录内容：
  - 开头：`———— Battle Begin ————`、`Map: 12000 x 8000 mm`、`Round limit: 40`、`Initial State | Round: 1` 以及双方基地 HP/位置、每台机器人 HP/弹药/位置/`Yaw`/`Pitch`/`Roll`。
  - 有效行动：`Round: N<标签> ...`，标签形如 `Blue#1 Heavy`。例如 `Move to (x, y)`、`Attack <目标>`、`Attack enemy base`、`Supply`。注意核心原格式中回合数字与标签之间没有空格（如 `Round: 1Blue#1 Heavy Move to (2000, 2000)`），这是核心的既有输出。
  - 关键状态变化：结算后的 `Moved to (x, y, z)`、`Supplied, HP: ..., Ammo: ...`、`Hit ...`、`Missed ...`、`Hit enemy base`、`Missed enemy base`；每回合结束的 `Round End | Round: N` 完整状态快照。
  - 终局：`Battle Result: Blue Team wins!` / `Red Team wins!` / `Draw!`。
- **Raylib 版补充记录**（本轮修复，核心未改动）：核心没有公开的跳过 / 取消记录接口，因此可视化层复用 `Battle::enableRecord` 打开的同一记录流，按核心的 `Round: N<标签> <事件>` 行格式补记界面行为：
  - 主动跳过：`Round: N<标签> Skipped (voluntary)`；
  - 结束本方时余下就绪单位自动跳过：`Round: N<标签> Skipped (end of side)`；
  - 窗口关闭 / 退出时若核心**尚未判出结果**，追加一次 `———— Battle Cancelled | Round: N | Phase: Blue planning`（或 `Red planning`、`Replay`）`————`；规划阶段 N 为当前回合，回放阶段 N 为正在回放的回合。已完赛或重复退出不写取消标记。
- Raylib 版回放解析核心记录中的命中、落空、补给行驱动特效与战报；若记录格式改变，无法识别的行会提示“事件未识别，请核对对局记录”，不会编造事件。
- 记录是逐局追加的文本日志；程序不读取旧记录继续对局，也不支持中途存档恢复。控制台在输入 EOF 中断时只打印 `Input ended. Battle cancelled!` 并退出，不写取消标记（见[已知限制](#已知限制)）。

## 环境配置

在 Windows 10/11（x64）上验证。独立验收环境（2026-12-24）：

| 组件 | 验证版本 / 位置 |
|---|---|
| 编译器 | MSYS2 UCRT64 GCC 16.2.0（`C:\msys64\ucrt64\bin\g++.exe`），C++17 |
| 构建工具 | CMake 4.5.0、Ninja、PowerShell |
| 图形库 | Raylib 6.2（MSYS2 UCRT64 包，CMake `find_package(raylib)`） |
| 图形环境 | OpenGL 3.3 兼容显卡（验证机：Intel Iris Xe），支持可调整大小窗口 |
| 字体 | 中文优先读取 `C:\Windows\Fonts\Dengb.ttf`（等线粗体），缺失时尝试 `simhei.ttf`、`msyh.ttc`；数字优先 `bahnschrift.ttf`。中文界面需要至少一种可用中文字体 |
| 运行时 | 手动运行 exe 时把 `C:\msys64\ucrt64\bin` 加入当前进程 `PATH`，以便加载同套运行库 |

安装工具链（MSYS2 UCRT64 终端示例）：

```powershell
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-raylib
```

控制台版只需要 C++17 编译器与 CMake；`Core` 构建不链接 Raylib。Raylib 版的模型、着色器、字体图集都在运行时由程序加载/生成，不需要额外下载资产。仓库已包含 `visualization/assets/metal.vs`、`metal.fs` 与全部模型源码；`glyphs.txt` 由 CMake 在构建目录生成。

## 构建与运行

所有命令在仓库根 `E:\Robomaster_first_project\project` 执行。`visualization/build.ps1` 是统一入口，可选参数末尾的动作：`Build`（默认，仅构建正式图形版）、`Run`（构建并运行）、`Core`（构建控制台版及全部核心测试并运行，不构建图形版）、`Check`（构建图形版、控制台版和全部测试并运行）。

脚本参数：`-BuildDir`（构建目录，默认 `D:\DSH_DATA\temp\rm-visual-1223`）、`-OutDir`（图形版工作目录，默认 `D:\DSH\DSH_MOREN\RM-Command`）、`-Toolchain`（默认 `C:\msys64\ucrt64`）。下面的示例改用仓库内被 `.gitignore` 忽略的 `build\` 子目录，避免覆盖默认位置。

### 控制台版（不依赖 Raylib）

```powershell
Set-Location E:\Robomaster_first_project\project
.\visualization\build.ps1 Core -BuildDir build\console -OutDir build\console\run
```

`Core` 会配置并构建 `build\console\core\rm_console.exe` 与 46 项核心测试，然后运行全部测试。之后手动运行控制台版：

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
New-Item -ItemType Directory -Force -Path build\console\run | Out-Null
Set-Location build\console\run
..\core\rm_console.exe
```

对局记录写入当前目录的 `battle_records.txt`。

### Raylib 三维版

```powershell
Set-Location E:\Robomaster_first_project\project
# 仅构建
.\visualization\build.ps1 Build -BuildDir build\raylib -OutDir build\raylib\run
# 构建并直接启动（记录与 F12 截图保存在 -OutDir）
.\visualization\build.ps1 Run -BuildDir build\raylib -OutDir build\raylib\run
```

只构建后可手动启动：

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
Set-Location build\raylib\run
..\rm_command.exe
```

- 直接双击源码目录的 `visualization\Start.cmd` 会调用 `build.ps1 Run`（默认输出到 D 盘目录）；分发目录中若没有 `build.ps1`，`Start.cmd` 会使用已安装的 UCRT64 运行库直接启动同目录的 `rm_command.exe`。
- 正式版为 Windows 图形子系统；`rm_command.exe --demo` 打开可见窗口运行 180 帧后自动退出，用于短时冒烟测试，记录写入工作目录的 `demo_records.txt`。
- `--verify` 是 `Check` 构建启用的隐藏窗口自检，运行三场完整对局并生成截图与 `verification_records.txt`，需要图形环境。

### 完整检查（可选，耗时较长）

```powershell
.\visualization\build.ps1 Check -BuildDir build\check -OutDir build\check\run
```

构建图形版（带 `RM_VERIFY`）、控制台版和全部测试，执行 CTest：46 项核心测试 + 1 项 `graphical_match`（图形版真实 Raylib 隐藏窗口跑完三场并校验回放与渲染）。独立验收另编译运行了 `tests/raylib/visual_acceptance_test.cpp` 与 `tests/raylib/presented_frame_test.cpp`，两者未加入根 `CMakeLists.txt`，按验收报告单独编译；完整验收结果见 [docs/PROGRESS.md](docs/PROGRESS.md)。

## 操作说明

### Raylib 三维版

蓝方先选机并提交，点击“结束本方”后交给红方；红方结束后由 `Battle::resolveRound()` 一次性结算。回放期间不能再提交或结束；每轮一台车只接受一次确认，确认前可以取消或更换目标。双方共用同一屏幕。

| 操作 | 功能 |
|---|---|
| 左键点己方模型、编号、名册，或 `Tab` | 选机或轮换到下一台可行动单位 |
| 左键点地面 | 选择移动目标，默认吸附至 50 mm 网格；按住 `Shift` 取消吸附 |
| 左键点敌方车、编号、名册或基地 | 选择攻击目标；基地也可用专门的“攻基地”行动按钮锁定 |
| `1` `2` `3` `4` `5` | 移动、攻击、攻击基地、补给、跳过 |
| `Enter` / `Esc` | 确认指令 / 取消当前选择、取消结束确认或关闭战报 |
| `空格` 或“结束本方” | 尚有就绪单位时需再按一次，余下单位自动跳过 |
| 右键拖动 / 滚轮 / 中键拖动或 `W` `A` `S` `D` | 旋转 / 缩放 / 平移相机 |
| `F` / `R` / `T` / `B` | 聚焦当前单位 / 复位相机 / 切换隧道顶盖显示 / 切换碰撞调试线框 |
| `L` 或点击战报 | 展开最近一回合的完整事件，点击或 `Esc` 关闭 |
| `F12` | 保存当前画面到工作目录（当前 Raylib 默认截图也可能同时保存一张，见已知限制） |
| 终局时 `Enter` 或“重新开始” | 开始新的一局，保留历史记录 |

界面说明：移动半径用青色实线圆表示，攻击射程用琥珀色虚线投影表示；它们只是距离提示，静态站位用 `Map::canRobotStandAt` 查询但**不保证路径可达**，也不预测其他车动作。攻击在提交成功时即扣弹，移动结束后才判定命中。顶部显示双方基地 HP 与回合数；两侧显示三型单位 HP / 弹药 / 状态；小地图显示场地布局与单位位置。

### 控制台版

按蓝方、红方顺序逐台提示仍可行动的机器人，菜单固定为：

```text
0. Skip
1. Move
2. Attack robot
3. Attack base
4. Supply
```

- 选择 `1` 后输入目标 `X`、`Y`（mm 绝对坐标，z 由地形自动计算）；`2` 后显示敌方阵容并输入 `1..3` 的目标编号；`3`、`4` 直接提交对基地攻击或补给。
- 非法输入（非整数、编号越界）会提示并重新输入；非法行动由 `Battle` 返回原因并重新选择；成功提交后进入下一台。
- 输入流结束（EOF / Ctrl+Z）会结束程序并返回 0。核心控制台入口不写取消标记。

## 运行截图

以下均为**已有真实运行画面**，来自 2026-12-24 独立验收（先于 2026-12-25 的记录补丁，界面绘制未改变）。其中 `start.png`、`debug-roof.png`、`report.png` 是最终前台复核时对可见窗口的桌面截取（1280 × 720），其余 4 张是图形版 `--verify` 自检生成并保存在验收报告目录中的程序内截图（1920 × 1080）。

| 初始全景 | 聚焦步兵与碰撞调试线框 |
|---|---|
| ![初始全景](docs/screenshots/start.png) | ![聚焦与碰撞盒](docs/screenshots/debug-roof.png) |

| 坡道处的车体 OBB / 地形参考盒 / 旋转外接 AABB | 步兵通过 625 mm 低隧道（顶盖显示） |
|---|---|
| ![坡道碰撞调试](docs/screenshots/ramp-debug.png) | ![隧道](docs/screenshots/tunnel-roof.png) |

| 回合战报（命中与扣血） | 终局裁决（蓝方摧毁红方基地） |
|---|---|
| ![回合战报](docs/screenshots/events.png) | ![蓝方获胜](docs/screenshots/victory.png) |

| 落空结算后的战报 |
|---|
| ![落空战报](docs/screenshots/report.png) |

说明：验收报告位于本机 `D:\DSH_DATA\temp\rm-ray-accept-1224-172341\final-acceptance.log`（不随仓库分发）。截图证明的是当时可见窗口/帧缓冲的真实绘制；其中 `debug-roof.png` 为 `final-desktop/screen-debug-roof.png`，`start.png` 为 `final-desktop/screen-start.png`，`report.png` 为 `final-desktop/screen-report.png`，其余来自该目录 `combined/`。

## 目录结构

```text
project/
├── README.md                本文件
├── include/                 核心头文件（几何、地形、机器人、队伍、基地、Battle、控制台接口）
├── src/                     核心实现与非图形控制台入口
├── tests/                   46 项核心 C++ 断言测试（各自独立 main）
│   └── raylib/              2 项独立图形验收程序（单独编译，不进入核心测试集）
├── visualization/           Raylib 三维可视化源码、原创模型/着色器、构建脚本
├── docs/                    架构、交接、需求、进度、决策、赛规参考与运行截图
├── tools/                   文档导出器与独立环境检查工程
├── environment/             早期工具链预设与工作区配置（历史配置）
├── build/                   本地构建输出（已忽略，不提交）
├── .gitignore
└── AGENTS.md                项目协作规范
```

核心分层：`Robot` 及其派生类 → `Team`（`unique_ptr<Robot>` + `Base`）→ `Battle`（借用两队与 `Map`）→ `ConsoleUI` / `visualization::Match`。Raylib 层只读取核心公开查询与记录流，不复制核心规则。

## 验收状态

- **2026-12-24 最终独立验收**（对照基准提交 `824eb31`）：结论为“核心回归、能运行的图形交互、三维几何和完整对局结算通过”。去重后 **49/49** 通过：46 项核心回归 + 1 项图形自检 `graphical_match`（与核心子集有重叠，不重复计数）+ 2 项独立图形程序 `visual_acceptance_test`、`presented_frame_test`。另外完成前台可见窗口逐像素对照（6 个场景各 3600 个采样点全部落在前台窗口内且画面一致）、控制台/图形多局逐回合对齐 91 个回合结束状态与 62 条指令及结算事件。完整证据、命令与原始日志位置见 [docs/PROGRESS.md](docs/PROGRESS.md)。
- **2026-12-25 本次交付的定向验证**（仅覆盖本次修改，不重复全量审计）：正式版 `Build` 成功且无警告；记录行为定向测试通过（主动跳过、结束本方自动跳过、蓝/红规划及回放阶段取消、完赛不写取消）；独立 `visual_acceptance_test` 7 组全部通过；`graphical_match` 1/1 通过；`rm_command.exe --demo` 退出码 0 且 `demo_records.txt` 末尾正确出现 `———— Battle Cancelled | Round: 1 | Phase: Blue planning ————`。详见进度文档。
- 独立验收曾列出的交付阻碍（仓库未纳入可视化源码与资源、文档落后）已在本轮处理；**GitHub 推送与群内发送链接仍由作者本人完成**，未代做。

## 已知限制

1. **控制台版 EOF 中断不写取消标记**：`src/main.cpp` 在输入结束时打印 `Input ended. Battle cancelled!` 并退出，记录文件没有取消标记。该修复需要改核心入口，超出本轮授权，未修改；Raylib 版已补上。源码注释中的 `ConsoleUI`/`Battle` 也仍无 `submitSkip`。
2. **Raylib `F12` 可能保存两张相同截图**：自定义 F12 捕获与 Raylib 默认截图都会触发，文件内容逐字节相同。属于非阻断项，未在最终交付中改动。
3. **记录解析依赖核心文本格式**：`visualization/Match.cpp::readEvents` 精确匹配核心的 `Round: N` 行与 `Hit/Missed/Supplied` 文本；若改核心记录格式，需要同步修改解析并重跑命中/落空/补给测试。
4. **地图可视化只适配当前固定布局**：`Map`/`Terrain` 没有公开集合遍历接口，`visualization/Field.cpp` 通过公开查询在 100 mm 网格上重建 4 个障碍、2 个补给区、5 片地形，若数量或形状变化会显式报错。极窄、悬空、重叠或非矩形区域需要核心提供只读读取接口。
5. **物理模型简化**：刚性底盘单点接地近似；不支持任意 yaw 贴坡、多点接地、连续碰撞检测（CCD）或悬挂模拟。回放仅在核心相邻采样点之间插值，不改变核心位置/姿态；若核心算法变化导致采样无法复现真实落点，只显示落点并标注 `仅显示落点`。
6. **尚无中途存档/读档、联机、AI 对手或音效**：双人共用一台机器本地轮流下令；`Robot::attack/tryMove/moveTo` 等底层方法保留给教学与测试，实际对局只走 `Battle::submit*` 与结算流程，直接调用底层方法可绕过回合规则。
7. **验证边界**：未进行长时间压力测试；60 FPS 仅来自本机 Intel Iris Xe 上 180 帧短时实测。图形界面自动化使用注入的控制器/自动化事件，除前台截图对照外不等同于物理键鼠人工操作。
8. **记录文件打开失败提示**：图形版在窗口创建前只向 `stderr` 报告 `Cannot append match record` 并返回 1，桌面双击时无可见错误对话框。

更完整的验收结论与剩余交付事项见 [docs/HANDOVER.md](docs/HANDOVER.md)、[docs/PROGRESS.md](docs/PROGRESS.md) 与 [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md)。
