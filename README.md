# PowerTray

Windows 电源档位切换器：一个 86 KB 的原生程序，三套可自定义的电源配置，热键一键切换。

![设置面板](docs/panel.png)

- 一键切换「游戏档 / 外出档 / 常规档」
- 每个档位可自定义：屏幕刷新率、CPU 睿频策略、最大/最小处理器状态、Windows 电源模式
- 常驻托盘图标，切换时右下角弹出轻量提示卡片
- 安装、卸载、状态查询全部由 exe 自己完成，零脚本依赖
- 常驻内存约 1 MB，CPU 占用 0

## 为什么做这个

笔记本上「打游戏要性能、带出门要续航」是天然矛盾的。Windows 自带的电源计划切换很笨重：
要进设置翻多层菜单，而且刷新率、睿频策略这些散落在不同地方。

PowerTray 把它们打包成几个档位，切换只要一个热键。

## 默认档位（推荐配置）

| 档位 | 刷新率 | 睿频策略 | 最大处理器状态 | 电源模式 |
|---|---|---|---|---|
| 游戏档 | 120 Hz | 激进 | 100% | 最佳性能 |
| 外出档 | 60 Hz | 高效（省电） | 99%（关睿频） | 最佳能效 |
| 常规档 | 120 Hz | 激进 | 100% | 平衡 |

这些都是默认值，设置面板里可以按自己的机器改。

## 热键

| 热键 | 作用 |
|---|---|
| `Ctrl + Alt + B` | 循环切换 常规 → 游戏 → 外出 → 常规 |
| `Ctrl + Alt + M` | 显示当前档位 |
| `Ctrl + Alt + 1 / 2 / 3` | 直接切到 游戏 / 外出 / 常规 |

热键由程序用 `RegisterHotKey` 注册，**不依赖任何快捷方式**——项目里没有 .lnk，
把 exe 复制到哪、叫什么名字都不影响热键。

## 安装

把 `PowerTray.exe` 和 `config.ini` 放在同一个目录，然后在终端里执行：

    PowerTray.exe --install

程序会自己弹出一次 UAC 提权，之后完成全部注册并启动托盘。

    PowerTray.exe --install     安装：注册计划任务 + 启动托盘
    PowerTray.exe --status      查看安装状态
    PowerTray.exe --uninstall   卸载：删除计划任务 + 关闭托盘

`--install` 会创建 4 个计划任务：

- `PowerTray-Apply-Game` / `PowerTray-Apply-Battery` / `PowerTray-Apply-Normal`
  —— 以最高权限执行真正的电源写入
- `PowerTray-Tray` —— 登录时启动托盘（普通权限）

> 为什么用计划任务：写电源策略必须管理员权限。如果每次切换都弹 UAC，
> 「一键切换」就没有意义了。计划任务是一条常驻的提权通道，
> 用户装一次之后就是零授权的切换。
>
> 整个安装过程不依赖 PowerShell 或任何脚本，全部由 exe 通过
> Task Scheduler 的 COM 接口（`ITaskService::RegisterTaskDefinition`）完成。

## 使用

程序装好之后只有三个入口，全部围绕托盘：

| 入口 | 说明 |
|---|---|
| 热键 | 上面那张表，最常用 |
| 托盘图标 双击 | 在 游戏档 / 外出档 / 常规档 之间循环 |
| 托盘图标 右键 | 三个档位、显示当前档位、设置、退出 |

右键菜单里的「设置…」就是下面的自定义面板。

## 图标

![图标体系](docs/icons.png)

图标体系围绕「电源符号 ⏻ 解构」设计：圆环断为三段弧 + 顶部竖线。
当前档位对应的弧段点亮，**方位与颜色双重编码**（右上橙 / 下蓝 / 左上绿），
即使色觉受限也能靠方位区分。

- **品牌标**（`icons/powertray.ico`）用于 exe、桌面、开始菜单、窗口标题栏
- **档位标**（`power-g/b/n.ico`）用于托盘，随档位实时切换
- 每套都提供 `-lightbg` 浅色任务栏变体，程序读取
  `SystemUsesLightTheme` 自动选用，并监听 `WM_SETTINGCHANGE` 即时跟随主题切换
