---
name: game-release
description: 生成和验证 LastLift Windows 测试包。
---

核对 Git LFS、资产授权、目标版本和磁盘空间。用 Package 构建全新目录。检查 Evidence 的日志和 CSV，对照 SHA256 校验 Win64.zip。未经授权不要发布或上传。

命令在项目根目录运行，入口为 `./Tools/Studio.ps1 <任务>`。具体参数见 docs/STUDIO.md。

