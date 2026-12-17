# Ardour 9 个人定制构建（简体中文界面）

[Ardour](https://ardour.org/) 的个人定制 fork，基于上游 9.11 系列，提供 **macOS arm64** 与 **Windows x64** 两种构建，均包含完整的简体中文界面翻译。

## Windows x64 构建

基于 `master` 分支（MSVC 路线），可执行产物发布在 [GitHub Releases](https://github.com/yu-di-feng/ardour/releases)（标签如 `v9.11.104-zh`）。

### 特性

- **简体中文界面默认自动启用**：无 `LANGUAGE`/`LC_ALL`/`LANG` 环境变量时用 `LCIDToLocaleName` 检测系统语言（`gtk2_ardour/main.cc`）
- **滚轮方向统一**：所有参数控件物理向上=增大（`libs/gtkmm2ext/scroll_direction.h` 及各控件）
- **两种产物**：免安装便携版 ZIP（解压即用）与 Inno Setup 安装器（默认中文向导、开始菜单/桌面快捷方式、卸载器）

### 构建要点（MSVC + vcpkg + waf）

1. 依赖：Visual Studio 18 (MSVC x64) + vcpkg 安装 boost、glib/glibmm、cairomm、pangomm、libsndfile、curl、libarchive、liblo、taglib、vamp、libusb、rubberband、jack2、pthreads、fftw3、aubio、lv2、libxml2、cppunit、libwebsockets、portaudio、libsamplerate、serd/sord/sratom/lilv、readline 等
2. 配置：

   ```powershell
   python waf configure --prefix=<安装目录> --configdir=share --ptformat `
     --dist-target=msvc --cxx17 --optimize `
     --also-include=<vcpkg>\installed\x64-windows\include `
     --also-libdir=<vcpkg>\installed\x64-windows\lib
   ```

3. 编译与安装：`python waf build`、`python waf install`
4. 中文语言文件：`waf i18n_mo` 后用 vcpkg gettext 的 msgfmt 编译 `gtk2_ardour/po/zh.po`、`libs/ardour/po/zh.po`、`libs/gtkmm2ext/po/zh.po`、`libs/tk/ytk/po/zh.po`，部署到 `<prefix>/share/ardour9/locale/zh/LC_MESSAGES/`
5. `wscript` 已含 MSVC 适配：`-utf-8` 编译标志、CPDeviceIdentifier/ControlProtocol 符号导出、fp8_base.h 弯引号修复、luasession getopt 链接、git describe 失败时回退到存储的修订串（浅克隆/无标签仓库可用）
6. 运行 DLL：按导入表从 vcpkg `installed/x64-windows/bin` 递归补齐所需 DLL，复制到 `bin/` 与 `lib/ardour9/`
7. 安装器：产物可用 Inno Setup（ISCC）打包，脚本见 `tools/win_packaging/Ardour9-Setup.iss`（相对路径指向仓库上层的便携安装树与 dist 输出目录）
8. 自动构建：推送 `v*` 标签触发 GitHub Actions 云端构建并自动发布 Release（`.github/workflows/windows-release.yml`）

## macOS arm64 构建特性

## 本构建的特性

- **简体中文界面**：补译全部主菜单及右键菜单条目（78 条），含 Session/Edit/View/Window 等菜单、标记交互、播放列表操作、Cue 网格等；Help 菜单新增「快捷键速查表」入口（键盘快捷键窗口，按功能分组列出全部动作与快捷键）
- **中文输入法支持**（上游无此功能）：修复 GTK2 quartz 后端缺失的 IME 消费逻辑（`libs/tk/ydk/quartz/gdkevents-quartz.c`），中文/日文等输入法可在所有文本输入框（会话命名、轨道名、标记、备注等）正常输入，官方 Ardour 仅支持粘贴非拉丁文本
- **旋钮/推子细调增强**（上游无此功能）：所有参数旋钮/滑条与音量推子支持鼠标滚轮细调——上滚增、下滚减，默认步长为满量程 1%（推子约 0.5 dB），按住 Cmd/Alt 为 1/10 步长，再加精细修饰键为 1/100 步长；双击左键恢复参数默认值（音量回 0dB、声像回中央、插件参数回插件默认）
- **编辑器音轨头部重排**：音轨名称独占一行并占满头部宽度，录音/静音/独奏/播放列表/自动化/编组 6 个按钮单独排在下一行；音量拉杆移至 VU 表右侧竖向放置
- **已修复 CLI 启动崩溃**：重新编译优化版构建树并统一安装树二进制的库依赖路径（`@rpath` → `/usr/local/lib/ardour9/`）
- **DMG 安装镜像**：含 Finder 布局美化（背景图、图标定位）、附带 Jadeo.app 视频监控工具

## macOS 产物

| 产物 | 路径 |
|------|------|
| DMG 安装镜像 | `tools/osx_packaging/Ardour-9.11.79-arm64.dmg` |
| 本地安装（全局） | `/usr/local/bin/ardour9`、`/usr/local/lib/ardour9/` |
| GUI bundle | `/Applications/Ardour9.app` |

## 翻译文件

| 源文件 | 编译产物（部署名） |
|--------|-------------------|
| `gtk2_ardour/po/zh.po` | `gtk2_ardour9.mo`（主界面/菜单） |
| `libs/ardour/po/zh.po` | `ardour9.mo` |
| `libs/gtkmm2ext/po/zh.po` | `gtkmm2ext9.mo` |
| `libs/tk/ytk/po/zh.po` | `ytk9.mo` |

部署位置（两个位置都需部署）：

- `/usr/local/share/ardour9/locale/zh/LC_MESSAGES/`（全局安装版）
- `/Applications/Ardour9.app/Contents/Resources/locale/zh/LC_MESSAGES/`（bundle 版）

编译：`/opt/homebrew/bin/msgfmt --check -o gtk2_ardour9.mo gtk2_ardour/po/zh.po`

## macOS 启用翻译

Ardour 在 macOS 上默认禁用界面翻译（`libs/ardour/globals.cc` 中 `translate_by_default=false`），需启用：

```bash
printf 1 > ~/Library/Preferences/Ardour9/.translate
```

语言由 `AppleLanguages`（简体中文 → `zh_Hans_CN`）自动检测，回退到 `zh` 目录。切回英文：删除 `.translate` 文件，或将系统首选语言改为英文后重启应用。

## 构建要点（macOS / Homebrew）

1. 为 keg-only 依赖显式配置 `CPATH`、`LIBRARY_PATH`、`PKG_CONFIG_PATH`（libarchive、jpeg-turbo、glibmm@2.66、libsigc++@2、cairomm@1.14、pangomm@2.46）
2. 在 `libs/tk/ydk/wscript` 和 `libs/tk/ytk/wscript` 的 darwin 分支添加 `DISABLE_VISIBILITY` 定义，否则 Homebrew glib 的 GNUC 可见性机制会在 Mach-O 上报数千条 "aliases are not supported on darwin" 错误
3. 打包：`tools/osx_packaging/osx_build --minimal --optimize`（注意是 `--optimize`）
4. 对所有修改过依赖路径的 Mach-O 二进制执行 ad-hoc 重签名：`codesign --force --sign -`，否则 dyld 段错误无法启动
5. waf 不会自动编译 .mo（`waf i18n` 只更新 .po），需手动 `msgfmt` 编译并部署到上述 locale 目录
6. waf 需要 `python` 命令：`ln -s /opt/homebrew/bin/python3 /tmp/bin/python` 并将其目录加入 `PATH`
7. 编译环境变量脚本：`/tmp/ardour_build_env.sh`（keg-only 依赖的 `CPATH`/`LIBRARY_PATH`/`PKG_CONFIG_PATH`，重新编译前 `source`）

## 中文输入法修复说明

上游 GTK2/GTK3 的 macOS quartz 后端只实现了 ObjC 侧（`GdkQuartzView` 的 `NSTextInputClient`，写入 `tic-insert-text`/`tic-marked-text`），但 GDK 事件层从未消费这些数据，导致输入法无法介入。本构建在 `gdk_event_translate` 的 `NSKeyDown` 分支实现了消费逻辑：

- 普通按键同步调用 `interpretKeyEvents` 转发给 macOS 输入法
- 提交文本逐字符转成 keyval 事件（`gdk_unicode_to_keyval`）投递给 GTK
- 拼音预输入期间屏蔽原始字母按键
- 带 Cmd/Ctrl/Alt 修饰键的按键走原始路径，快捷键不受影响
- 鼠标点选候选字经 `_gdk_quartz_synthesize_null_key_event` 投递

## 更多文档

官方文档请见 <https://ardour.org/>，构建说明见 <https://ardour.org/development.html>。
