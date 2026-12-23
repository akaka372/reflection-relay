# 反射接力 · Reflection Relay

《反射接力》是一款用 C++20 和 EasyX 编写的 Windows 光路解谜游戏。游戏内置 20 个可自由选择的关卡，每关都在 14 × 9 的棋盘上进行。赶在光束抵达前翻转镜面，让光束穿过并点亮所有灯塔。

## 玩法

1. 点击「开始游戏」，选一关，再点击「开始」。光束会立即从发射端向右出发。
2. 左键点击镜面，在 `/` 和 `\` 之间切换。光束遇到镜面时会转向 90°，经过灯塔时会将它点亮并继续前进。
3. 光束离开棋盘、返回发射端或陷入闭合回路时，本次发射结束。已点亮的灯塔会保留，可以调整镜面后再次发射；重置本关会恢复镜面和灯塔的初始状态。
4. 点亮所有灯塔即可通关。通关动画结束后可以进入下一关，最后一关结束后返回选关界面。选关界面会标记本次启动中已通关的关卡。

## 操作

| 操作 | 按键或按钮 |
| --- | --- |
| 翻转镜面 | 左键点击镜面，光束传播时也可以操作 |
| 开始、发射、再次发射或通关后继续 | `Space` / `Enter`，也可点击界面上的对应按钮 |
| 加速光束 | 光束传播时长按 `Space` 或按住闪电按钮，速度提升至 2.5 倍 |
| 查看或关闭提示 | `H` 或「提示」按钮。提示会暂停光束，并根据当前光路高亮应翻转的镜面，或提示继续、重新发射 |
| 重置本关 | `R` 或「重置」按钮。重置后立即发射 |
| 返回或退出 | `Esc` 优先关闭提示，其余情况下返回上一级，在首页按下则退出游戏 |

## 构建与运行

需要 64 位 Windows、PowerShell，以及支持 C++20 的 MinGW-w64（x86-64、UCRT）。将工具链的 `bin` 目录加入 `PATH`，确保 `g++.exe` 可以从 PowerShell 调用。仓库已附带构建所需的 [EasyX](https://easyx.cn/) 头文件和静态库。

在 PowerShell 中运行：

```powershell
git clone https://github.com/akaka372/reflection-relay.git
Set-Location reflection-relay
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\.vscode\build-game.ps1
.\ReflectionRelay.exe
```

也可以在 VS Code 中打开仓库，按 `Ctrl+Shift+B` 启动默认任务「编译并运行反射接力」。

## 项目结构

| 路径 | 内容 |
| --- | --- |
| [`relay.cpp`](relay.cpp) | 游戏入口、关卡数据、光束模拟、提示和界面绘制 |
| [`.vscode/build-game.ps1`](.vscode/build-game.ps1) | 调用 MinGW-w64 和 EasyX，生成 `ReflectionRelay.exe` |
| [`.vscode/tasks.json`](.vscode/tasks.json) | VS Code 的编译与运行任务 |
| [`third_party/easyx/`](third_party/easyx/) | EasyX 头文件、静态库及说明 |
