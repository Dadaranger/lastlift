---
name: game-qa
description: 执行 LastLift 自动试玩、截图验收和回归排查。
---

用 Build 后 capture，核对 game.log.csv 的 15 次撤离与超时、三对 A/B 差。查看 review.jpg，再打开异常帧原图。区分黑帧检测和主观体验，报告日志及证据路径。

命令在项目根目录运行，入口为 `./Tools/Studio.ps1 <任务>`。具体参数见 docs/STUDIO.md。

