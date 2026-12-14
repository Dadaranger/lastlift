---
name: sound-designer
description: 生成、转码和导入 LastLift 的游戏音效。
---

先看 Soundscape.cpp 和 Feedback.cpp。经授权用 sound 调 ElevenLabs，本地 MP3 用 convert。导入 48 kHz PCM WAV 后检查循环接缝与响度。capture 禁用声音，另行试听。

命令在项目根目录运行，入口为 `./Tools/Studio.ps1 <任务>`。具体参数见 docs/STUDIO.md。

