# LastLift 美术资产清单

## 货运站 · v0.4

站台使用 [Freight Station](https://polyhaven.com/a/freight_station) 的实拍全景作远景，作者 Sergej Majboroda。近景的栏杆、轨道、货箱和立柱为实时几何。全景不会产生近景视差。以下模型与全景使用 [Poly Haven CC0](https://polyhaven.com/license)。

| 资源 | 作者 | 用途 |
|---|---|---|
| [Wooden Crate 02](https://polyhaven.com/a/wooden_crate_02) | James Ray Cock、Jurita Burger | 站台装卸箱 |
| [Old Military Crate](https://polyhaven.com/a/old_military_crate) | Jack Mava | 货运区旧箱 |
| [Barrel 03](https://polyhaven.com/a/barrel_03) | Serhii Khromov | 走廊和检修区 |
| [Trashbag](https://polyhaven.com/a/trashbag) | Benny Weimer | 杂物 |
| [Industrial Storage Cart](https://polyhaven.com/a/industrial_storage_cart) | Jule Bielitz | 对面站台 |
| [Cement Bag](https://polyhaven.com/a/cement_bag) | PierreB3D | 地面杂物 |

模型按下文 Depot 方法重建，统一取 1K 版本。工具会校验 FBX、漫反射、法线和 ARM 的 MD5。近景圆角素材和原创前景外观分别由 Blender 脚本 Tools/studio/finish_blocks.py、Tools/studio/prop_art.py 生成，运行时末尾传入 -- 和 Saved/Studio/Realism 目录绝对路径。将 Freight Station 的 files 元数据保存为该目录下的 freight_station.json，tonemapped JPG 保存为 freight_station-full.jpg。用下文 Depot 的 UE Python 命令运行 Tools/FoundryFinish.py，会校验全景并在 /Game/Foundry/Finish 建立 M_Horizon、M_Burnished 与通用近景网格。SM_Relief 是一体式游戏外观网格，在 PilotRoom.cpp 中按六个材质槽分配色调。M_Burnished 使用已有 Metal Plate 02 贴图。两个生成材质的同名节点会被重建。

## Afterglow · v0.3

高架站台、回收机与列车由 Platform.inl 使用基础几何体及下方 Depot 资产搭建。夕照天空为原创程序材质，使用 UE Python 命令行运行 Tools/Afterglow.py 重建 M_Afterglow。该脚本会重建同名材质节点。LL_Rail 使用本机 Qwen3-TTS 生成「核心到手。带上档案箱，去九号站台，接驳车马上就到。」经 220–4800 Hz 带通滤波，峰值归一化至 0.78，导入为 48 kHz 单声道 WAV。两项资源都在 NightShift 目录。

## NightShift · v0.2

`Content/Foundry/NightShift` 使用 Git LFS。加密盘由项目脚本 `Tools/studio/shift_drive.py` 在 Blender 4.5 制作，导出 FBX 后导入为 SM_Cipher。网格尺寸约 31.5 × 16.25 × 27 cm。机柜、文字、灯带与材质由 PilotRoom.cpp 在运行时组装。

| 资源 | 本地来源 | 使用位置 |
|---|---|---|
| LL_Brief、LL_Close | Qwen3-TTS 0.6B CustomVoice，Vivian 预设，带通滤波 | 开场委托和剩余 8 秒预警 |
| LL_Lock | Stable Audio Open 1.0，截取锁扣声 | 拾取医疗包或完成取盘 |
| LL_Chime | MOSS-SoundEffect v2，电梯到站铃 | 成功撤离 |

四段声音以 48 kHz 单声道导入。游戏运行时不加载模型。公开分发前核对 [Stable Audio 许可](https://stability.ai/license) 和平台生成内容披露要求。模型与本机安装方式见 [STUDIO](STUDIO.md)。

## 03 检修区和 07 档案室

| 资产和出处 | 作者 | 覆盖宽度 | 用途 |
|---|---|---|---|
| [Concrete Floor](https://polyhaven.com/a/concrete_floor) | eye-candy.xyz | 2.1 米 | M_Slab 地面 |
| [Concrete Wall 007](https://polyhaven.com/a/concrete_wall_007) | Charlotte Baglioni、Dario Barresi、Rico Cilliers | 2.2 米 | M_Cast 现浇墙面 |

两套贴图均使用 [Poly Haven CC0](https://polyhaven.com/license) 授权。选用 2K JPG 漫反射、DirectX 法线和 ARM 合并贴图。材质按世界坐标投影，使用 ARM 的红色和绿色通道控制环境遮蔽与粗糙度。混凝土为非金属。移动道具继续使用独立材质。

## 下载和重建

日常协作只需执行 `git lfs pull`，贴图在 `Content/Foundry/Concrete`。用 `git lfs fsck` 核对完整性。以下步骤仅在需要重新生成资产时执行，脚本会替换同名贴图并重建材质节点。

1. 从上表页面下载 2K JPG，放入 `Saved/Surfaces`，按下方文件名和 SHA-256 校验。
2. 关闭正在编辑对应资产的窗口，在工程根目录执行下方命令。若引擎安装位置不同请调整路径。

~~~powershell
& 'E:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$PWD\LastLift.uproject" -run=pythonscript "-script=$PWD\Tools\Concrete.py" -EnablePlugins=PythonScriptPlugin -unattended -nosound -nop4 -NoSplash
~~~

3. 日志中检查两条 `Concrete complete` 记录，重新打包并确认墙面、脚下接缝和检修区的明暗。

~~~text
61E77A9D6D2C08C5BBD312ED5023D725C36E5C75F7E4726CF381BBF907F11DE7  concrete_floor_arm_2k.jpg
72249CE8BA5CEDD518EBB60840E882A3506A4B2A24958055D1B36752DBCFDA36  concrete_floor_diff_2k.jpg
4EEBCB923A3BD46215290A4EF076D6A85CC803A054FD9D0954B5A0C1FE167A67  concrete_floor_nor_dx_2k.jpg
E821FB48A8A1F31FBEE196EF8C7A6A67957FD71F77422391D59B7AE436660341  concrete_wall_007_arm_2k.jpg
6399F39D4937D07B41A10F592EEF5B4C955810545B889C0BA808FAE77E394DE4  concrete_wall_007_diff_2k.jpg
8D984B2CDAB3DB360158E1CC05A733D270932B77D8D9F73D12A328E415714A0D  concrete_wall_007_nor_dx_2k.jpg
~~~

## Depot 场景资产

以下 10 款模型与 3 套独立材质使用 [Poly Haven CC0 授权](https://polyhaven.com/license)。原始下载存放在本地 Saved/PropArt。仓库通过 Git LFS 管理 Content/Foundry/Depot 中已导入的资源。表格记录导入分辨率，游戏运行时按距离和纹理流送预算选择 mip。

| 资源 | 作者 | 贴图 |
|---|---|---|
| [Cardboard Box 01](https://polyhaven.com/a/cardboard_box_01) | Rahul Chaudhary | 1K |
| [Denim Fabric 04](https://polyhaven.com/a/denim_fabric_04) | colormass、Rico Cilliers | 2K |
| [Fabric Leather 01](https://polyhaven.com/a/fabric_leather_01) | Rob Tuytel | 2K |
| [Medical Box](https://polyhaven.com/a/medical_box) | Ulan Cabanilla | 1K |
| [Metal Jerrycan Green](https://polyhaven.com/a/metal_jerrycan_green) | Ulan Cabanilla | 1K |
| [Metal Office Desk](https://polyhaven.com/a/metal_office_desk) | Ulan Cabanilla | 2K |
| [Metal Plate 02](https://polyhaven.com/a/metal_plate_02) | Rob Tuytel | 2K |
| [Metal Stool 01](https://polyhaven.com/a/metal_stool_01) | Ulan Cabanilla | 1K |
| [Metal Tool Chest](https://polyhaven.com/a/metal_tool_chest) | Yann Kervran、John Hutcheson | 2K |
| [Metal Toolbox](https://polyhaven.com/a/metal_toolbox) | Mateusz Sadek | 4K |
| [Old Military Compressor](https://polyhaven.com/a/old_military_compressor) | Brian Speight | 2K |
| [Power Box 01](https://polyhaven.com/a/power_box_01) | Rico Cilliers、Yann Kervran | 2K |
| [Worn Metal Rack](https://polyhaven.com/a/worn_metal_rack) | Luca B | 2K |

如需从源文件重建，将每项的 Poly Haven files 元数据命名为资源 ID 加 .json，和相应的 FBX、Diffuse、nor_dx、arm JPG 一起放入 Saved/PropArt。脚本校验元数据中的 MD5，跳过已导入的对象。使用 UE 5.9 内置 FBX 导入器合并每项的零件，保留模型 UV。重新导入前请在独立工作副本中进行。

~~~powershell
& 'E:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$PWD\LastLift.uproject" -run=pythonscript "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False" "-script=$PWD\Tools\Depot.py" -EnablePlugins=PythonScriptPlugin -unattended -nosound -nop4 -NoSplash
~~~

生成 Depot 资源后，把上面命令里的 `Tools\Depot.py` 换成 `Tools\CaseParts.py` 再执行一次。第二步校验原始 FBX 并分别导入箱体、内托、盖子、提手及固定件。游戏加载 `Depot/Case` 下的独立部件，整箱网格仅作原始姿态参考。

## 第一人称资源

- 右手使用 UE XRMannequins 的 MannyXR 右手网格及 Idle、Grasp、IndexCurl 三段姿势源。通过游戏内的动作曲线混合。UE 模板与 Poly Haven 的授权分开管理，原始模板只在安装了相应引擎内容的本机构建。

- 身体使用本机 UE 5.9 模板中的 Manny、ABP_Unarmed 与移动动画。由 `Tools/Body.ps1` 从已安装的引擎复制到本地，原始模板文件不推送到仓库。运行时使用烘焙资源。
- M_Enamel、M_Weave 和 M_Indicator 为项目原创材质，由 `Tools/ViewFinish.py` 生成。M_Weave 同时用于骨骼网格与程序化网格。重新生成时使用上文的 UE 命令并替换脚本路径。
- 射击音效由 `Source/LastLift/ReportSound.h` 合成，未导入外部音频。

## 团队协作

新增第三方资产时一并记录来源、作者、授权和用途。付费或限制再分发的资源要另外确认仓库访问范围和许可，不能靠 Git LFS 控制访问权限。
