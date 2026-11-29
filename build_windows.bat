@echo off
setlocal

echo [Super Support] Configuring Windows build with CMake...
cmake -B build_win -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo [ERROR] CMake configuration failed. Make sure Visual Studio Build Tools or MinGW-w64 + CMake are installed.
    exit /b 1
)

echo [Super Support] Building pixel_support_desk.exe...
cmake --build build_win --config Release -j
if errorlevel 1 (
    echo [ERROR] Build failed.
    exit /b 1
)

echo [Super Support] Running unit tests...
ctest --test-dir build_win -C Release --output-on-failure

echo.
echo Build complete! Run:
echo   build_win\Release\pixel_support_desk.exe   (Visual Studio / MSVC)
echo   build_win\pixel_support_desk.exe           (MinGW / Ninja)
endlocal
