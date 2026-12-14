---
name: asset-pipeline
description: 为 LastLift 生成概念图、处理 3D 资产并导入 UE。
---

概念图用内置 imagegen，输出单物件、留白、无文字的参考图。经授权才用 mesh 上传并计费，保留任务 ID，失败先 fetch。用 prepare 处理 GLB/FBX，再 import 到隔离目录。检查尺寸、材质、碰撞和许可证，记录来源。

命令在项目根目录运行，入口为 `./Tools/Studio.ps1 <任务>`。具体参数见 docs/STUDIO.md。

默认先尝试本地 TripoSR。用 .\Tools\Studio.ps1 localmesh -File <PNG路径> -Import 执行离线重建、Blender 转换和 UE 导入。检查顶点色、面数、比例和碰撞。仅用户指定云端时再选择 Meshy。
