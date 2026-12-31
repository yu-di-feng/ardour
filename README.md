---
font: 宋体
fontSize: 16.0
lineSpacing: 1.5
firstLineIndent: true
---
# Ardour 9 个人定制构建（简体中文界面）

[Ardour](https://ardour.org/) 的个人定制 fork，基于上游 9.11 系列，提供 **macOS arm64** 与 **Windows x64** 两种构建，均包含完整的简体中文界面翻译。产物发布在 [GitHub Releases](https://github.com/yu-di-feng/ardour/releases)。

## 下载（最新版本 v9.11.230-zh）

| 平台 | 文件 | 版本 |
|------|------|------|
| macOS arm64 (Apple Silicon) | `Ardour-9.11.230-arm64.dmg` | 9.11.230 |
| Windows x64（安装器） | `Ardour9-9.11.206-Windows-x64-Setup.exe` | 9.11.206 |

> \* 版本号 = 上游 `9.11` 标签之后的提交数（完整克隆 + 上游标签，`git describe` 自动推导）。本机构建需先 `git fetch --unshallow` 并拉取上游 `9.11` 标签、删除本地 fork 标签（`git config remote.origin.tagOpt --no-tags` 防止自动跟随）。macOS 与 Windows 版本随各自发布节奏演进，macOS 更新提示只认含 DMG 的 Release，Windows 只认含安装器 EXE 的 Release。

## 修改功能一览（按项目分类）

### 一、界面汉化

| 功能 | 说明 | 主要代码位置 |
|------|------|-------------|
| 全量 UI 汉化 | gtk2_ardour 1369 条、libardour 360 条、gtkmm2ext/ytk 全部条目，仅保留人名等专有名词 | `*/po/zh.po` |
| 主菜单/右键菜单补译 | Session/Edit/View/Window 等菜单 78 条，含标记交互、播放列表、Cue 网格 | `gtk2_ardour/*_actions.cc`、`ardour.menus.in` |
| 语言选择页签 | 首选项 → 常规下第二个页签，可选界面语言 | 首选项对话框 |
| Windows 语言自动检测 | 无环境变量时用 `LCIDToLocaleName` 检测系统语言 | `gtk2_ardour/main.cc` |
| 启动检查更新 | 启动后查询本仓库 GitHub Releases，仅当新版本包含**本平台产物**（macOS 认 DMG，Windows 认安装器 EXE）时弹窗提示，其它平台的更新不通知；版本号比较兼容 tag 与本地构建两种形式，点击可打开下载页 | `gtk2_ardour/fork_update_check.cc` |
| 快捷键速查表 | Help 菜单新增入口，按功能分组列出全部动作与快捷键 | `gtk2_ardour/ardour_ui_*.cc` |

### 二、无障碍（ATK 标签与键盘焦点）

| 功能 | 说明 | 主要代码位置 |
|------|------|-------------|
| tooltip → ATK 桥接 | 所有设置 tooltip 的控件同步写入 accessible name/description，自动剥离 Pango 标记 | `libs/gtkmm2ext/gtk_ui.cc` |
| 按钮文本 → ATK name | ArdourButton realize 时把可见文本设为无障碍名称，文本变化时同步更新 | `libs/widgets/ardour_button.cc` |
| 图标按钮标签回退 | 63 种矢量图标内置中文名称（录音、播放、停止、旁通插件等），纯图标无 tooltip 按钮也可朗读 | `libs/widgets/ardour_button.cc` |
| 动作标签回退 | 有关联动作的按钮用动作标签（剥离上下文前缀/快捷键下划线）作为无障碍名称 | `libs/widgets/ardour_button.cc` |
| 键盘焦点环可见 | 焦点环改为 2px 全不透明绘制，深色主题下 Tab 键盘操作的焦点位置清晰可见 | `libs/clearlooks-newer/clearlooks_style.c` |

### 三、鼠标滚轮与交互定制

| 功能 | 说明 | 主要代码位置 |
|------|------|-------------|
| 参数滚轮方向统一 | 所有参数控件物理上滚=增大、下滚=减少，自动适配系统"自然滚动"设置 | `libs/gtkmm2ext/scroll_direction.h` |
| 覆盖的控件 | 旋钮（ArdourCtrlBase）、推子、Spinner/Display、单声道/立体声/2D 声像、快门速度、点按音量、AudioClock、MIDI 音色、RTA | 各控件 `on_scroll_event` |
| 编辑区修饰键重映射 | Shift+滚轮=音轨高度（上宽下窄）、水平滚动（移动视窗）：macOS Command / Windows Alt+滚轮、水平缩放：macOS Option / Windows Ctrl+滚轮 | `libs/gtkmm2ext/keyboard.cc` |
| 会话搜索 | 打开/最近会话对话框各页签顶部搜索框，输入工程名部分文字实时筛选（名称/路径，大小写不敏感） | `gtk2_ardour/session_dialog.cc` |
| 内部编辑滚轮调电平 | 内部编辑模式（E）悬停/选中增益控制点，滚轮=±0.1dB（Option=0.01dB），浮窗实时显示数值 | `gtk2_ardour/editor_canvas_events.cc` |
| 内部编辑滚轮移动控制点 | macOS Cmd+Ctrl+滚轮在编辑区任意位置水平移动选中控制点（电平不变，100ms/步，Option=10ms），事件被吞掉不触发窗口滚动 | `gtk2_ardour/editor_canvas_events.cc` |
| 内部编辑禁止新增控制点 | 内部编辑模式点击增益线/自动化线不再创建控制点，仅描绘模式（D）可新增 | `gtk2_ardour/editor_mouse.cc` |
| 滚轮细调 | 旋钮 1% 满量程每格，Cmd/Alt 为 1/10、1/100 步长 | `libs/widgets/ardour_ctrl_base.cc` |
| 双击复位默认值 | 音量回 0dB、声像回中央、插件参数回默认 | 各控件 |
| 旋钮参数浮窗上移 | 修剪等旋钮悬停时参数浮窗显示在旋钮上方，不被鼠标遮挡（贴屏幕顶部自动回落下方） | `libs/gtkmm2ext/persistent_tooltip.cc` |
| AU 插件滚轮统一 | AudioUnit 插件窗口滚轮方向与全程序规范一致（物理上滚=增大），自动适配系统"自然滚动"设置 | `gtk2_ardour/au_pluginui.mm` |

### 四、输入法与平台支持

| 功能 | 说明 | 主要代码位置 |
|------|------|-------------|
| macOS 中文输入法 | 修复 GTK2 quartz 后端 IME 消费逻辑，拼音等输入法可在所有文本框输入（上游仅支持粘贴非拉丁文本） | `libs/tk/ydk/quartz/gdkevents-quartz.c` |
| Windows x64 构建 | MSVC + vcpkg 路线，由 Windows 环境本地编译打包并提交 | `tools/win_packaging/` |
| Windows 安装器 | Setup.exe 安装器由 Windows 环境单独打包，CI 不再构建 Inno Setup | `tools/win_packaging/Ardour9-Setup.iss` |
| DMG 内置签名 | macOS 安装包出厂即含完整 ad-hoc 签名与 brotli 依赖修复，拖装即用 | `tools/osx_packaging/` |

### 五、默认值与界面布局

| 功能 | 说明 | 主要代码位置 |
|------|------|-------------|
| 波形形状默认"传统的" | 首选项 → 外观 → 波形形状 | `gtk2_ardour/ui_config_vars.inc.h` |
| 波形比例默认"线性" | 首选项 → 外观 → 波形比例 | `gtk2_ardour/ui_config_vars.inc.h` |
| 音轨头部重排 | 名称独占一行，录音/静音/独奏/播放列表/自动化/编组单独一行，音量拉杆竖放 | `gtk2_ardour/time_axis_view*.cc` |
| 拖动阻尼 | 保持原生线性跟手，不引入渐进加速 | （曾试验后移除） |
| 音轨锁止按钮 | 音轨头部第一按钮，锁定后该音轨区域不可编辑、不可录音、推子/静音/独奏/自动化不可改动，随 session 保存恢复 | `gtk2_ardour/route_time_axis.cc`、`libs/ardour/route.cc` |
| 区域增益参考线 | 内部编辑模式下绘制的电平调整线，退出后以黄色只读线条保留在区域上供参考 | `gtk2_ardour/audio_region_view.cc` |
| 电平表刻度线 | 音轨头部与调音台电平表绘制 0/-3/-10 dBFS 刻度线（Peak0dB/Peak/VU 表型），有刻度时关闭局部重绘以保持刻度完整 | `libs/widgets/fastmeter.cc`、`gtk2_ardour/level_meter.cc` |
| 音轨头 VU 电平表 | 编辑器音轨头部电平表改为绿（-10dB 以下，-20dB 以下深绿）/黄（-10~-3dB）/红（-3dBFS 以上）三区纯色 + -20/-10/-3/0 dBFS 无字符刻度的 VU 风格；调音台不受影响 | `gtk2_ardour/level_meter.cc`、`route_time_axis.cc` |
| 按钮快捷键提示 | 按钮 tooltip 自动追加所属快捷键（三层查找：控件层级 BindingSet → 全部静态 Binding 集合 → GTK AccelMap），鼠标模式按钮（描绘 D、内部编辑 E、吸附切换 4）等均可显示 | `libs/gtkmm2ext/gtk_ui.cc`、`gtk2_ardour/editing_context.cc` |
| 调音台电平表高度可调 | 调音台条电平表与推子间的拖拽条可上下拖动调整电平表高度，记入配置 `mixer-meter-height` | `gtk2_ardour/gain_meter.h/.cc`、`ui_config_vars.inc.h` |
| 菜单快捷键显示 | 主菜单及所有动作驱动的菜单（含右键菜单、动态子菜单）各功能项右侧显示对应快捷键（如 ⌘E、Tab），借用 GTK AccelMap 仅显示不激活，不会干扰文本输入 | `libs/gtkmm2ext/bindings.cc`、`actions.cc` |
| 默认电平表设置 | 新建音轨/总线默认表点为"输出"，主控/音轨/总线默认表型为"峰值（0dBFS）" | `libs/ardour/route.cc`、`libs/ardour/ardour/rc_configuration_vars.inc.h` |
| 内部编辑单音轨限制 | 内部编辑模式仅对单条音轨内的选区生效，跨音轨选择时自动限制 | `gtk2_ardour/editor_selection.cc` |

### 六、导出与导入

| 功能 | 说明 | 主要代码位置 |
|------|------|-------------|
| 导出快捷键 | 导出会话改为 ⌘E（原 Ctrl+E），快速导出取消快捷键 | `gtk2_ardour/ardour.keys.in` |
| 仅分析主菜单项 | Session 菜单新增「仅分析...」，⌘⌥B 直达：打开导出对话框并预置为分析模式，主按钮变为「分析」，执行后弹出分析报告 | `gtk2_ardour/export_dialog.*`、`editor_export_audio.cc` |
| 导入预览波形面板 | 导入对话框选中文件立即显示完整波形；空格播放/暂停；播放指针随时可拖动（未播放时拖动后按空格从该处开始播放）；按 **I / O** 键在播放位置标记入/出点（波形高亮区段），导入时自动只导入标记区段（无损格式逐字节复制，压缩格式重编码），应用于每个选中的文件，未标记则导入整段；双击音频或按回车直接上音轨 | `gtk2_ardour/sfdb_ui.*` |
| 中文文件名波形修复 | macOS 中文系统下 CoreFoundation 返回的 locale 标识符无字符集后缀（`zh_CN`），被解析为 ASCII 字符集，导致含中文文件名的音频在导入预览中不显示波形（glib 字符串转换抛异常）。启动时强制补 `.UTF-8` 后缀 | `gtk2_ardour/cocoacarbon.mm`、`main.cc` |
| 导出默认选项 | 文件名组件默认「会话名称」、时间跨度名称默认不勾选、日期默认 YYYYMMDD、时间默认 HHMM、「分析已导出的音频」默认勾选（仅影响无已保存导出配置的新会话） | `libs/ardour/export_filename.cc`、`libs/ardour/export_format_specification.cc` |
| 启动画面版本号 | 启动 Logo 右下角显示程序版本号 | `gtk2_ardour/splash.cc` |
| Ogg OPUS 导出 | 导出对话框支持 Opus 格式，码率档 64/128/192/256 kb/s/声道；修复上游码率选择实际无效的问题（libsndfile opus 后端不处理原命令，改用 COMPRESSION_LEVEL 使档位生效） | `libs/ardour/export_formats.cc`、`export_graph_builder.cc` |
| Opus 编解码 | libopus 使用本人修复版源码（[yu-di-feng/AudioCodecs](https://github.com/yu-di-feng/AudioCodecs)）构建，打包时替换官方版本，含完整编码器 | `opus/`（AudioCodecs 仓库） |
| Opus 版权声明 | About 对话框许可页附 Ogg Opus BSD 版权声明，bundle 内附完整 COPYING（`Resources/doc/opus-COPYING.txt`） | `gtk2_ardour/about.cc` |
| 跳过缺失文件彻底剔除 | 打开含缺失音频文件的工程选「跳过」后，不再生成静音占位源，而是把缺失源及引用它的全部区域（Regions 段、播放列表、未用播放列表、复合区域嵌套副本）从工程中剔除；保存后项目不再包含缺失引用，重新打开不会重复提示，日志列出被剔除的区域 | `libs/ardour/session_state.cc`（v9.11.201） |

## Windows x64 构建要点（MSVC + vcpkg + waf）

1. 依赖：Visual Studio 18 (MSVC x64) + vcpkg 安装 boost、glib/glibmm、cairomm、pangomm、libsndfile、curl、libarchive、liblo、taglib、vamp、libusb、rubberband、jack2、pthreads、fftw3、aubio、lv2、libxml2、cppunit、libwebsockets、portaudio、libsamplerate、serd/sord/sratom/lilv、readline 等
2. 配置：

   ```powershell
   python waf configure --prefix=<安装目录> --configdir=share --ptformat `
     --dist-target=msvc --cxx17 --optimize `
     --also-include=<vcpkg>\installed\x64-windows\include `
     --also-libdir=<vcpkg>\installed\x64-windows\lib
   ```

3. 编译与安装：`python waf build`、`python waf install`
4. 中文语言文件：`waf i18n_mo` 后用 vcpkg gettext 的 msgfmt 编译四个 `zh.po`，部署到 `<prefix>/share/ardour9/locale/zh/LC_MESSAGES/`
5. `wscript` 已含 MSVC 适配：`-utf-8` 编译标志、CPDeviceIdentifier/ControlProtocol 符号导出、fp8_base.h 弯引号修复、luasession getopt 链接、git describe 失败时回退到存储的修订串
6. 运行 DLL：按导入表从 vcpkg `installed/x64-windows/bin` 递归补齐所需 DLL，复制到 `bin/` 与 `lib/ardour9/`
7. 自动构建：Windows 构建与打包由 Windows 环境本地完成（曾使用 GitHub Actions 云端构建，该 workflow 已移除）

## macOS 产物

| 产物 | 路径 |
|------|------|
| DMG 安装镜像 | `tools/osx_packaging/Ardour-<版本>-arm64.dmg` |
| 本地安装（全局） | `/usr/local/bin/ardour9`、`/usr/local/lib/ardour9/` |
| GUI bundle | `/Applications/Ardour9.app` |

## 翻译文件

| 源文件 | 编译产物（部署名） |
|--------|-------------------|
| `gtk2_ardour/po/zh.po` | `gtk2_ardour9.mo`（主界面/菜单） |
| `libs/ardour/po/zh.po` | `ardour9.mo` |
| `libs/gtkmm2ext/po/zh.po` | `gtkmm2ext9.mo` |
| `libs/tk/ytk/po/zh.po` | `ytk9.mo` |

编译：`msgfmt --check -o gtk2_ardour9.mo gtk2_ardour/po/zh.po`

macOS 翻译默认关闭（`libs/ardour/globals.cc` 中 `translate_by_default=false`），启用：

```bash
printf 1 > ~/Library/Preferences/Ardour9/.translate
```

## macOS 启用翻译

语言由 `AppleLanguages`（简体中文 → `zh_Hans_CN`）自动检测，回退到 `zh` 目录。切回英文：删除 `.translate` 文件，或将系统首选语言改为英文后重启应用。

## 构建要点（macOS / Homebrew）

1. 为 keg-only 依赖显式配置 `CPATH`、`LIBRARY_PATH`、`PKG_CONFIG_PATH`（libarchive、jpeg-turbo、glibmm@2.66、libsigc++@2、cairomm@1.14、pangomm@2.46）
2. 在 `libs/tk/ydk/wscript` 和 `libs/tk/ytk/wscript` 的 darwin 分支添加 `DISABLE_VISIBILITY` 定义，否则 Homebrew glib 的 GNUC 可见性机制会在 Mach-O 上报数千条 "aliases are not supported on darwin" 错误
3. 打包：`tools/osx_packaging/osx_build --minimal --optimize`（注意是 `--optimize`）
4. DMG ad-hoc 签名：`osx_build` 无签名凭据时自动对包内全部 Mach-O 逐文件 ad-hoc 签名（禁止 `codesign --deep`，验证能过但内核运行时会杀进程）；`Contents/MacOS` 下的会话工具为 shell 脚本，不做 bundle 级签名，否则 bundle 签名必然损坏导致运行时 "Invalid Page" 崩溃
5. brotli 依赖：将 `libbrotlicommon.1.dylib` 补入 `Contents/lib/`，并用 `install_name_tool` 改写 `libbrotlidec` 的引用为 `@executable_path/../lib/`
6. waf 不会自动编译 .mo（`waf i18n` 只更新 .po），需手动 `msgfmt` 编译并部署到 locale 目录
7. waf 需要 `python` 命令：`ln -s /opt/homebrew/bin/python3 /tmp/bin/python` 并将其目录加入 `PATH`

## 更多文档

官方文档请见 <https://ardour.org/>，构建说明见 <https://ardour.org/development.html>。

