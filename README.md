# LastLift · v0.1 原型源码

UE5 第一人称单机动作实验。60 秒内从值班室拿走橙色档案箱，回到走廊另一端的绿色货梯。硬截止只用于本次实验。

**验证状态**　独立 C++ 回合测试已在 Windows 上运行通过。尚未经过 UnrealBuildTool 编译、编辑器试玩、打包、异机验证或盲测。这里提供源码，尚无游戏安装包。

## 本机启动

1. 安装手册约定的 UE 5.9 和匹配的 Visual Studio C++ 游戏开发工具链与 Windows SDK。若使用其他引擎版本，先在副本上切换关联版本并验证。
2. 右键 LastLift.uproject 生成 Visual Studio 项目文件。选择 Development Editor / Win64，编译 LastLiftEditor，然后打开项目。
3. 在默认 Entry 地图运行 Play，选择单人模式。场景由 C++ 在运行时创建，未运行时地图为空。点击游戏窗口捕获鼠标。
4. WASD 移动，鼠标观察。走近桌子，略向下看提手，按一次 E。拿到后转身穿过绿色标线。R 重开，Esc 退出。

## 主持人

默认熟手平静。F1 显示或隐藏设置，面板显示时 F2 切换熟练度，F3 切换受惊，F4 切换 A/B。更改条件会重开。新手受惊时 A 慢取，B 落空再抓。隐藏面板后按 R 开始正式计时。界面暂用英文，手套和场景使用几何占位。

从 Saved/Logs/LastLift.log 筛选 LastLift v0.1。按 round 和 attempt 配对 press 与 acquired 的游戏时间。配置时长不代表实测帧时长。按照[试玩单](docs/06-P0.md)记录。

## 独立回归测试

在带 C++17 编译器的开发终端运行，保留断言。示例使用 Visual Studio Developer PowerShell。

~~~powershell
cl /std:c++17 /EHsc Tests\RoundTests.cpp /Fe:RoundTests.exe
.\RoundTests.exe
~~~

退出码 0 表示断言通过。测试覆盖纯状态转换，不加载 UE。首轮优先检查默认地图、相机输入、手套与提手位置、受惊声光、打包后材质、重开和实际时差。

[设计与团队文档入口](docs/01-GDD.md) · [技术提案](docs/02-Technical.md) · [开发路线](docs/04-Roadmap.md)

实现选择：使用 C++ 和引擎基础形状，避免依赖未生成的蓝图与二进制场景。仅实现单机 P0，未实现联机、保险、仓库持久化或正式地图。
