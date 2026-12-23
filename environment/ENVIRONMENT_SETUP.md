# RoboMaster 开发环境使用说明

第一阶段已验证 C++17 编译、运行和 Raylib 3D 绘制。本次只配置环境，`src`、`include`、`tests` 仍为空，没有模拟器业务代码。

当前统一使用已经安装的 `C:\msys64\ucrt64`：GCC 16.2.0、CMake 4.5.0、Ninja 1.13.2、Raylib 6.2。旧的 `D:\下载\mingw64` 保留，不参与本项目的 CMake 构建。

使用同一套 UCRT64 编译器和库，可以避免旧 MinGW 与 UCRT64 库混用；环境差异见 [MSYS2 官方说明](https://www.msys2.org/docs/environments/)，Ninja 的选用见 [MSYS2 CMake 文档](https://www.msys2.org/docs/cmake/)。

## 在 VS Code 中使用

1. 用 VS Code 打开 `E:\Robomaster_first_project\project\RoboMaster.code-workspace`，也可以直接打开 `E:\Robomaster_first_project\project` 文件夹。
2. 如果 CMake Tools 提示选择配置预设，选择 `ucrt64-debug`。
3. 按 `Ctrl+Shift+B`，运行默认任务 `Environment: build (UCRT64)`。
4. 在“终端 → 运行任务”中选择 `Environment: check C++ and Raylib`，完成配置、编译和两项自动检查。
5. 选择 `Environment: run Raylib window` 打开 3D 测试窗口，按 Esc 或关闭窗口退出。

如果打开的是上层 `E:\Robomaster_first_project` 文件夹，对应任务名称为 `RoboMaster: Build`、`RoboMaster: Check C++`、`RoboMaster: Run 3D Check`。这些任务使用同一个脚本；`Check C++` 实际也执行 Raylib 检查。保留的旧“生成活动文件”任务仍指向旧 MinGW，不是本项目的默认构建任务。

项目级设置已明确指定 `C:\msys64\ucrt64\bin\g++.exe`，并由 CMake Tools 提供代码提示配置。原有 VS Code 用户设置中误指向 JSON 的编译器路径没有修改，在上述两个工作区内由正确配置覆盖。其他文件夹仍可能继承那个用户级错误设置。

## 在 PowerShell 中使用

以下命令可以从任意目录执行。`-ExecutionPolicy Bypass` 只作用于本次子进程，不修改系统或用户的执行策略。

完整检查：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "E:\Robomaster_first_project\project\tools\environment.ps1" -Action Check
```

打开 Raylib 测试窗口：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "E:\Robomaster_first_project\project\tools\environment.ps1" -Action Run
```

运行约三秒后自动关闭窗口，用于快速复核：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "E:\Robomaster_first_project\project\tools\environment.ps1" -Action Run -AutoClose
```

只检查 C++，不查找或链接 Raylib：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "E:\Robomaster_first_project\project\tools\environment.ps1" -Action Check -Preset ucrt64-console
```

脚本也接受 `Configure`、`Build`；`Window` 是 `Run` 的兼容别名。非零退出码代表配置、编译或运行失败。

系统和用户的 PATH 均未修改。脚本仅临时设置本进程 PATH，并在结束时恢复；新开的项目 VS Code 终端也会优先使用 UCRT64。普通 Windows 终端中直接输入 `g++` 仍可能选到旧 MinGW，直接输入 `cmake` 也可能找不到命令，此时使用上面的脚本即可。

Raylib 和 GCC 的 DLL 由 `C:\msys64\ucrt64\bin` 提供。请用项目任务或脚本启动测试程序；本次没有把 DLL 复制到项目，也没有制作可脱离开发环境分发的安装包。

## 已完成的实际验证

- CMake 缓存和生成的编译命令确认使用 `C:/msys64/ucrt64/bin/g++.exe`、Ninja、`-std=c++17`。
- `ucrt64-debug`：`cpp_environment`、`raylib_3d_render` 两项通过。
- `ucrt64-console`：`cpp_environment` 通过，不构建 Raylib 目标。
- Raylib 创建窗口成功，渲染设备为 Intel Iris Xe，OpenGL 3.3。
- 自动图形检查渲染 10 帧、读取 GPU 画面，检测到 5812 个红色像素采样点，并成功导出截图。
- 可见窗口模式运行 180 帧后正常退出，退出码为 0；`Window` 兼容参数也已实际验证。
- VS Code 配置文件已验证，任务所用的 Windows PowerShell 命令已实际执行。没有自动操作 VS Code 界面验证代码补全或按键行为。

图形截图：`E:\Robomaster_first_project\project\build\ucrt64-debug\raylib-smoke.png`。

测试日志：`E:\Robomaster_first_project\project\build\ucrt64-debug\Testing\Temporary\LastTest.log`、`E:\Robomaster_first_project\project\build\ucrt64-console\Testing\Temporary\LastTest.log`。

UCRT64 的 GDB 当前未安装，本阶段未配置或验证 F5 断点调试。`Debug` 预设生成调试信息，但不等于已安装调试器；这不影响上述编译、运行和图形检查。

## 配置入口与保留文件

正常入口是项目根目录的 `CMakeLists.txt` 和 `CMakePresets.json`。`ucrt64-debug` 输出到 `build/ucrt64-debug`，`ucrt64-console` 输出到 `build/ucrt64-console`。原有 `.gitignore` 已忽略 `build`，无需更改。

检查期间发现另一会话也在配置同一目录，经用户确认由本会话继续整合。已统一两级 VS Code 的 CMake 入口，并兼容两套任务使用的运行参数。

独立诊断入口 `tools/environment/CMakeLists.txt`、其预设、`cpp_check.cpp` 及其 `build/environment-ucrt64` 输出予以保留；日常使用根目录配置即可。`console_check.cpp` 和 `raylib_check.cpp` 是根目录构建的环境检查程序。

初始空的根 `CMakeLists.txt` 和原始上层 VS Code 配置备份位于：

`E:\Robomaster_first_project\project\build\environment-backup-20261115-235323`

整合前的完整配置快照位于：

`E:\Robomaster_first_project\project\build\environment-integration-backup-20261115-235901`

已核对初始备份与首次检查的 SHA-256 一致。保留了现有文件和旧工具链；本会话没有重新安装软件，没有改动 Git 初始化状态，没有 commit、push、pull 或修改远程仓库。
