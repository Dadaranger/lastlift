---
name: ue-developer
description: 修改 LastLift 的 UE C++、交互和构建。
---

从 Source/LastLift/Round.h 纯逻辑与 LiftMode.cpp 引擎驱动的边界定位问题。先运行 Test，再用 Build 检查 UE 模块。确认没有其他人正在编辑同一文件。需要编辑器时用 Editor，再用 Mcp 核对工程。

命令在项目根目录运行，入口为 `./Tools/Studio.ps1 <任务>`。具体参数见 docs/STUDIO.md。

