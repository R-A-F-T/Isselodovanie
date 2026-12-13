@echo off
setlocal
cd /d "%~dp0"
set "PYTHONUTF8=1"
if /i "%~1"=="--engine" if not "%~2"=="" set "UE_ROOT=%~2"
if /i "%~2"=="--engine" if not "%~3"=="" set "UE_ROOT=%~3"
if not defined UE_ROOT if exist "%PROGRAMDATA%\Epic\UnrealEngineLauncher\LauncherInstalled.dat" (
  for /f "usebackq delims=" %%D in (`powershell -NoProfile -Command "$d=Get-Content -Raw -LiteralPath (Join-Path $env:ProgramData 'Epic/UnrealEngineLauncher/LauncherInstalled.dat') | ConvertFrom-Json; ($d.InstallationList | Where-Object { $_.AppName -like 'UE_5.*' } | Sort-Object @{Expression={$_.AppName -eq 'UE_5.8'};Descending=$true},@{Expression={$_.AppName};Descending=$true} | Select-Object -First 1).InstallLocation"`) do set "UE_ROOT=%%D"
)
if defined UE_ROOT if exist "%UE_ROOT%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe" (
  "%UE_ROOT%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe" Tools\unreal.py %*
  goto :done
)
if exist "%ProgramFiles%\Epic Games\UE_5.8\Engine\Binaries\ThirdParty\Python3\Win64\python.exe" (
  "%ProgramFiles%\Epic Games\UE_5.8\Engine\Binaries\ThirdParty\Python3\Win64\python.exe" Tools\unreal.py %*
  goto :done
)
where py >nul 2>nul
if errorlevel 1 goto :python
py -3 Tools\unreal.py %*
goto :done
:python
python Tools\unreal.py %*
:done
if errorlevel 1 (
  pause
  exit /b 1
)
