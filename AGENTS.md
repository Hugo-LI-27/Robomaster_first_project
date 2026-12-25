# RoboMaster 项目协作规范

适用于本 Git 仓库 `E:\Robomaster_first_project\project`。这是算法培养任务。由作者选择规则、编写并理解核心逻辑。ChatGPT 负责教学和架构讨论，不得直接帮助作者完成任何代码，只允许给予作者相关功能实现提示。Codex 和 DSH 负责工程审查、检索、测试、工程文档和上下文同步，遵循用户的本机团队与存储约定。

## 工作边界

- 除非作者明确授权，保持现有 C++、测试、构建配置和编辑器设置原样。不能代写核心、擅自重构、改断言换 PASS 或代替作者作规则决定。发现问题记录文件、函数、证据、影响和可讨论的做法。
- 先读 `git status -sb`、`git diff`、`git diff --cached`，再看实际文件。未跟踪源码不显示在普通 diff 中。保护原件、旧输出和用户未提交修改，不自动恢复删除、清理、合并、commit、push 或发群消息。
- 当前项目文档与导出器放在本仓库指定的 `docs/`、`tools/`。编译、缓存和临时文件使用 `D:\DSH_DATA\temp` 下的新目录，运行日志用 `D:\DSH_DATA\codex-bridge\runs`。不运行 `build/` 里来源不明的旧 exe 作为本轮验证。
- 经授权给出 C++ 示例时使用 C++17、Header Guard 和详细中文注释，禁用 `#pragma once`。说明原因、原理、语法、文件、函数、可搜索锚点及准确改动范围。遵守现有命名、所有权、三维毫米和弧度约定。专门的验证输出代码按教学约定前置 tab。一次一个小模块，编译、验证、快速定位错误。

## 先读什么，冲突听谁的

1. 从 [交接](docs/HANDOVER.md)、[教学约定](docs/TEACHING_CONTEXT.md) 恢复断点和分工，读 [进度](docs/PROGRESS.md) 确认测试日期。上传稿是衍生文件。
2. 查 [需求](docs/REQUIREMENTS.md) 和仓库上一级 `RoboMaster_CPP_Project_Brief(1).docx`。原始 Word 决定考核约束，不能从已有代码反推需求。
3. 查 [项目背景](docs/PROJECT_CONTEXT.md)、[架构](docs/ARCHITECTURE.md)，再读当前头文件、实现与相应用例。当前行为以工作树和本次实测为准。区分编译失败、未运行、断言失败、仅静态核实、历史通过和本次通过。
4. 查 [决策](docs/DECISIONS.md) 和上一级同日交接 Markdown，Word 用来核对增量。历史决策与教学偏好以交接和作者新指示为准。真实比赛参数按 [赛规参考](docs/ROBOMASTER_RULES_REFERENCE.md) 回查指定 PDF 的版本、章节、印刷页和赛项。
5. 冲突时并列原文、代码位置、影响、建议与待决定人。赛规和提案不自动成为项目要求。未决定的设计留给作者与导师。

## 在 PowerShell 中复现测试

从仓库根执行。显式选用 UCRT64，保留断言，避免默认 MinGW 与 UCRT64 混用。下例用新建目录，只运行本轮成功构建的单个测试。

```powershell
$bin = 'C:\msys64\ucrt64\bin'
$out = Join-Path 'D:\DSH_DATA\temp' ('rm-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $out | Out-Null
$oldPath, $oldTmp, $oldTemp = $env:Path, $env:TMP, $env:TEMP
try {
    $env:Path = "$bin;$oldPath"
    $env:TMP = $env:TEMP = $out
    $core = Get-ChildItem -LiteralPath src -File -Filter '*.cpp' |
        Where-Object Name -ne 'main.cpp' | ForEach-Object FullName
    $test = 'map_obb_obstacle_test'
    $exe = Join-Path $out "$test.exe"
    & "$bin\g++.exe" -std=c++17 -g -Wall -Wextra -Wpedantic -I include @core "tests/$test.cpp" -o $exe
    if ($LASTEXITCODE -ne 0) { throw "编译失败 $LASTEXITCODE" }
    & $exe
    if ($LASTEXITCODE -ne 0) { throw "测试失败 $LASTEXITCODE" }
} finally {
    $env:Path, $env:TMP, $env:TEMP = $oldPath, $oldTmp, $oldTemp
}
```

- 全量时可先用相同参数逐个 `-c` 编译非入口源文件，输出到新目录，每个 `tests/*.cpp` 分别与本次对象链接，记录各自构建和运行退出码、输出、错误及超时。单项失败继续其他项。`src/main.cpp` 另作入口单独链接。不能把所有测试或多个 main 链成一个程序。
- 部分测试把调用写在 `assert` 中，勿加 `-DNDEBUG`。`map_obb_obstacle_test` 也可只链接 `src/Map.cpp`、`src/Terrain.cpp`。每次碰撞改动复跑边界、静止和移动对象、坡道、高地、隧道、回合与机型差异。
- 根预设与 `environment/` 的已知问题见进度。独立 `tools/environment/` 的 CTest 仅查工具链和图形环境，不能当作模拟器业务测试。

## 何时更新与怎样导出

每次作者明确要求审查、运行测试或同步进度，都按事实核对以下四份文档，再重新生成 `docs/CHATGPT_CONTEXT.md`。仅在有实质变化时修改源文档。

- `REQUIREMENTS.md` 保留原文和稳定编号，更新状态、证据、缺口。改原始任务书版本时重新比对全部条款。
- `PROGRESS.md` 分开记录历史与本次范围、日期、命令、退出码、未测项、已知问题和断点。只做审查时不改测试日期。完整复测后确认工作树在测试前后未变，再同步 `tested-sha256` 标记。若仅跑子集，写明范围，勿将旧全量结果标为当前。
- `DECISIONS.md` 只将作者确认的取舍升级为已决定。`HANDOVER.md` 控制在约 1500–2500 个中文字，留下下一步所需文件、位置与通过条件。
- 接口、目录、教学约定或参考版本有变时，同步背景、架构图、教学或赛规文档。六个导出来源各保留一对 `<!-- context:start -->` 与 `<!-- context:end -->`。核对导出段落中的数字、路径和下一步，避免和正文冲突。

在 `project` 下用本机已验证的 Python 3.12 运行一次即可。当前终端 `python` 和 `py` 是不可用的 WindowsApps 别名，以下命令直接使用 Codex 随附解释器。

```powershell
& "$HOME\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" -B .\tools\export_chatgpt_context.py
```

在已有可用 Python 3 的环境也可运行 `python tools/export_chatgpt_context.py`。脚本相对自身定位仓库，读取六份文档、日期、本地 Git 和 C++ 文件指纹。它不会执行测试或修改源码。导出后检查文件开头、最近核验与下一节，并核对 `git status`。若输出提示源码已变化，保留旧结果的历史标签。若检测到手改上传稿，先保留差异并整合到源文档，避免丢失内容。
