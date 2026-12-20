@echo off

if exist "RbxDumperV3.exe" (
    RbxDumperV3.exe
) else if exist "build\RbxDumperV3\Release\RbxDumperV3.exe" (
    build\RbxDumperV3\Release\RbxDumperV3.exe
) else if exist "build\RbxDumperV3\RbxDumperV3.exe" (
    build\RbxDumperV3\RbxDumperV3.exe
) else if exist "cmake-build-release\RbxDumperV3\Release\RbxDumperV3.exe" (
    cmake-build-release\RbxDumperV3\Release\RbxDumperV3.exe
) else if exist "cmake-build-release\RbxDumperV3\RbxDumperV3.exe" (
    cmake-build-release\RbxDumperV3\RbxDumperV3.exe
) else if exist "cmake-build-debug\RbxDumperV3\RbxDumperV3.exe" (
    cmake-build-debug\RbxDumperV3\RbxDumperV3.exe
) else (
    echo RbxDumperV3.exe not found. Build with:
    echo   cmake -B build -DCMAKE_BUILD_TYPE=Release
    echo   cmake --build build --config Release
)

pause
