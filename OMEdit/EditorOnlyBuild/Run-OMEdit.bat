@echo off
setlocal
set "BIN=%TEMP%\OMEdit-UI3\OpenModelica\bin"
if not exist "%BIN%\OMEdit.exe" (
  echo Run Build-OMEdit.bat first.
  pause
  exit /b 1
)
start "" /D "%BIN%" "%BIN%\OMEdit.exe" %*
