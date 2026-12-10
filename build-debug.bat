@echo off
REM LabelDriver 5.0 一键构建 Debug 版本（双击运行）
REM 通过 -ExecutionPolicy Bypass 调用 PowerShell 脚本，无需修改系统执行策略。
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-debug.ps1"
if errorlevel 1 (
    echo.
    echo [失败] 构建未成功，请查看上方日志。
    pause
    exit /b 1
) else (
    echo.
    echo [成功] Debug 构建完成。
    pause
    exit /b 0
)
