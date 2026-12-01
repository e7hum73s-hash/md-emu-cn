# MD.emu 连发数值搜索中文版

[下载最新 APK 和完整对应源码](https://github.com/e7hum73s-hash/md-emu-cn/actions/runs/46659543311/artifacts/15495766139)（登录 GitHub 后解压安装 APK）。

- 上排 A/B/C：普通按键。
- 下排 X/Y/Z：分别为 A/B/C 连发，按住连续触发，松开停止。
- START 在左右控制区中间，相比上一版上移约 12 mm 并增加底部间距。
- 中文界面与数值搜索、修改、锁定功能保留，无需 Root。

应用名：MD连发数值搜索中文版。独立包名 org.mdemu.cnsearch.turbo，可与旧版并存；存档需手动导入。

触屏 X/Y/Z 是连发 A/B/C，并非原生六键游戏中的独立 X/Y/Z。默认三键手柄协议；主机设置的六键开关不会改变触屏连发用途。

2026-12-01 完整 Android 编译成功，包名、中文资源、ZIP/SHA-256 完整性与 ARM64 16 KB 对齐检查通过。连发映射的编译时断言通过；实际触摸、松手停止和折叠屏排版仍需真机验证。

APK SHA-256：9be6148369033e3712204c99f131537522448f1194647bacfd1f3d63466e879b

说明见 [连发版说明](连发版说明.txt)，构建脚本为 build-linux.sh。基于 Rakashazi/emu-ex-plus-alpha，保留原版权及 GPL 许可，不附带 ROM 或 BIOS。