- 全部图标内置为 exe 资源（`powertray.rc`），**运行时零外部文件依赖**
- 生成脚本（`generate_mark.py` / `generate_icons.py`）已修正两个上游 bug：
  1. `render_mark()` 里缩放系数恒传 `1.0`（应为 `size/64`），导致品牌标只有 64px 一档正确，
     其余尺寸要么被裁切（<64）要么缩在左上角（>64）。改为按坐标系边长换算。
  2. Pillow 的 `save(format="ICO")` 会把所有尺寸都写成 PNG 条目。已替换为自写的
     `write_ico()`：≤128 用 DIB 位图、256 用 PNG，符合微软规范
- ICO 内部布局遵循微软规范：**≤128px 用 DIB 位图，256px 用 PNG 压缩**。
  所有尺寸都用 PNG 会导致资源管理器与托盘小图标渲染异常（本项目踩过这个坑）

| 档位 | 图标 | 弧段方位 | 颜色 |
|---|---|---|---|
| 游戏档 | power-g | 右上 | `#F97316` 橙 |
| 常规档 | power-b | 下 | `#3B82F6` 蓝 |
| 外出档 | power-n | 左上 | `#22C55E` 绿 |

切换档位时，托盘图标、提示卡片左侧竖条、设置面板保存后的回执都使用同一套档位色。

## 界面

界面是一套自绘的 Fluent 深色设计，不依赖 Win32 原生控件：

- **配色**：背景 `#202020`、卡片 `#2C2C2C`、界面强调色 `#60CDFF`（Fluent 深色主题的 Light2 tint）；档位色沿用图标体系
- **控件**：档位用标签页，选项用等分铺满的胶囊，开关用滑动 toggle，主操作用实心强调色按钮
- **选中态**：浅蓝底 + 蓝字 + 蓝边三重提示，比单靠填充色更容易扫读
- **交互反馈**：悬停提亮填充与描边，键盘焦点有 2px 蓝色焦点环
- **键盘操作**：§Tab§ / §Shift+Tab§ / §←§ §→§ 移动焦点，§Enter§ / §Space§ 确认，§Esc§ 关闭
- **网格**：所有控件行共享同一标签列与同一右侧边界，行内等分
- **窗口**：DWM 深色标题栏 + 系统圆角，跟随 Windows 11 的窗口语言
- **提示卡片**：右下角自绘圆角卡片，左侧竖条颜色即档位色

## 设置面板

`PowerTray.exe --panel` 或托盘右键菜单「设置…」。

面板里可以改每个档位的刷新率、睿频策略、最大/最小处理器状态、电源模式，
改完点「保存并应用」；「恢复推荐值」一键还原默认。

保存流程是「写 config.ini → 触发提权任务」，所以改设置**不弹 UAC**。

## 配置文件

同目录的 `config.ini`：

    [General]
    HotkeyToggle=Ctrl+Alt+B
    HotkeyShow=Ctrl+Alt+M
    ToastMs=4200

    [Battery]
    name=外出档
    refresh=60
    boost=3
    maxstate=99
    minstate=5
    overlay=2
    applyac=0

| 键 | 含义 |
|---|---|
| `refresh` | 屏幕刷新率 (Hz)，`0` 表示不改动 |
| `boost` | CPU 睿频策略，取值见下表 |
| `maxstate` | 最大处理器状态 (%) |
| `minstate` | 最小处理器状态 (%) |
| `overlay` | Windows 电源模式：0=平衡 1=最佳性能 2=最佳能效 |
| `applyac` | 1 = 插电时也套用这套参数 |

**boost 取值**（对应 Windows 的 `PERFBOOSTMODE`）：

| 值 | 含义 |
|---|---|
| 0 | 禁用睿频（最省电） |
| 1 | 标准 |
| 2 | 激进（最快） |
| 3 | 高效（推荐省电） |
| 4 | 更高效激进 |

