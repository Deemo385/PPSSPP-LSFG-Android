# Android ARM64 构建方法

对应版本为 PPSSPP LSFG 1.0.0，标签 `android-lsfg-1.0.0`，提交 `0ea545702307936abc1c0b30cf6c5b6666358d88`。上游基线为 PPSSPP v2.0.1。标签固定在构建时的代码，后续文档提交不改变该版本。

建议在 Windows 短路径下使用 PowerShell，准备 Git、JDK 21、Android SDK 37、Build Tools 37.0.0、NDK 29.0.14206865 和 CMake 3.22.1。设置 JAVA_HOME 与 ANDROID_HOME。

## 获取源码

- 使用 Git 时，克隆本仓库后，在独立的构建工作区运行下列命令。

```powershell
git switch --detach android-lsfg-1.0.0
git submodule update --init --recursive --depth 1 -- ext assets/debugger
```

- 使用 Release 时，下载手动附加的 `PPSSPP-LSFG-1.0.0-source.zip`。此包已包含本次 Android 构建使用的 ext 和 assets/debugger 子模块内容，不必再执行上面的 Git 命令。它排除了密钥文件，请将本机 Android 默认调试密钥库的副本放在 `android/debug.keystore`，或从 PPSSPP v2.0.1 获取其公开的调试密钥库供中间构建使用。GitHub 自动生成的 Source code 压缩包缺少子模块内容。

## 编译与签名

在源码根目录运行

```powershell
.\gradlew.bat :android:assembleNormalOptimized "-PANDROID_VERSION_CODE=200010100" "-PANDROID_VERSION_NAME=2.0.1-LSFG.1.0.0"
```

中间 APK 位于 `android/build/outputs/apk/normal/optimized/android-normal-optimized.apk`，使用调试签名。请使用自己的发布密钥签名，密码在本机交互输入。以下命令假设已有自己的密钥库，且已将 Android Build Tools 加入 PATH。

```powershell
apksigner sign --ks "YOUR-PRIVATE-KEYSTORE" --out "my-lsfg.apk" "android/build/outputs/apk/normal/optimized/android-normal-optimized.apk"
apksigner verify --verbose --print-certs "my-lsfg.apk"
zipalign -c -P 16 4 "my-lsfg.apk"
```

不同签名通常不能互相覆盖安装。不要公开自己的密钥、密码或带敏感参数的构建日志。编译本身不需要 Lossless.dll。插帧运行时需要用户另行提供兼容且获准使用的文件。
