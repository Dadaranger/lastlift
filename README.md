# LastLift · v0.4 余晖快线 · 货运站

单机限时撤离。左转抢在无人机前拿下核心，呼叫 09 快线，带上档案箱登车。也可以走原有路线。取回 07 档案箱，在 01 货梯绿线内完成两秒撤离。可选 03 医疗包和 04 加密盘支线。取盘会提前封梯，携带越多移动越慢。按 Tab 查看地图和背包，Shift 向前冲刺，Ctrl 慢走，I 反转纵轴，结算时可以用撤离收益解锁承重背带。详见 [操作与收益](docs/PLAY.md)。

UE 5.9 单机原型。基础时限 60 秒，保留 P0 等时长的慢取与抓空再抓试验。若只验证拿箱动作，请走主廊，不取盘。

[试玩说明](docs/PLAY.md) · [主持人记录表](docs/06-P0.md) · [设计文档](docs/01-GDD.md) · [协作规范](docs/05-Team.md)

[美术资产与授权](docs/ASSETS.md) 记录了场景贴图、来源及重新导入方法。首次检出请确认 Git LFS 下载成功再打开工程。

## 检修区试玩版

沿主廊可直达档案室。右侧通道穿过 03 检修区和配电间，搜取补给后可从第二个门回到档案室。主目标不变。左键单次射击，右键按住瞄准。移动和视角速度随瞄准进度变化。当前仅提供场景命中反馈，无战斗 AI 或伤害系统。手套使用 UE XR 骨骼与皮革贴图，袖口采用独立布料网格，脚步与通风声实时合成。

- `Annex.h` 管理通行范围与补给状态，`PilotSmoke.cpp` 的第二次撤离覆盖支线。
- `Glove.cpp` 混合放松、抓握与手指弯曲姿势，`Soundscape.cpp` 管理环境声与脚步回声。
- `Content/Foundry/M_Patina.uasset` 已随源码提交。修改材质生成逻辑后可用 UE 的 PythonScriptPlugin 运行 `Tools/Weather.py` 重新生成，会覆盖该材质的节点图。普通构建无需运行。

## 第一人称表现

- `ViewMotion.h` 计算视角过渡与动作曲线。`Feedback.cpp` 控制接触点、短时光照和声音。取箱或搬运时暂停射击。
- `ReportSound.h` 在开局预生成六个 48 kHz 合成音效，主廊和检修区分别使用不同的反射声。
- `BodyDriver.cpp` 用本机 UE 模板 Manny 和 ABP_Unarmed 显示下半身。第一人称手套与视角独立控制。构建机需要安装 UE 5.9 的模板与功能包。Tools/Dev.ps1 Build、Editor、Package 会调用 Body.ps1 补齐本机副本。直接双击 uproject 前请先执行 `./Tools/Body.ps1 -Engine E:\UE_5.9`。Content/Characters/Mannequins 和 Content/XRMannequins 为生成目录，不在此目录保存自制内容。
- 自动试玩第一局检查瞄准、两次射击与命中、搬运锁定。启用 LastLiftCapture 后会额外生成 Focus、Pulse 和 Body 截图。

## 从干净检出到 Windows 测试包

使用 Windows x64、Git、Git LFS、PowerShell 和 Epic 版 UE 5.9。安装 Visual Studio 2026 Build Tools，选 C++ 桌面开发、MSVC x64/x86 14.50、Windows 11 SDK 10.0.26100、.NET Framework 4.8 SDK 和目标包。无需打开 Visual Studio IDE。建议在本地可写目录检出。

~~~powershell
git lfs install
git clone https://github.com/liangkai210/lastlift.git
cd lastlift
git lfs pull
.\Tools\Dev.ps1 Test
.\Tools\Dev.ps1 Build
.\Tools\Dev.ps1 Editor
~~~

编辑器载入后使用 Play 单人模式。场景在运行时生成，空白 Entry 地图是预期结果。完整构建和打包前先关闭项目编辑器，避免 Live Coding 锁定模块。

~~~powershell
.\Tools\Dev.ps1 Package
~~~

Package 依次运行独立测试、编辑器构建、游戏编译、资源烘焙、Win64 Development 打包和成品包无界面测试。若检测不到引擎，追加参数 `-Engine 'E:\UE_5.9'`。可用 `-PackageDir` 指定全新目录，已有目录不会覆盖。失败时检查首个错误和 Saved/Logs，修复后重新运行。回退时使用上一个通过验证的 Windows 目录。

- 默认输出为 Builds/v0.4-日期-时间。将其中的 Win64.zip 交给朋友，完整解压后运行顶层 LastLift.exe。压缩包排除个人日志、截图和调试符号，旁边的 .sha256 文件用于校验。
- Evidence 下保留本机运行日志和计时 CSV。要复测现有包，执行 `.\Tools\Dev.ps1 Smoke -PackageDir <构建目录>`。应指定 Windows 的上一级目录。
- 自动测试给控制器传入移动和交互意图，运行五组条件各三次，再加速最后一局的截止判定。检查 15 次成功、超时、重开、抓空时物品位置和 A/B 时差。无界面测试不验证真实键鼠、音画或异机启动。

## Codex 和编辑器

工程已配置仅在 Editor 目标启用 Unreal MCP 和 All Toolsets。编辑器就绪后在工程目录执行 `.\Tools\Dev.ps1 Mcp` 检查项目路径、服务和工具清单。MCP 仅用于可信本机开发。不要转发端口。

在受信任的项目中将以下条目合并到本地 .codex/config.toml，已有条目只需核对。重新打开 Codex 项目会话后使用。该文件默认不提交。

~~~toml
[mcp_servers.unreal-mcp]
url = "http://127.0.0.1:8000/mcp"
startup_timeout_sec = 10
tool_timeout_sec = 120
~~~

## 主持人

开场准备界面结束后开始 60 秒倒计时。按 `[` 或 `]` 调低或调高水平灵敏度，按住 Shift 配合相同按键调整垂直灵敏度。两轴独立保存。

默认熟手平静。F1 显示或隐藏设置，面板显示时 F2 切换熟练度，F3 切换受惊，F4 切换 A/B。更改条件会重开。新手受惊时 A 慢取，B 落空再抓。隐藏面板后按 R 计时。当前版本使用中文任务提示、可弯曲的程序化手套和合成音效。

日志中按 round 和 attempt 配对 press 与 acquired 的游戏时间。Mode 三位分别为新手、受惊和 B 版的开关。盲测使用同一包，并按试玩单交替顺序。

## 扩展位置

| 文件 | 职责 |
|---|---|
| Source/LastLift/Round.h | 无引擎依赖的回合、条件和动作采样。改动后先跑 Test |
| PilotLayout.h、PilotRoom.cpp | 场景尺寸、环境布局和持物表现 |
| LiftMode.cpp | 输入、移动、提示音、回合驱动与事件日志 |
| LiftHUD.cpp | 画面提示和隐藏的主持人设置 |
| PilotSmoke.cpp、Tools/CheckSmoke.ps1 | 开发包测试和计时验收，Shipping 编译排除自动驾驶 |

本版为单机模式，跨局仅保存账户余额、背带和输入设置。异机启动与五人盲测需要真人验证。
