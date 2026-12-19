@echo off

if exist "RbxDumperV3.exe" (
    RbxDumperV3.exe
) else if exist "cmake-build-release\RbxDumperV2\Release\RbxDumperV3.exe" (
    cmake-build-release\RbxDumperV2\Release\RbxDumperV3.exe
) else if exist "cmake-build-release\RbxDumperV2\RbxDumperV3.exe" (
    cmake-build-release\RbxDumperV2\RbxDumperV3.exe
) else (
    cmake-build-debug\RbxDumperV2\RbxDumperV3.exe
)

pause
