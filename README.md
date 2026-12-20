# PPSSPP LSFG for Android

非官方 Android ARM64 分支，基于 [PPSSPP 2.0.1](https://github.com/hrydgard/ppsspp/tree/v2.0.1)。在 Vulkan 后端集成 LSFG 3.1 插帧，适合希望把 30 帧游戏以 60 帧显示的安卓掌机玩家。在高刷新率屏幕上，也可以尝试把 60 帧提升至 120 帧。

**插帧只增加显示帧，不提高游戏逻辑帧率。** 快速运动、字幕和界面边缘可能出现变形或拖影，也可能增加输入延迟。对延迟敏感时可以随时关闭。

## 使用方法

1. 打开本仓库的 **Releases**，下载 `PPSSPP-LSFG-1.0.0-Android-arm64.apk`。应用名为 PPSSPP LSFG，包名为 `org.ppsspp.ppsspp.lsfg`，可与原版共存。
2. 在「游戏设置 → 图像设置」选择 Vulkan，开启垂直同步，关闭低延迟显示。
3. 勾选「开启插帧」，导入自己合法取得且获准使用的 `Lossless.dll`。需要含 LSFG 3.1 Vulkan 着色器的兼容版本。可前往 [THS 的 Lossless Scaling 商店页](https://store.steampowered.com/app/993090/Lossless_Scaling/)了解产品。请勿在本仓库或反馈中上传 DLL。
4. 建议从 **2×、性能模式、FP16、光流分辨率 50%** 开始。也可选择自动、3× 或 4×。输出受屏幕刷新率和设备性能限制，模拟速度下降时会临时降低倍数或暂停插帧。

### 共用已有存档

先在游戏中存档并退出，备份重要存档。在「游戏设置 → 系统设置 → 记忆棒目录」授权访问原版使用的同一个 PSP 文件夹，保持「移动PSP数据」未勾选。游戏镜像所在目录可以另外授权，无需重复复制。原版数据若在应用私有目录，需先迁移到两边都能访问的位置。

游戏内存档共用 `PSP/SAVEDATA`。插帧版首次识别旧配置时尝试沿用设置，之后分别使用 `ppsspp-lsfg.ini`、`controls-lsfg.ini` 和 `游戏ID_ppsspp-lsfg.ini`。避免两版同时写存档。跨版本使用游戏内存档更稳妥，即时存档的兼容性没有保证。

### 实测与已知限制

| 设备 | 已观察到的表现 |
| --- | --- |
| Odin 3 · 骁龙 8 Elite | 《怪物猎人 P3》30→60、《战神 斯巴达之魂》60→120 的玩家实测可用。开源 cube.pbp 测试中也观察到约 60 和 120 FPS。 |
| Retroid Pocket Duo Lite Plus · Q-7790 | 《怪物猎人 P2G》在普通模式移动时曾波动至 50～60 FPS。该设备切到高性能模式后恢复平稳。 |

以上为个别设备与场景的记录。骁龙 865 尚未实测。请在本分支反馈问题，附上设备、系统、Vulkan 驱动、刷新率、游戏、原始帧率、插帧设置和复现步骤，避免提交游戏、存档、密钥或个人路径。

## 来源、修改与许可

本项目由社区独立维护，与 PPSSPP 官方、PPSSPP-nx、lsfg-vk、THS 均无官方隶属关系。模拟器由 Henrik Rydgård 和 PPSSPP 贡献者开发。Android 插帧移植直接使用了 NaGaa95 的 PPSSPP-nx 1.2.2 中的 Vulkan 桥接和 lsfg-vk 子集，感谢 PancakeTAS 及相关贡献者。ARMSX2 的交互设计为本分支提供了参考。

本分支于 2026-12-20 修改了 Android 图像设置、Vulkan 呈现、帧率控制和配置存储。开发使用了 OpenAI Codex 辅助编程，实机测试覆盖范围见上表。集成版本按 GNU GPL 第 3 版发布，不提供担保。各组件保留各自的版权及许可。项目不分发 Lossless.dll、从中提取的专有着色器或游戏。

[完整归属与许可](NOTICE-LSFG.md) · [构建方法](BUILD-ANDROID-LSFG.md) · [上游说明](README-PPSSPP.md)
