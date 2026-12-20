# Android integration

The source under ext/lsfg-vk and the bridge under Common/GPU/Vulkan/lsfg/lsfg_bridge.*
come from [PPSSPP-nx 1.2.2](https://github.com/NaGaa95/ppsspp-nx/tree/c9e59705da8294e14540396a79a0510a19b752a9).
The LSFG implementation is based on [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk).
See LICENSE.md for GPL v3. The combined Android build uses GPL v3 under PPSSPP's GPL v2-or-later option.
The independent DLL supplied by the user is excluded from this repository and the APK.

Android changes (2026-12-20) use the host's Vulkan loader, validate resource sizes and shader
availability, guard SPIR-V instruction lengths and reuse presentation semaphores by acquired image.
The Android host manages display cadence, UI state, device capability checks and private storage.
The four auxiliary NVK compute shader sources and their generated headers accompany the upstream port.
The LSFG inference shaders come from the user's file at runtime.
