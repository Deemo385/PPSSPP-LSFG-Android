# PPSSPP LSFG 1.0.0 · 来源及许可

本分支独立维护，修改日期为 2026-12-20。名称用于说明兼容性与项目来源，各商标归相应权利人所有。没有上游背书。各文件的原始著作权、许可证、署名和免责声明继续适用。

| 来源 | 本分支使用的部分 |
| --- | --- |
| Henrik Rydgård 与 [PPSSPP 贡献者](https://github.com/hrydgard/ppsspp/tree/267700baf996270cbc17dc8df31d6f817f6a25b2) | 模拟器基线 v2.0.1，GPL-2.0-or-later。保留 [原版 README](README-PPSSPP.md)、[LICENSE.TXT](LICENSE.TXT)、游戏内致谢和第三方声明。 |
| NaGaa95 与 [PPSSPP-nx 1.2.2 贡献者](https://github.com/NaGaa95/ppsspp-nx/tree/c9e59705da8294e14540396a79a0510a19b752a9) | 直接移植自该提交的 [Vulkan 桥接层](https://github.com/NaGaa95/ppsspp-nx/tree/c9e59705da8294e14540396a79a0510a19b752a9/Common/GPU/Vulkan/lsfg) 与 [ext/lsfg-vk 子集](https://github.com/NaGaa95/ppsspp-nx/tree/c9e59705da8294e14540396a79a0510a19b752a9/ext/lsfg-vk)，含 NVK 辅助计算着色器与头文件。 |
| PancakeTAS 与 [lsfg-vk 贡献者](https://lsfg-vk.dev/) | Vulkan 帧生成实现的上游。历史代码对照见 [GPL 归档](https://git.lsfg-vk.dev/lsfg-vk-archive/tree/?id=8b0da2661c6f3473a7fccc8ba643880050e71642)。直接来源以上一行的 PPSSPP-nx 快照为准。 |
| [ARMSX2-nx](https://github.com/NaGaa95/ARMSX2-nx/commit/fb7cf6e815194fe6187c2f480072acd01a507a2f) 与 MAKO 贡献者 | [PPSSPP-nx 的移植记录](https://github.com/NaGaa95/ppsspp-nx/commit/5837fef79720dc931268202067220312b615d6f5) 记载了 LSFG 后端优化的来源。仅说明本分支所用后端的历史，未在本分支移植整套 Switch 渲染器。 |
| [ARMSX2](https://github.com/ARMSX2/ARMSX2) | Android 插帧开关、用户导入文件和倍数选项的交互设计参考。 |
| THS 的 [Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/) | 可选外部依赖。其 DLL 和专有着色器由相应权利人持有，不随本项目分发，本项目的许可不涵盖这些内容。 |

## 本分支的修改

接入 Android ARM64 Vulkan 设备和交换链，增加用户文件导入、能力检查、图像设置和中英文界面。调整帧呈现节奏、速度保护、统计显示与应用标识，分离记忆棒上的配置文件。更多移植细节见 [ANDROID.md](ext/lsfg-vk/ANDROID.md)。本分支开发使用了 OpenAI Codex 辅助编程。

## 许可范围

集成后的 Android 程序按 [GNU GPL 第 3 版](ext/lsfg-vk/LICENSE.md) 发布，不提供担保。PPSSPP 代码保留其 GPL 第 2 版或更高版本的授权。lsfg-vk 子目录含 GPLv3 许可文本，带有 GPL-3.0-or-later 标识的文件保留该标识。各第三方组件遵循随附的许可及声明。请参阅源码内各目录和文件头。

lsfg-vk 作者已[公布后续许可变更](https://lsfg-vk.dev/blog/important-changes-to-lsfg-vk/)。本说明只涉及上面固定的快照，不将其许可延伸到其他版本。重新引入相关代码时需按对应版本核对授权。
