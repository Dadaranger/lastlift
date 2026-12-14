# LastLift 开发指南

本指南供开发者和 Codex 在仓库根目录使用。LastLift 是 UE 5.9 单机原型。首轮目标是在 60 秒内取回橙色档案箱并返回绿色货梯。玩法依据见 [设计文档](docs/01-GDD.md)，试玩步骤见 [PLAY](docs/PLAY.md)。

## 从新电脑到第一次试玩

准备 Windows x64、PowerShell、Git 和 Git LFS。通过 Epic 安装 UE 5.9，勾选「模板与功能包」。安装 Visual Studio 2026 Build Tools，选择「使用 C++ 的桌面开发」，确认包含 MSVC x64/x86 14.50、Windows 11 SDK 10.0.26100、.NET Framework 4.8 SDK 和目标包。

在可写的父目录打开 PowerShell。以下命令检出包含 Studio 的开发分支。已有仓库先用 `git status -sb` 检查当前分支和未提交改动，跳过重复克隆。

~~~powershell
git lfs install
git clone -b feature/first-person-body https://github.com/liangkai210/lastlift.git
Set-Location lastlift
git lfs pull
git lfs fsck
~~~

把第一行改为本机引擎根目录，目录下应有 `Engine` 文件夹。后续示例沿用同一 PowerShell 窗口的 `$UE`。

~~~powershell
$UE = 'E:\UE_5.9'
.\Tools\Dev.ps1 Build -Engine $UE
.\Tools\Dev.ps1 Editor -Engine $UE
~~~

Build 会从本机模板补齐角色资源，运行独立测试并编译编辑器模块。看到 `Round tests passed` 和 `Result: Succeeded` 后再启动编辑器。Entry 地图初始为空是正常现象。点击 Play，以单人模式确认主廊、档案箱、倒计时和货梯正常显示。

## 配置 Codex 与美术工具

基础编译和试玩无需云端密钥。需要 Blender、音频转码或截图验收时，运行以下命令。安装脚本会联网下载便携 Blender，并用 UE 自带的 Python 创建项目虚拟环境。

~~~powershell
.\Tools\InstallStudio.ps1 -Engine $UE
.\Tools\Studio.ps1 doctor -Engine $UE
.\Tools\Dev.ps1 Mcp
~~~

- 等编辑器就绪后再检查 MCP。返回的工程名应为 LastLift，并包含工具列表。编辑器关闭时离线属正常。仅在本机使用 `127.0.0.1:8000`。已有本地配置时按 [README](README.md) 核对 MCP 条目。
- 从仓库根目录打开受信任的 Codex 会话。按任务选用 [.agents/skills](.agents/skills) 下的技能。可用 `$game-qa` 做回归，或用 `$asset-pipeline` 导入道具。
- 双击 `Studio.cmd` 可使用菜单。菜单默认引擎路径为 `E:\UE_5.9`，其他安装位置请用带 `-Engine $UE` 的脚本命令。
- Meshy 和 ElevenLabs 为可选服务。通过菜单 5、6 在本机录入密钥。上传素材或调用计费接口前确认授权和费用范围。不要在聊天、仓库或日志中写入密钥。详见 [Studio 手册](docs/STUDIO.md)。

## 修改约定

1. 开工前看 `git status -sb` 和相关文件的差异，保留他人未提交的修改。按任务划分分支和提交。修改地图、蓝图或材质前先协调，避免多人同时写入同一个二进制文件。
2. 将回合规则保留在 `Source/LastLift/Round.h`，避免引入 UE 依赖。输入和引擎事件放在 `LiftMode.cpp`，界面放在 `LiftHUD.cpp`。沿用附近代码的命名和格式，避免无关重排。
3. 修改场景时一起核对 `PilotLayout.h`、`PilotRoom.cpp`、`Annex.h` 和 `PilotSmoke.cpp` 的路线。更新玩法时同步检查 [P0 记录表](docs/06-P0.md) 和自动测试，保留抓空、重开及超时覆盖。
4. 新资产先放在本地 `Content/StudioInbox`。验收后用 UE 内容浏览器移到正式目录，检查引用、碰撞和烘焙。在 [ASSETS](docs/ASSETS.md) 记录来源、许可和重建方法。用 `git check-attr filter -- <文件路径>` 确认大文件是否匹配 LFS 规则。
5. 不要在 `Content/Characters/Mannequins` 或 `Content/XRMannequins` 存放自制内容。它们由脚本生成。不要提交本机配置、密钥、缓存、截图和构建包。清理 Saved 前备份其中的素材、工具和测试证据。

## 验收与交接

按改动范围选择检查。完整编译和打包前保存工作并关闭编辑器，避免 Live Coding 锁定模块。

| 改动 | 在仓库根目录运行 | 核对结果 |
|---|---|---|
| 纯回合逻辑 | `.\Tools\Dev.ps1 Test` | 独立测试通过，新增规则有对应断言 |
| UE C++ 或运行时资产 | `.\Tools\Dev.ps1 Build -Engine $UE` 后运行 `.\Tools\Studio.ps1 capture -Engine $UE` | 15 次撤离、1 次超时，三对 A/B 时差各不超过 0.05 秒 |
| 画面或动线 | 查看最新的 `Saved/Studio/Runs/<时间>/review.jpg` 和对应原图 | 九个视角无缺帧，人工检查遮挡、穿模和提示文字 |
| Studio 接口 | `.\Saved\Studio\venv\Scripts\python.exe Tools\studio\test_pipeline.py` | 离线模拟通过，单独标明真实服务是否验证 |
| Windows 交付 | `.\Tools\Dev.ps1 Package -Engine $UE` | 新建的 Builds 子目录含 Evidence、Win64 压缩包和 SHA256 文件 |
| 仅文档 | `git diff --cached --check` 并检查相对链接 | 路径、命令和分支与仓库一致 |

自动试玩无法覆盖真实键鼠、声音、主观手感或异机兼容性。交接时写明改动、复现步骤、已通过和未测项、证据位置。提交前用 `git diff --cached` 复核范围。推送前确认目标分支，合并和发布按团队约定执行。
