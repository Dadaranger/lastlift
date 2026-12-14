# LastLift 单人开发环境

在 Windows 项目根目录双击 `Studio.cmd`。选 1 诊断、2 打开 UE、3 编译与截图、4 打包、5 和 6 配置云服务、7 查看最新拼图、8 重建工具。编译和打包前保存并关闭 UE 编辑器。日常修改 C++ 后用 3，交给试玩者之前用 4。

## 在 Codex 中使用

从 LastLift 项目根目录打开受信任的 Codex 会话。编辑器启动完成后用菜单 1 核对 MCP 返回 LastLift 与工具列表。如当前会话未加载工具，保持编辑器打开并新开项目会话。仅使用本机 127.0.0.1:8000。编辑器关闭后离线属于预期状态。关卡在游戏运行时生成，编辑器中的 Entry 可能为空。

项目技能位于 `.agents/skills`。可以直接输入以下需求。

- `$game-designer` 和 `$level-designer` 评估检修区的导视，给出可试玩的修改方案。
- `$ue-developer` 完成交互调整，运行独立测试并编译。
- `$technical-artist` 对比主廊和检修区的材质及光照。
- `$asset-pipeline` 调用 Codex 内置 imagegen 生成独立道具参考图，把 PNG 放在 Saved/Studio，等我选图再使用 Meshy。
- `$sound-designer` 用本地音频生成可导入的 WAV。
- `$game-qa` 跑自动试玩并查看九张截图，列出可见问题和日志证据。
- `$game-release` 生成本地测试包，核对哈希，不上传。

## 工具位置

使用现有 UE 5.9、VS C++ 构建工具、Git LFS。默认引擎在 E:\UE_5.9。便携 Blender 4.5.9 LTS、Python 3.13 虚拟环境、Pillow、FFmpeg 和 PyYAML 位于 Saved/Studio。清理 Saved 前先备份其中的原始资产、任务 ID 和验收证据。菜单 8 可恢复软件。换机器先按 README 安装引擎和编译工具，再运行下列命令。已有 .codex/config.toml 会保留，缺少 unreal-mcp 时按 README 合并。

~~~powershell
.\Tools\InstallStudio.ps1 -Engine E:\UE_5.9
.\Tools\Studio.ps1 doctor
.\Tools\Studio.ps1 Test
.\Tools\Studio.ps1 Build
.\Tools\Studio.ps1 capture
.\Tools\Studio.ps1 Package
~~~

capture 使用已编译的编辑器游戏模式、显卡离屏渲染和自动输入，约需数分钟。Saved/Studio/Runs 下每次独立保存 game.log、game.log.csv、九张 PNG、review.jpg、review.json。JSON 每帧依次记录尺寸、平均灰度和标准差。缺帧和近乎纯色帧会报错。检查拼图及原图确认穿模、遮挡、交互提示和构图。静音自动试玩不能判断音效、真实操作手感或其他电脑兼容性。Package 另跑成品无界面测试，输出 Builds 下的 Win64.zip 和校验文件。

## 本地资产

~~~powershell
$fbx = .\Tools\Studio.ps1 demo
.\Tools\Studio.ps1 import -File $fbx
$model = .\Tools\Studio.ps1 prepare -File .\Saved\Studio\prop.glb
.\Tools\Studio.ps1 import -File $model
$wav = .\Tools\Studio.ps1 convert -File .\Saved\Studio\chime.mp3
.\Tools\Studio.ps1 import -File $wav
~~~

prepare 通过 Blender 读取静态 GLB 或 FBX，检查几何并另存，不自动减面。convert 生成同目录同名 48 kHz 单声道 PCM WAV。import 支持 GLB、FBX、WAV、PNG 和 JPEG，调用 UE Python 并检查导入类型。每次写到独立 /Game/StudioInbox/Batch_*，Git 忽略此目录。选中正式资产后在 UE 内容浏览器移动到 /Game/Foundry，修复引用，检查单位、法线、材质、碰撞、面数并记录来源与许可。确认运行时路径、Git LFS 和烘焙结果后再提交。

## 云端接入

[Meshy 密钥](https://docs.meshy.ai/en/api/authentication) 和 [ElevenLabs 密钥](https://elevenlabs.io/docs/overview/administration/workspaces/api-keys) 由个人账号创建。在菜单 5、6 的本地隐藏提示中分别输入。Windows DPAPI 加密文件保存在 %LOCALAPPDATA%\LastLiftStudio，仅供本机当前用户使用。重新录入会替换对应文件。进程环境变量 MESHY_API_KEY 和 ELEVENLABS_API_KEY 优先。不要把密钥粘进聊天、代码或 Git。内置 imagegen 不需要在项目填写 OpenAI 密钥。

菜单只验证任务列表或声音列表读取权限。限制型密钥可能拒绝列表查询。生成另需图转 3D 或 Sound Effects 权限和余额。以下操作会向对应服务发送指定图片或提示词并可能计费。

~~~powershell
.\Tools\Studio.ps1 prop -File .\Saved\Studio\prop.png
.\Tools\Studio.ps1 effect -Prompt 'Short vintage freight elevator arrival chime'
~~~

prop 调用 [Meshy v2](https://docs.meshy.ai/en/api/v2/image-to-3d)，轮询任务、下载 GLB、经 Blender 处理后导入。effect 调用 [ElevenLabs](https://elevenlabs.io/docs/api-reference/text-to-sound-effects/convert)，下载 MP3、转 WAV 后导入。仅生成可用 mesh 或 sound。生成失败时先查供应商任务历史，避免重复扣费。Meshy 任务 ID 记录于 Saved/Studio/jobs.txt，可用 `.\Tools\Studio.ps1 fetch -Job <ID>` 续取未下载的结果。已有本地文件则直接从 prepare、convert 或 import 继续。离线模拟测试命令为 `.\Saved\Studio\venv\Scripts\python.exe Tools\studio\test_pipeline.py`。

