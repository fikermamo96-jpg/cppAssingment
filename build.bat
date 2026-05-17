@echo off
echo Building Broker Management System...
g++ src\*.cpp -o BrokerSystem.exe -lgdi32 -lcomdlg32 -lshell32 -static-libgcc -static-libstdc++
if %errorlevel% neq 0 (
    echo Build failed!
    pause
    exit /b %errorlevel%
)
echo Build successful!
pause
