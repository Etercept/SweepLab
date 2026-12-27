# SweepLab 听差 1.0

**SweepLab 听差 · 本机相对频响测量**：用 Android 手机和 macOS Mac 各自的内置扬声器与麦克风测量相对频响。两端离线独立运行，共用同一份 20 Hz–20 kHz ESS 扫频 WAV 与同一份 C 分析核心；测量结束后把录音、元数据和 CSV 写到用户选择的目录。双系统对照时，可把 Android 手机的原厂调音作为参照，在 Mac 上用自己的外放与麦克风测量同一条链路，再按相对曲线调 Mac，使两套设备在各自 70% 音量下听感接近——这是“大致复刻 Android 原厂调音”的实际用法，但属于整条声学链路的对齐，不等于提取或复制厂商的 DSP 参数。

## 版本与限制

- Android 8.0+，arm64-v8a 与 x86_64；macOS 11+，Apple Silicon 与 Intel 通用二进制。
- 5 轮测量、双时间参考互相关与 32 抽头 sinc 重采样、复频域反卷积、非对称 Tukey 窗、1/3 倍频程功率平均、削波/静音/时钟漂移/信噪比/离群值检查和 RMS 平均。
- 只保存数据和曲线，不写系统 EQ，不上传云端。
- 1.0 仅在 Windows 上交叉构建并完成合成录音回归；Android 和 Mac 真机安装、权限、路由、音量恢复和实测声学误差尚未验证。已知 FIR 同口径平滑的 121 点最大绝对误差约 0.0008 dB。
- 双系统对照的边界：两台设备的 70% 刻度不对应相同绝对声压；曲线混合了扬声器、机身传导、环境、麦克风与系统处理，只能用来比较两端相对形状，不能分离扬声器本身频响、反推 DSP 参数或还原绝对 SPL。

## 下载（GitHub Releases）

二进制与安装包放在 GitHub Releases，不塞进 Git 历史：

- [SweepLab v1.0 Release](https://github.com/Etercept/SweepLab/releases/tag/v1.0)
- 附件：`SweepLab-Android.apk`、`SweepLab-macOS.zip`、`SweepLab-source.zip`、`SHA256SUMS.txt`、`USAGE.md`（中文使用说明），以及 `Signing_android-cert.pem`、`Signing_apk-verify.txt`、`Signing_mac-CodeResources.plist`、`Signing_mac-signature.txt` 4 个公开校验文件

`Signing/` 里的 `android-cert.pem`、`apk-verify.txt`、`mac-CodeResources.plist`、`mac-signature.txt` 只含公钥与签名/资源摘要，可公开核对。私钥 `SweepLab.p12` 和 `Android-key-password.txt` 不进入仓库或 Release。

## 快速开始

1. 安装 APK，或在 Mac 上解压 ZIP 后把 `SweepLab.app` 拖进“应用程序”。Mac 包为临时签名，未公证；首次打开若被拦截，请按 Apple 官方说明在“系统设置 → 隐私与安全性”确认后放行。
2. 断开耳机和蓝牙音频，关闭其他播放，保持环境安静，把设备放稳。选择可写文件夹，允许麦克风权限。Android 保持前台，约 65 秒完成 5 轮；Mac 同理。
3. 打开生成的 `SweepLab-日期-时间` 目录，取 `response.csv`。比较两份主表时，优先看同频且两边 `status` 都为 `ok` 的 `relative_db`，结合 `sd_db` 判断稳定性。两台设备的 70% 音量刻度不代表相同声压。

**用 macOS 大致复刻 Android 原厂调音**：同一房间、同一摆位分别测 Android 与 Mac；把两份 `response.csv` 里同为 `ok` 的 `relative_db` 相减，得到 Mac 相对 Android 的偏差；按偏差用 Mac 的 EQ 做反向补偿后再测一轮。它复刻的是同一测量条件下两套完整链路的相对听感，不是 Android 厂商的原始滤波器系数，也不能把 Android 的绝对 SPL 搬过来。

`response.csv` 含 `frequency_hz,relative_db,transfer_db,sd_db,valid_runs,mean_snr_db,status`。`relative_db` 是减去每轮 500–2000 Hz 基准后的曲线形状；`transfer_db` 保留未归一化的数字传递增益。每点至少 3 轮有效，否则留空并标 `insufficient`。结果混合了扬声器、机身传导、环境、麦克风与系统处理，不能单独反推扬声器频响或绝对声压级。

## 构建

构建脚本假设在 Windows 下运行，并在 `work` 目录并列放置 JDK 17、Android Build Tools 35.0.0、Android Platform 35、Zig 0.14.1、rcodesign 0.29.0，详见 `work/src/README.md`。工作区需提供 NumPy、GCC 和 Python 3.12+。

```powershell
Set-Location work
$env:PYTHONUTF8='1'
python src/android/build.py
python src/mac/build.py
gcc -O3 -DTEST src/common/response.c -o build/handoff-test.exe
python src/tests/bench.py build/handoff-test.exe
python deliver.py
```

Android 发布密钥保存在本地 `outputs/Signing/SweepLab.p12`，口令在 `outputs/Android-key-password.txt`。二者已被 `.gitignore` 排除，不能提交或上传。仓库中的 APK 证书 SHA-256 为 `b496a1348020519f9624d3541363b150e30e668c3adac25446a6aec0cf227bcc`；没有原密钥时重新构建会生成新密钥，无法覆盖现有安装。

## 目录

- `outputs/`：1.0 发布产物、校验清单、签名记录和中文使用说明
- `work/src/common/`：扫频 WAV、生成器和两端共用的 `response.c`
- `work/src/android/`：Java 界面、JNI 桥接和打包脚本
- `work/src/mac/`：Objective-C 界面、AudioQueue 录放和交叉编译脚本
- `work/src/tests/`：合成录音回归
- `HANDOFF.md`：完整算法参数、验收步骤、调试边界和交接说明

测量原理参考 REW 公开的测量、时钟/窗口和 RMS 平均文档，分析代码为本项目独立实现，未内嵌 REW。
