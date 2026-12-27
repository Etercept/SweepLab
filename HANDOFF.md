# SweepLab 听差 1.0 ｜ Agent 交接文档

**接手第一步**　先在 Android 真机跑一次完整测量，保留整个会话目录。随后在 Mac 验证现有应用包能否启动、申请麦克风权限和完成录放音。两个包均已在 Windows 上构建，尚无真机测量证据。先定位采集、导出或分析中哪一步失败，再决定改动范围。

## 1. 用户目标与范围

用户希望用 Android 手机和 Mac 各自的内置扬声器与内置麦克风测相对频响，供后续自行比较和调音。两端离线独立工作，共用一份扫频 WAV 与分析代码。软件的终点是用户选择目录中的 CSV，保留录音与元数据。用户没有要求自动 EQ、滤波器设计或云端服务。

用户明确要求参考或内嵌 REW，采用 ESS 扫频、时间参考、1/3 倍频程平滑、多次测量、重复性评估、削波和噪声检查。当前实现参考 [REW 测量说明](https://www.roomeqwizard.com/help/help_en-GB/html/makingmeasurements.html)、[时钟与窗口设置](https://www.roomeqwizard.com/help/help_en-GB/html/analysis.html)和 [RMS 平均](https://www.roomeqwizard.com/help/help_en-GB/html/graph_allspl.html)，独立编写分析核心。没有内嵌 REW，也没有做与 REW 的实录逐点对照。

**解释边界**　曲线包含扬声器、机身传导、环境反射、麦克风和系统处理的共同影响。两端的 70% 音量刻度不对应相同声压。比较时以两份主表同频且均为 `ok` 的 `relative_db` 为主，结合 `sd_db` 判断稳定性。不能据此分离扬声器本身的频响或推算绝对 SPL。

## 2. 先找到这些文件

路径均从项目根目录算起。原工作区目录名为 `2026-12-27/android-macos-wav-20hz-20khz-70`，位于 Windows 用户的 `Documents/Codex` 下。使用交接 ZIP 时，解压后的 `SweepLab/` 就是项目根目录。

| 文件或入口 | 用途 |
|---|---|
| `outputs/SweepLab-Android.apk` | Android 8.0+，arm64-v8a 和 x86_64，包名 `org.sweeplab.meter`，versionCode 1，targetSdk 35 |
| `outputs/SweepLab-macOS.zip` | macOS 11+ 通用 .app，arm64 和 x86_64，临时签名 |
| `outputs/使用说明.md` | 操作流程、CSV 字段和错误解释 |
| `outputs/SHA256SUMS.txt`、`outputs/Signing/` | 1.0 发布文件校验值、公开证书和签名记录。交接 ZIP 已排除私钥、口令 |
| `work/src/android/Main.java` | `route` 检查路由，`measure` 管理音量和焦点，`capture` 同步录放，`export` 通过系统目录选择器导出 |
| `work/src/mac/Main.m` | `setup` 检查默认内置设备并调音量，`recordOne` 用 AudioQueue 录放，`run:` 写文件并分析 |
| `work/src/common/sweep.py`、`sweep.wav` | 固定参考信号及其生成器。优先使用随包 WAV |
| `work/src/common/response.c` | 两端共用。依次看 `syncAt`、`spectrum`、`deconvolve`、`windowIR`、`measure`、`analyze` |
| `work/src/tests/bench.py`、`work/build/bench.txt` | 合成录音回归用例和原始结果 |
| `work/src/README.md`、`work/src/{android,mac}/build.py` | 工具版本、编译、打包和签名。项目使用自定义脚本，无 Gradle 或 Xcode 工程 |
| `work/deliver.py` | 发布检查和重打源码包，会覆盖已有源码 ZIP 和校验清单。原工作区中的 revise.py、smooth.py 是历史一次性修改脚本，不属于构建步骤 |

交接包内含可编辑的 `work/src`，另附未改动的 1.0 源码归档作对照。开发工具本体留在原机，换机需按 README 配置。交接包不含用户录音。

## 3. 先验收，再改代码

| 项目 | 当前证据 | 仍需确认 |
|---|---|---|
| 交付一致性 | 交接时核对原清单全部 8 项、工作源码与源码 ZIP、APK 和 .app 中的 WAV，均一致 | 修改后需重新核对 |
| Android | 重新执行 apksigner，v2、v3 均通过，APK 含两种 ABI 的 JNI 库 | 安装、JNI 加载、真机路由、音量、权限、录音、导出和恢复 |
| Mac | 两个架构的 CodeDirectory 哈希、Info.plist、签名要求和资源摘要匹配 | rcodesign 通用 verify 对空 CMS 报错。没有 Developer ID 或公证。尚未在 Mac 验证 codesign、Gatekeeper、启动及音频链路 |
| 共享分析 | 交接时重编 C 核心并重跑 10 组模拟用例，均通过。已知 FIR 同口径平滑后的 121 点最大绝对误差约 0.0008 dB，模拟 ±250 ppm 漂移估算正确 | 只说明这些合成输入通过，真机声学误差未知 |

### Android 优先验收

1. 记录型号、系统、APK 版本和当前媒体音量。断开耳机和外接音频，停止其他播放。把设备放稳，保持环境安静，避免贴耳。选择本地可写文件夹，允许麦克风权限，前台运行约 65 秒。
2. 观察媒体音量是否切到最接近 70% 的档位。核对 `session.json` 中的 `volume_before`、`volume_target`、`volume_readback`、`volume_after`、每轮 `source` 和实际输入输出 ID。实测结束后确认系统音量恢复。
3. 正常完成应有参考 WAV、5 份 take、session.json、quality.csv、repeats.csv；达到质量门槛还应有 response.csv。原始 take 预期每轮 590400 帧，约 12.3 秒。再测一次，确认未覆盖之前的会话。
4. 分别测试拒绝权限、手动停止、切后台、调整音量、导出目录不可写。检查中止提示、音量恢复、部分录音保留和“重新导出上次文件”。强制杀进程可能跳过恢复。诊断前先复制上次会话，避免下一轮覆盖重导出入口。
5. 若有故障，优先收集复现步骤、准确提示和 session.json、quality.csv。发生闪退时，在已授权连接的设备上查看对应进程日志。原始 WAV 可能含环境谈话，按需在本地使用。

### Mac 验收

在 Mac 上先解压现有 ZIP，在 .app 所在目录运行以下检查。分别记录签名完整性与系统分发策略结果，避免混为同一项。

```bash
file SweepLab.app/Contents/MacOS/SweepLab
codesign --verify --strict --verbose=2 SweepLab.app
spctl --assess --type execute --verbose=4 SweepLab.app
```

验证启动、首次权限弹窗、目录选择、内置输入输出、音量设定和恢复。检查 `session.json` 的 `restore_requested_ok`，该字段仅反映恢复请求返回值，需另外确认系统音量。若交叉编译包有问题，保留原始报错，再在安装了 Xcode 命令行工具的 Mac 上进入 `work/src` 执行 `bash mac/build-native.sh`，对比系统 SDK 构建结果。该脚本尚未在 Mac 执行。无需关闭系统安全机制。

## 4. 测量与 CSV 约定

以下是当前实现选择。5 轮、121 点、归一化基准和质控阈值均可通过实测再评估。若变更，要同步两端并记录版本，避免新旧数据混比。

- **信号**　48 kHz 单声道 PCM16，542400 帧，11.3 秒。前导静音 450 ms，5–20 kHz 参考 700 ms，静音 450 ms，20 Hz–20 kHz 指数扫频 8 秒，静音 600 ms，同一参考 700 ms，尾静音 400 ms。时间参考与主扫频走同一扬声器。WAV SHA-256 为 `74587f3bb1c3fb55ad63ff0a8ce1591aff2879b3572ad0e5df7d95c68fb6cd0d`。
- **对齐与频响**　双参考互相关估算延迟及漂移，32 抽头加窗 sinc 重采样。复频域正则化反卷积得到脉冲响应，峰前 125 ms、峰后 500 ms 使用非对称 Tukey 0.25 窗，再 FFT。以 f × 2^(±1/6) 为边界做频带功率平均，限制在 20 Hz–20 kHz。121 个对数输出点的窗口有重叠。
- **整轮筛选**　录音缺失、截断、静音、至少 4 个绝对值 ≥32760 的样本、任一参考相关峰低于 0.075、漂移绝对值大于 1500 ppm 均可触发剔除。估算信噪比 ≥10 dB 的点至少 40 个，其中 500–2000 Hz 至少 16 个。初筛通过至少 3 轮后，再剔除共同点少于 32、形状 RMS 偏差大于 4 dB 或基准偏离中位数大于 5 dB 的轮次。
- **逐点聚合**　每轮减去 500–2000 Hz 有效点的 dB 算术平均。单点 SNR 低于 10 dB 或相对中位曲线偏差大于 6 dB 时跳过。合格轮次的幅值做 RMS 平均，再转回 dB。每个点至少需要 3 轮，否则标为 `insufficient` 并留空。整张主表至少 3 轮通过且至少 24 个频点有效。

| 输出 | 诊断时看什么 |
|---|---|
| `session.json` | 时间、设备、音量、录音帧数、分析返回值。两个平台的字段略有差异 |
| `quality.csv` | 每轮状态、定时峰与漂移、底噪、削波样本数、可用点数、偏离程度。提前退出时部分数值是占位值 |
| `repeats.csv` | 5 列归一化后的单轮曲线，剔除点留空 |
| `response.csv` | `frequency_hz,relative_db,transfer_db,sd_db,valid_runs,mean_snr_db,status`，第二列比较曲线形状，第三列保留未归一化传递增益 |

**主表缺失时**　先查会话是否中止，再查 `quality.csv`。C 函数 `analyze` 返回 0–2 表示有效轮数不足，3–5 表示成功，−1 为参考 WAV 不可用，−2 为内存不足，−3 为写入问题，−4 为有效频点不足。Mac 端 −10 表示未进入分析。高频参考过弱时先检查路由和录音内容；不要直接降低阈值来强制产出曲线。

## 5. 复现和发布

在原机从项目根目录启动 PowerShell。换机时将 `$py` 指向安装了 NumPy 的 Python 3.12，并准备 GCC。下面几行只重编主机测试程序，不会重新签名。

```powershell
Set-Location work
$env:PYTHONUTF8 = '1'
$py = "$env:USERPROFILE\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
New-Item -ItemType Directory -Force build | Out-Null
gcc -O3 -DTEST src/common/response.c -o build/handoff-test.exe
if ($LASTEXITCODE -ne 0) { throw 'C build failed' }
& $py src/tests/bench.py build/handoff-test.exe
if ($LASTEXITCODE -ne 0) { throw 'Regression failed' }
```

有真实会话时，把 `sweep.wav` 和 `take-01.wav` 至 `take-05.wav` 复制到新建的空目录 `work/build/replay`，在 `work` 下运行 `.\build\handoff-test.exe build/replay`。读取标准输出的整数，不能仅看进程退出码。分析器会写 CSV，复跑时使用新的空目录，以免旧主表造成误判。只接受应用自身的固定 44 字节头 PCM WAV，避免先用编辑器重存。

如需重新发版，先备份现有输出，在 `work` 下按需执行。Windows 原机构建曾因 Zig 缓存重命名受沙箱限制，需要正常的构建目录写权限。

```powershell
$env:ZIG_GLOBAL_CACHE_DIR = "$PWD\build\cache"
$env:ZIG_LOCAL_CACHE_DIR = "$PWD\build\cache2"
& $py src/android/build.py
& $py src/mac/build.py
```

发布前重新跑回归，将成功的本轮日志保存到 `build/bench.txt`，再执行 `& $py deliver.py`。该脚本读取既有测试日志，不会主动跑测试。请在独立发布目录中操作，避免将交接资料或其他无关文件纳入新清单。

**签名与兼容性**　原机 Android 发布别名为 `sweeplab`，证书 SHA-256 为 `b496a1348020519f9624d3541363b150e30e668c3adac25446a6aec0cf227bcc`。脚本在没有原密钥时会生成新密钥。交接包默认重编的 APK 无法覆盖原签名应用。需要升级时保留包名、使用原密钥并递增 versionCode。只在受信任的签名环境中使用原密钥，禁止将私钥或口令写入源码、日志或共享归档。

**维护注意**　扫频长度和各段偏移在 `sweep.py`、`response.c`、`Main.java` 与 `Main.m` 中有硬编码。改 WAV 时同步检查帧数、读取字节数、参考位置、录放超时和 FFT 容量。Mac 跨编译依赖手写 ABI 声明，遇到系统接口问题优先对照原生 SDK。接手后请区分“模拟测试通过”“包校验通过”“真机采集通过”，分别报告所用机型、系统版本和证据。
