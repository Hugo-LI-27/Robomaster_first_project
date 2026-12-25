# 测试与验收

以下为已执行的历史验收结果，不代表文档修改后重新运行了测试。

## 2026-12-24 独立验收

Windows x64、MSYS2 UCRT64 GCC 16.2.0、Raylib 6.2、Intel Iris Xe / OpenGL 3.3。使用 `-Wall -Wextra -Wpedantic`，保留断言。

| 测试范围 | 结果 |
|---|---|
| 控制台核心回归（`tests/*.cpp`） | 46/46 通过 |
| 图形自检 `graphical_match` | 1/1 通过 |
| 独立图形验收 `visual_acceptance_test.cpp` | 7/7 组通过 |
| 前台呈现 `presented_frame_test.cpp` | 通过 |
| 完整控制台 / 图形比赛 | 4 场 / 3 场通过 |
| 编译警告 | 0 |

按独立测试入口去重共 **49/49**，其中两项独立图形程序各计一个入口。图形 `Check` 中的核心测试与 `Core` 重合，不重复计数。

重点验证：地图边界与地形高度、OBB 角点及姿态、隧道净空、同时移动与连锁碰撞、攻击与补给规则、基地摧毁及全灭、终局平局、控制台非法输入、窗口实际呈现及两版本的结算一致性。核对了 91 个回合结束状态和 62 条指令及结算事件；仓库中的[运行截图](screenshots/)来自该次验收。

## 2026-12-25 定向复测

图形层补充主动/自动跳过和未结束比赛的取消日志后，正式版构建无警告，独立图形验收 7/7 组、`graphical_match` 1/1 及记录行为专项测试均通过。本次没有重新执行 46 项核心回归及 `presented_frame_test`；核心与既有测试未修改。

## 本地复现

在仓库根目录使用 PowerShell：

```powershell
# 仅核心测试
.\visualization\build.ps1 Core -BuildDir build\console -OutDir build\console\run
# 核心测试 + 图形自检
.\visualization\build.ps1 Check -BuildDir build\check -OutDir build\check\run
```

两项 `tests/raylib/` 独立程序未纳入 CTest，验收时另行编译并运行。当前未进行长期压力测试，记录格式及固定地图布局等已知限制见[项目主页](../README.md#已知限制)。
