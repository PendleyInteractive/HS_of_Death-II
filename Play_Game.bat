@echo off
setlocal
cd /d "%~dp0"
set "UE=D:\UE_5.9\Engine"
set "P=%~dp0Unreal\HSII.uproject"
set "EXE=%~dp0Unreal\Builds\CornerShopV2\Windows\HSII.exe"
if not exist "%EXE%" set "EXE=%~dp0Unreal\Builds\CornerShopOptimized\Windows\HSII.exe"
if not exist "%EXE%" set "EXE=%~dp0Unreal\Builds\CornerShop\Windows\HSII.exe"
if not exist "%EXE%" set "EXE=%~dp0Unreal\Builds\ShopPreview\Windows\HSII.exe"
if not exist "%EXE%" set "EXE=%~dp0Unreal\Builds\Development\Windows\HSII.exe"
if not exist "%EXE%" (echo No packaged build found & exit /b 1)
start "" "%EXE%"
