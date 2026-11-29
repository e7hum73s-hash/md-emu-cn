# MD.emu 中文数值搜索版

已成功构建 Android APK（约 2.85 MiB），包含 ARM64 与 ARMv7，无需 Root。

[下载 APK 和对应源码压缩包](https://github.com/e7hum73s-hash/md-emu-cn/actions/runs/46222690111/artifacts/15294554825) · [成功构建记录](https://github.com/e7hum73s-hash/md-emu-cn/actions/runs/46222690111)

登录 GitHub 后下载并解压，安装其中的 `MDemu-CN-Search.apk`。

打开 MD 游戏 → 游戏操作 → 数值搜索与修改。支持 8/16/32 位整数精确搜索、再次筛选、修改和锁定。

示例：首次搜索金币 1000 → 返回游戏花到 950 → 再次筛选 950 → 点击结果修改或锁定。

仅支持 MD 卡带的 68000 主 RAM；不支持 SMS、Sega CD、加密值、BCD 或浮点数搜索。退出、重启、读档和倒带会清除搜索与锁定。

APK 已通过编译、文件校验、中文资源及 ARM64 16 KB 对齐检查。尚未完成 vivo 真机安装、中文排版、折叠屏和游戏修改效果验证。开发测试签名可能在重新构建后变化，更新前请备份存档。

包名：`org.mdemu.cnsearch`，可与原版同时安装。

APK SHA-256：`624954238fb26456afb833c89cddcd1510a3d322ae9d0934a105d522b1c304fa`

详细说明见 [使用与构建](README-使用与构建.txt)。

基于 [Rakashazi/emu-ex-plus-alpha](https://github.com/Rakashazi/emu-ex-plus-alpha)，保留上游许可证与版权声明。本项目是非官方修改版，不附带 ROM 或 BIOS。
