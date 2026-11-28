@echo off
setlocal
cd /d "%~dp0"
where gcc >nul 2>nul
if errorlevel 1 (
  echo [错误] 未找到 gcc，请安装 MinGW-w64 并加入 PATH
  exit /b 1
)
where windres >nul 2>nul
if errorlevel 1 (
  echo [错误] 未找到 windres，请确认 MinGW-w64 安装完整
  exit /b 1
)
tasklist /fi "imagename eq PowerTray.exe" 2>nul | find /i "PowerTray.exe" >nul
if not errorlevel 1 (
  echo [提示] PowerTray.exe 正在运行，Windows 不允许覆盖运行中的程序。
  echo        请先在托盘右键菜单选择「退出」，或运行: PowerTray.exe --uninstall
  exit /b 1
)
echo 编译图标资源...
windres -i powertray.rc -o powertray_res.o --include-dir .
if errorlevel 1 exit /b 1
echo 编译主程序...
gcc -O2 -s -municode -mwindows -o PowerTray.exe src\powertray.c powertray_res.o -lole32 -loleaut32 -luuid -lshell32 -luser32 -lgdi32 -ltaskschd -lcomctl32 -lpowrprof -lsecur32 -lgdiplus -ldwmapi
if errorlevel 1 exit /b 1
echo 构建完成: PowerTray.exe
