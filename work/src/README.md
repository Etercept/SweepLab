# SweepLab 听差 1.0

适用于 Android 8+ 的 arm64-v8a / x86_64 设备和 macOS 11+ 的 Apple Silicon / Intel Mac。两端使用同一个 PCM 文件和同一份 C 分析核心，离线完成测量。只采集并导出，不写入均衡器设置。

## 构建

Windows 构建目录下并列放置以下目录。源码包内的 src 即本目录。

- jdk 为 JDK 17，包含 bin 和 include
- android-15 为 Android Build Tools 35.0.0 的解压目录，含 aapt2.exe、lld-bin、lib
- android-35 为 Android Platform 35，含 android.jar
- zig-x86_64-windows-0.14.1 为 Zig 的解压目录
- apple-codesign-0.29.0-x86_64-pc-windows-msvc 为 rcodesign 的解压目录
- 上一级的 outputs 接收产物。续签时把 SweepLab.p12 放进 outputs/Signing，原口令文件放在 outputs/Android-key-password.txt。无密钥首次构建会生成新密钥，无法覆盖签名不同的旧版。

在这些目录的共同父目录下执行。发布时用 Python 3.12。

```powershell
$env:PYTHONUTF8='1'
python src/android/build.py
python src/mac/build.py
gcc -O3 -DTEST src/common/response.c -o test.exe
python src/tests/bench.py test.exe
```

自动测试需要 NumPy。固定输入已随包提供，重新生成时运行 python src/common/sweep.py。可选的图标脚本依赖 Pillow。Android 编译使用 JDK JNI 头和 LP64 ABI 声明，动态链接设备自带的 libc 和 libm。Mac 交叉编译通过 Bridge.h 和对应系统库的导入描述链接。Mac 也可在已安装 Xcode 命令行工具时进入 src 后运行 bash mac/build-native.sh，直接使用系统 SDK 和 codesign。原生重编脚本未在本机执行。

## 包检查

使用 Android SDK 的 apksigner verify --verbose --print-certs 检查 APK。Mac 临时签名可运行 python src/mac/verify_bundle.py SweepLab.app 检查两个架构的代码页和资源摘要。这项检查不评估系统信任或公证状态。在 Mac 上应再运行 codesign --verify --strict --verbose=2 SweepLab.app。

测量原理、输出格式和限制见包中的使用说明。tests/bench.txt 为主机模拟录音测试结果。
