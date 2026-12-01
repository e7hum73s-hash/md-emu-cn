连发更新：上排普通 ABC，下排 XYZ 分别连发 ABC，START 上移约 12 mm。
本版独立安装，与旧版并存，存档需手动导入。

MD 数值搜索中文版 — 已生成 APK

状态
GitHub Actions 完整 Android 编译、链接和打包成功，产物约 2.85 MiB，包含 ARM64 与 ARMv7。
源码补丁测试、C++ 搜索核心测试、APK 与下载文件校验均通过。
已确认独立包名、中文应用名资源、搜索界面文字和 ARM64 16 KB 内存页对齐。
尚未验证手机实际安装、中文显示、触摸操作、折叠屏或 vivo 游戏运行效果。
下载：https://github.com/e7hum73s-hash/md-emu-cn/actions/runs/46659543311/artifacts/15495766139
构建记录：https://github.com/e7hum73s-hash/md-emu-cn/actions/runs/46659543311

已实现的源码功能
1. 游戏操作菜单新增“数值搜索与修改”。
2. 8、16、32 位无符号整数；十进制或 0x 十六进制输入。
3. 首次搜索、按新值继续筛选、每页 64 条结果。
4. 单次修改、设置并锁定、解除单项或全部锁定；最多 256 个锁定项。
5. MD 大端内存地址与内部交换字节布局之间的转换。
6. 地址边界、输入溢出、重叠锁定检查。
7. 在重启、关闭、换游戏、载入即时存档或倒带时清理搜索及锁定。
8. 538 条中文词条，覆盖所检查界面源码中的 697 处文字引用，涉及主菜单、设置、存档、金手指、文件选择和提示。

使用范围
第一版仅支持 MD 卡带游戏的 68000 主内存（0xFF0000～0xFFFFFF）。
SMS、Sega CD、浮点数、加密数值、BCD 编码及额外芯片内存不在本版搜索范围。
数值搜索与锁定只保存在当前会话，退出后不自动保存；原有金手指功能保留。
已启用的原有金手指可能覆盖同一地址，请避免冲突。
全中文目标为应用自有界面；游戏内容、文件名、设备名称、系统文件选择器及技术标准名称不会被翻译。
独立包名 org.mdemu.cnsearch.turbo，应用名“MD连发数值搜索中文版”，便于与原版并存。
原版存档不会自动导入，后续测试前请从原版导出备份。

试用操作
打开自己的 MD 游戏 → 游戏操作 → 数值搜索与修改。
先选数值类型，例如金币 1000 选 16 位 → 首次搜索 1000。
返回游戏，花费后剩 950 → 再次筛选 950。
重复筛选后点击结果 → 修改数值，或者设置并锁定。
如果一直没有结果，尝试其他位宽；游戏显示值也可能经过编码或换算。

工程结构
overlay/               修改后的源码文件及新增搜索代码
manifest.json          固定上游版本和逐文件 SHA-256
zh-CN.json             中文词条表（源码已经应用翻译）
translation-report.json 词条应用记录
apply.py               校验并应用源码；拒绝错误版本及覆盖用户修改
changes.patch          便于审查的统一差异文件
tests/                 原生 C++ 搜索核心测试
build-linux.sh         Linux 上的完整 APK 构建脚本
.github/workflows/build.yml  GitHub Actions 构建流程
VALIDATION.txt         已执行检查与未执行检查
COPYING.GPL            GPL 许可

GitHub Actions 构建（已成功运行）
1. 创建自己的仓库，将本工程目录内的文件上传到仓库根目录。
   必须包含隐藏目录 .github；不要只上传压缩包。
2. main/master 分支首次推送会触发构建，也可在 Actions 中手动运行
   “MDemu Chinese RAM Search”。
3. 构建成功后下载 MDemu-CN-Search 产物，其中包含 APK、完整对应源码及校验值。
4. APK 使用开发测试签名；每次运行生成的签名可能不同。若不能覆盖安装，
   请先导出存档；不要为了安装新包而直接删除唯一存档。
5. 本次已修复旧 SDK 工具包和生成目录竞态问题；ARM 依赖采用缓存加快后续构建。

本地 Linux 构建（同一脚本已在 GitHub Linux 环境运行成功）
参照上游文档安装 JDK 21、CMake >= 4.1、Android SDK 36、
NDK r30-beta1 和工作流列出的编译依赖。设置 ANDROID_HOME 与 ANDROID_NDK_PATH。
在工程根目录执行：bash build-linux.sh
脚本会获取固定版本的完整上游源码，校验并应用补丁，测试后编译安卓应用。
输出目录为 dist/。
仅运行核心测试：bash tests/run.sh

来源与许可
上游： https://github.com/Rakashazi/emu-ex-plus-alpha
固定提交： 1c12fac5ce49badaadff2e2f210dcc30b89f4943
原作者与原有版权声明保留。本项目是非官方修改版。
扩展代码采用 GPL-3.0-or-later；上游及第三方组件保留各自许可。
发布 APK 时需要同时提供完整对应源码及构建材料。构建脚本会打包该源码。
本包不包含任何游戏 ROM 或主机 BIOS。
