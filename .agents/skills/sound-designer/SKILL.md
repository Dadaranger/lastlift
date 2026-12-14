---
name: sound-designer
description: 生成、转码和导入 LastLift 的游戏音效。
---

先看 Soundscape.cpp 和 Feedback.cpp。经授权用 sound 调 ElevenLabs，本地 MP3 用 convert。导入 48 kHz PCM WAV 后检查循环接缝与响度。capture 禁用声音，另行试听。

命令在项目根目录运行，入口为 `./Tools/Studio.ps1 <任务>`。具体参数见 docs/STUDIO.md。

优先用 .\Tools\Studio.ps1 sfx -Prompt <音效描述> -Import 调用本机 MOSS，或用 voice 生成 Qwen3-TTS 配音。若用户已安装可选 Stable Audio，可用 stable。省略 -Import 可只输出 WAV。禁止将本地失败自动转为付费调用。