## 命令行

    PowerTray.exe                 启动托盘
    PowerTray.exe --panel         打开设置面板
    PowerTray.exe --apply Game    直接写入电源策略（需管理员，调试用）
    PowerTray.exe --install       安装
    PowerTray.exe --uninstall     卸载
    PowerTray.exe --status        查看任务状态
    PowerTray.exe --uitest        面板布局与命中测试自检
    PowerTray.exe --icontest      资源图标加载自检（8 个 ID × 5 种尺寸）
    PowerTray.exe --refresh-icons 清理 Windows 图标缓存（换图标后必须做一次）
    PowerTray.exe --uitest-render 离屏渲染三种状态（排障/回归用）

日常使用不需要命令行，热键和托盘就够了。

## 编译

需要 MinGW-w64，直接运行：

    build.bat

或手动：

    windres -i powertray.rc -o powertray_res.o --include-dir .

    gcc -O2 -s -municode -mwindows -o PowerTray.exe src/powertray.c powertray_res.o ^
        -lole32 -loleaut32 -luuid -lshell32 -luser32 -lgdi32 ^
        -ltaskschd -lcomctl32 -lpowrprof -lsecur32 -lgdiplus -ldwmapi

## 已知限制

- 仅支持 Windows 10 / 11
- 托盘图标需要系统任务栏存在。若你用了第三方任务栏（例如 SeelenUI）把系统任务栏隐藏，
  图标不会显示；此时热键仍然可用，设置面板需要用 `--panel` 打开
- 部分 OEM 机型会锁定睿频策略，改了不生效（面板能改，但系统不采纳）

## 实现要点（踩过的坑）

- 纯 Win32 C，无 .NET、无运行时依赖，单文件约 86 KB
- 界面用 **GDI+ 扁平 API**（`Gdip*` 系列）绘制，因此不用 C++ 也能拿到抗锯齿和圆角
- 电源写入走 `powrprof.dll` 的 `PowerWriteDCValueIndex` / `PowerSetActiveOverlayScheme`。
  **不要直接改注册表**——电源服务会立刻还原你的修改
- 调用提权任务用 `taskschd.h` 的强类型 COM 接口。注意
  `IRegisteredTask::Run` 的签名是 `Run(VARIANT params, IRunningTask**)`，
  用 `IDispatch` 传 2~3 个参数会得到 `DISP_E_BADPARAMCOUNT`
- MinGW 的 `taskschd.h` 没有声明 `ILogonTrigger`，又必须设置登录触发器的用户。
  解法：用 `ITriggerVtbl` 嵌入 + 4 个新方法自行拼出 vtable，再 `QueryInterface` 到
  固定 IID `{72DADE38-FAE4-4B3E-BAF4-5D009AF02B1C}`。
  走 `IDispatch` 会得到 `DISP_E_UNKNOWNNAME`，行不通
- **安装器不能用 `CreateProcessW` 拉起托盘**：子进程会继承提权令牌，
  托盘随后自行退出（热键全失效）。必须通过计划任务启动，
  让托盘拿到普通权限令牌
- GUI 子系统程序想在控制台输出：不能直接用 stdio，要拿 `STD_OUTPUT_HANDLE`，
  用 `GetConsoleMode` 判断是控制台还是管道——控制台走 `WriteConsoleW`，
  管道走 `WideCharToMultiByte(CP_UTF8)` + `WriteFile`，否则中文会乱码
- 半透明层窗口（`UpdateLayeredWindow`）里文字不能用 ClearType，色边会很明显；
  文本渲染提示要设成灰度抗锯齿（`GdipSetTextRenderingHint(g, 3)`）
- 提示卡片用 `UpdateLayeredWindow` + 逐像素 alpha 自绘；GDI+ 画完后要把
  边缘像素按 alpha 预乘，否则半透明边缘会出现亮边
- 托盘图标做了 4x 超采样抗锯齿，并按 DPI 取 `SM_CXSMICON`（150% 缩放下是 24 px），
  否则会被位图拉伸成糊图
- 图标必须提供 `hbmMask`，只给 `hbmColor` 会得到无效句柄，图标和气泡都不显示

## License

MIT
