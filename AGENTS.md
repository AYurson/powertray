# AGENTS.md

给在本仓库工作的 AI 助手/贡献者的操作手册。这里记录的不是"功能说明"，而是**踩过的坑和验证方法**——
本项目的历史 bug 几乎都不是逻辑错误，而是 Windows 平台行为 + 工具链细节。

## 项目速览

- 纯 Win32 C 单文件：\`src/powertray.c\`；资源脚本 \`powertray.rc\`（内嵌 8 套图标）
- 构建：\`build.bat\`（windres + gcc），需要 MinGW-w64
- 运行：托盘常驻；电源写入通过 \`PowerTray-Apply-*\` 计划任务以最高权限执行

## 铁律：改完必须验证，不能只看"替换成功"

**本项目多次出现"补丁看起来应用了、实际没生效"的情况**，原因都是字符串替换没匹配上（源码里
\`g_icon=MakeIcon(...)\` 与 \`g_icon = MakeIcon(...)\` 只差空格）。这类失败是**静默**的。

要求：

1. 每次替换后，用 grep 确认目标行**已经**变成新内容，而不是只确认旧内容消失。
2. 编译通过 ≠ 行为正确。涉及图标/UI 的改动，必须跑对应的自检命令看输出。
3. 宁可多写一行日志，也不要靠"应该没问题"。

## 已验证的自检命令

    PowerTray.exe --icontest          # 8 个资源 ID × 5 种尺寸逐个 LoadImage，报告失败数
    PowerTray.exe --uitest            # 面板布局/命中测试/标签不溢出
    PowerTray.exe --uitest-render     # 离屏渲染三种状态到 BMP，用于像素比对
    PowerTray.exe --refresh-icons     # 清理 Windows 图标缓存并重启资源管理器
    PowerTray.exe --status            # 计划任务注册状态

## 坑 1：改了 exe 图标，资源管理器还显示旧的

**现象**：重新编译后，资源管理器/开始菜单里仍是旧图标；属性对话框里却是新的。

**原因**：Windows shell 图标缓存。它按路径缓存，不随文件内容变化自动失效。

**解决**：

    PowerTray.exe --refresh-icons

内部依次做：\`taskkill /f /im explorer.exe\` → 删除 \`%LOCALAPPDATA%\IconCache.db\` 与
\`%LOCALAPPDATA%\Microsoft\Windows\Explorer\iconcache_*.db\` → 重启 explorer →
\`SHChangeNotify(SHCNE_ASSOCCHANGED)\`。

仍不生效时注销重登一次（\`ie4uinit.exe -show\` 只对部分场景有效）。

## 坑 2：退出并重启程序，托盘还是旧图标

**现象**：换了图标后杀掉进程重新启动，托盘图标依旧是上一版的图形。

**真因（两个叠加）**：

1. **启动路径调用了矢量绘制函数**。\`MakeIcon()\` 是资源加载失败时的回退实现（画彩色圆点+字母）。
   若启动时写的是 \`g_icon=MakeIcon(...)\` 而不是 \`g_icon=LoadModeIcon(...)\`，托盘永远显示旧样式。
   检查方法：看日志里有没有 \`tray icon id=N light=0 size=24x24\`（有=走资源，正确）。
2. **旧进程没退出**。\`Global\\\` 命名互斥体在"计划任务普通权限启动 vs 用户提权启动"之间会返回
   \`ERROR_ACCESS_DENIED\` 而不是 \`ERROR_ALREADY_EXISTS\`，新实例照常启动，两个进程并存。

**解决**：

- 互斥体改用 \`Local\\\` 命名空间；
- 启动时用 \`FindWindowW(L"PowerTrayWnd")\` 找到已有实例 → \`PostMessage(WM_CLOSE)\` → 等待其退出 → 再接管；
- **注意计划任务的 \`MultipleInstances = IgnoreNew\`**：任务处于 Running 时再 \`Start-ScheduledTask\`
  是空操作，不会产生新进程。要重启必须 \`Stop-ScheduledTask\` + \`Stop-Process\` 之后再启动。

## 坑 3：ICO 内部格式不对，小图标渲染异常

**现象**：资源管理器里图标被压扁/糊成一片、或托盘小图标不显示；但属性对话框（读 256）正常。

**原因**：ICO 里所有尺寸都用 PNG 压缩存储。**只有 256×256 允许 PNG**，≤128 必须是 DIB 位图
（BITMAPINFOHEADER + BGRA 数据 + 1bpp AND 透明掩码）。Pillow 的 \`save(format="ICO")\` 会把
所有尺寸都写成 PNG——这就是源头。

**解决**：\`generate_mark.py\` / \`generate_icons.py\` 里已内置自写的 \`write_ico()\`，
按 \`≤128 DIB / 256 PNG\` 输出。**不要改回 \`im.save(..., format="ICO")\`**。

校验：

    # 期望输出 256:PNG 128:DIB 64:DIB 48:DIB 32:DIB 24:DIB 16:DIB
    python - <<'EOF'
    import struct
    b=open(r"icons\powertray.ico","rb").read()
    n=struct.unpack_from("<H",b,4)[0]
    for i in range(n):
        o=6+i*16; w=b[o] or 256; off=struct.unpack_from("<I",b,o+12)[0]
        print(f"{w}:{'PNG' if b[off]==0x89 else 'DIB'}", end=" ")
    print()
    EOF

## 坑 4：图标大小/位置不对

**现象**：某些尺寸的图形偏小、缩在一角、或被裁切。

**原因**：生成脚本里缩放系数写死。\`generate_mark.py\` 曾把 \`u = scale_to_units * 8\` 的
\`scale_to_units\` 恒定传 \`1.0\`（应为 \`size / 64\`），于是图形永远按 64 单位×8 绘制：
- \`size < 64\` → 图形比画布大 → 被裁切（表现为偏移）
- \`size > 64\` → 图形比画布小 → 缩在左上角
- \`size == 64\` → 恰好相等 → 唯一正确的那一档

**正确写法**：

    def render_mark(size, variant, geo, units):
        S = size * 8
        u = S / float(units)      # units = 坐标系边长（MARK 用 64，MARK16 用 16）

**校验方法**（不要靠肉眼，量化）：对每个尺寸求非透明像素的外接矩形，
覆盖率 \`max(w,h)/canvas\` 应落在 **78%~85%**，中心相对画布中心的偏移应 **≤2px**。
各尺寸数值应当彼此接近；某一档突然变到 20%~40% 或偏移几十像素，就是缩放 bug。

## 坑 5：从测试进程启动的 GUI 程序会被连带杀死

从 agent/脚本进程 \`Start-Process\` 起的 PowerTray，会在父进程树被回收时一起消失——
看起来像"程序自己崩了"。**测长驻进程一律用计划任务启动**：

    Start-ScheduledTask -TaskName 'PowerTray-Tray'

## 坑 6：DPI 与尺寸

- 进程启动即 \`SetProcessDPIAware()\`，否则 \`GetSystemMetrics(SM_CXSMICON)\` 返回 16，
  150% 缩放下图标会被位图拉伸成糊图（正确值是 24）。
- 托盘图标用 \`LoadImage(..., SM_CXSMICON, SM_CYSMICON, ...)\` 按需取尺寸，不要用
  \`LR_DEFAULTSIZE\` 让系统硬缩。
- 生成 ICO 时保留 16 / 24 / 32 / 48 / 64 / 128 六档，缺一档就会被系统缩放。

## 坑 7：提权相关

- 写电源策略必须管理员权限 → 用 \`PowerTray-Apply-*\` 计划任务（\`RunLevel=Highest\`）承载，
  托盘本身保持普通权限。
- **安装器不能用 \`CreateProcessW\` 拉起托盘**：子进程会继承提权令牌，托盘随即退出。
  必须通过计划任务启动。
- 直接改注册表写电源策略（\`PowerSchemes\`）会被电源服务立刻还原，必须走
  \`powrprof.dll\` 的 \`PowerWriteDCValueIndex\` / \`PowerSetActiveOverlayScheme\`。

## 修改 UI 时的注意事项

- 面板全部自绘（GDI+ 扁平 API），没有原生控件；改布局要同时改 \`PanelLayout()\` 与
  \`DrawPanelCore()\`，两处共用 \`g_rc[]\` 矩形表。
- 标签列宽由 \`MeasureLabW()\` 实测决定，**不要写死**——写死会导致 "Windows 电源模式" 被截断。
- 半透明层窗口（提示卡片）里文字不能用 ClearType（会出彩色重边），
  文本渲染提示必须是灰度抗锯齿 \`GdipSetTextRenderingHint(g, 3)\`。
- \`UpdateLayeredWindow\` 的图需要**预乘 alpha**，圆角边缘否则会发亮。

## 提交前检查清单

1. \`build.bat\` 能干净通过（托盘在跑会因文件占用失败，先退出）
2. \`PowerTray.exe --icontest\` → PASS
3. \`PowerTray.exe --uitest\` → PASS
4. 若动过图标：\`--refresh-icons\` 后在资源管理器确认大小图标都正常
5. 若动过图标/图标加载：日志里有 \`tray icon id=...\` 且**没有** \`fallback to vector\`
