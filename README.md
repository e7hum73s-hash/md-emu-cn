# MD.emu 原生六键与组合键数值搜索中文版

[下载最新 APK 和完整对应源码](https://github.com/e7hum73s-hash/md-emu-cn/actions/runs/46899178402/artifacts/15615960735)（登录 GitHub 后解压安装 APK）。

2026-12-02 完整 ARM64/ARMv7 构建成功；APK 校验值、中文资源、组合键图标、对应源码及 ARM64 16 KB 对齐检查通过。

- 上排 A/B/C，下排原生独立 X/Y/Z，默认启用六键手柄。
- 中间 START 上移；其上方增加 START+XYZ 组合键。
- 按住组合键同时按住 START、X、Y、Z，松开一起释放；单独仍按住的键继续保持。
- 中文界面与数值搜索、修改、锁定功能保留，无需 Root。
- 主机设置 → 按键反馈（检查触摸）：可显示收到的按键名及当前三键/六键设备类型，默认关闭。

应用名：MD原生六键数值搜索中文版。独立包名 org.mdemu.cnsearch.nativepad，可与旧版并存；存档需手动导入。

X/Y/Z 以及组合键是否执行游戏动作，取决于游戏是否识别这些原生输入。按键反馈可以帮助区分触摸输入与游戏功能。手机实际触摸和折叠屏排版尚需真机验证。

已通过本地真实 MD 手柄核心协议测试：原生 XYZ、START+XYZ 同时输入、释放、交叠按住和三键手柄对照。说明见 [原生六键说明](原生六键说明.txt)。

构建脚本为 build-linux.sh，组合键图标生成代码为 assets/build-controller-overlay.py。基于 Rakashazi/emu-ex-plus-alpha，保留原版权及 GPL 许可，不附带 ROM 或 BIOS。

APK SHA-256：e223d64c91d75723c6bdfb33021bdd4433b9ac6b216b9daa2fdbf11061d0dfa8
