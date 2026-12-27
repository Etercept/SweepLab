# SweepLab GitHub 发布交接

## 当前状态

- 本地项目：`D:\Projects\sound\SweepLab`
- 公开仓库：https://github.com/Etercept/SweepLab（`main` 分支）
- 仓库远端最新提交：`6b52b87faea759cc6ffb75ca234844b5caaa0969`（Update README release asset names）
- 本地最新提交：`8603a1d`（内容与远端 README 一致，但 hash 不同；因为本次直连 git push 多次被重置，远端文件是用 GitHub Contents API 写入的）
- 远端仓库共 28 个文件，只含源码、文档、中文使用说明和 `outputs/Signing/` 4 个公开签名校验文件；`.p12`、口令和 3 个二进制压缩/安装包均不在 Git 历史里
- Release：https://github.com/Etercept/SweepLab/releases/tag/v1.0（release id 499615269，已发布，非 draft/prerelease，目标为 `main`）

## Release v1.0 附件（全部已上传）

| 附件名 | 大小 | 来源 |
|---|---|---|
| `SweepLab-Android.apk` | 828069 | `outputs/SweepLab-Android.apk` |
| `SweepLab-macOS.zip` | 942024 | `outputs/SweepLab-macOS.zip` |
| `SweepLab-source.zip` | 933324 | `outputs/SweepLab-source.zip` |
| `USAGE.md` | 6984 | `outputs/使用说明.md`（Release 附件改名为 `USAGE.md`，避免中文文件名上传问题） |
| `SHA256SUMS.txt` | 718 | `outputs/SHA256SUMS.txt` |
| `Signing_android-cert.pem` | 1438 | `outputs/Signing/android-cert.pem` |
| `Signing_apk-verify.txt` | 963 | `outputs/Signing/apk-verify.txt` |
| `Signing_mac-CodeResources.plist` | 2672 | `outputs/Signing/mac-CodeResources.plist` |
| `Signing_mac-signature.txt` | 4025 | `outputs/Signing/mac-signature.txt` |

3 个二进制附件已用 HEAD 请求确认 HTTP 200 且 Content-Length 与上表一致。

## 认证与网络注意事项

- GitHub CLI 在 `%TEMP%\sweeplab-gh\bin\gh.exe`，登录账号 `Etercept`（id 245540457）。`gh auth setup-git` 已把 credential helper 配成该 gh 和 `gh auth git-credential`。
- 当前会话里用过的 OAuth token 是临时值，不要写死到任何脚本或文档。新 agent 先跑 `gh auth status`，未登录则执行 `gh auth login --hostname github.com --git-protocol https --web --clipboard`，或让用户完成设备码登录。
- 该机器对 `github.com:443` 的直连不稳定：`git push/fetch/ls-remote` 常见 `Recv failure: Connection was reset` 或 20 秒连接超时；`api.github.com`、`uploads.github.com` 一般可用。实测解析到 20.205.243.166、140.82.112.3 等 IP 有时能握手但 HTTP 请求仍被重置。
- 因此本次所有仓库写入都走 GitHub REST API：
  - 初始空仓库先用 `PUT /repos/Etercept/SweepLab/contents/.gitignore` 建立 `main`
  - 其余 27 个文件用 `POST /git/blobs`（base64）逐个建 blob，再 `POST /git/trees`、`POST /git/commits`，最后 `PATCH /git/refs/heads/main`（force=true）
  - README 后续修改用 `PUT /repos/Etercept/SweepLab/contents/README.md`（带现有 `sha`）
  - Release 用 `POST /repos/.../releases`，附件用 `POST https://uploads.github.com/repos/.../releases/<id>/assets?name=...`，`Content-Type: application/octet-stream`
- Release Asset 名称会规避 `/`；`使用说明.md` 上传后曾显示为 `default.md`，已删除并改用 `USAGE.md`。不要把附件名改回带斜杠或纯中文。

## 发布策略与密钥处理

- `outputs/Signing/` 里只有公开材料可发布：`android-cert.pem`（公钥）、`apk-verify.txt`、`mac-CodeResources.plist`、`mac-signature.txt`。它们已进入 Git 仓库，也在 Release 附件中。
- 绝不提交/上传：`outputs/Signing/SweepLab.p12`、`outputs/Android-key-password.txt`、`outputs/Signing/Android-key-password.txt`。它们本机当前也不在目录里；`.gitignore` 已显式排除。
- `.gitignore` 还排除了三个大二进制：`outputs/SweepLab-Android.apk`、`outputs/SweepLab-macOS.zip`、`outputs/SweepLab-source.zip`。二进制只通过 Releases 分发。
- 不要用 `git push --force` 改写远端或回退 Release；后续更新优先追加新 tag（例如 `v1.1`），保留 v1.0。

## README / Release 文案已写明的产品定位

- 项目名：**SweepLab 听差 · 本机相对频响测量**，适用于 Android 与 macOS 双系统。
- 双端各自用内置扬声器和内置麦克风离线测量；共用同一份 20 Hz–20 kHz ESS 扫频 WAV 和同一份 C 分析核心。
- 定位包含：在相同房间分别测 Android 与 Mac，比较两份 `response.csv` 中同频且 `status=ok` 的 `relative_db`，按差值在 Mac 端做 EQ 反向补偿，从而在 macOS 上大致复刻 Android 原厂调音的听感。
- 已明确限制：这是整条声学链路的对齐，不是提取/复制 Android 厂商 DSP 参数；70% 音量刻度不代表相同绝对 SPL；曲线混合扬声器、机身传导、环境、麦克风和系统处理。
- 1.0 仅完成 Windows 交叉构建和合成录音回归（`work/build/bench.txt` 为 PASS），Android/Mac 真机安装、权限、路由、音量恢复和实测声学误差尚未验证；Mac 包为 ad-hoc 临时签名、未公证。

## 本地校验结果

- Release 前核对 `outputs/SHA256SUMS.txt` 全部 8 项 SHA-256 一致。
- `work/src/common/sweep.wav` SHA-256：`74587f3bb1c3fb55ad63ff0a8ce1591aff2879b3572ad0e5df7d95c68fb6cd0d`。
- 本地 `git status` 干净；`git ls-files` 共 28 个文件；`git check-ignore` 命中 3 个二进制。
- 远端 `main` 递归 tree 共 28 个 blob，没有 `.apk/.zip/.p12` 或 `password` 路径。

## 本地未跟踪/临时信息

- `outputs/` 下仍保留本地发布产物和公开签名文件，`SweepLab-Android.apk`、`SweepLab-macOS.zip`、`SweepLab-source.zip` 被忽略但仍可用于重新上传。
- 本机 `HANDOFF.md` 是原项目交接文档（算法、验收、构建），不要用本文件替代它。
- GitHub CLI 安装在 `%TEMP%\sweeplab-gh`，如临时目录被清理，可从 GitHub CLI Releases 重新下载 2.108.0 的 `gh_2.108.0_windows_amd64.zip` 解压使用，或直接使用 REST API + 用户提供的 token。

## 下一步可做（非本次已完成事项）

1. 在 Mac 上验证 zip 解压后 `SweepLab.app` 启动、麦克风权限、内置输入输出和音量恢复；验证前不要把“未验证”改写成“已通过”。
2. 在 Android 真机复测安装、JNI、录音、导出和恢复。
3. 只有需要新版本时才递增版本、重新构建并创建新 Release；不要覆盖 v1.0 附件。
