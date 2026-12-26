@echo off
setlocal
set "OM=C:\Program Files\OpenModelica2.0.0-dev-353-gea6b1f098b"
set "QT_KIT=C:\Qt\6.12.1\msvc2022_64"
set "OUT=%TEMP%\OMEdit-UI3"
set "PATH=%USERPROFILE%\.cargo\bin;%PATH%"

"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1" -OpenModelica "%OM%" -Qt "%QT_KIT%" -Output "%OUT%" -Jobs 6 %*
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" echo OMEdit build failed. See the error above.
pause
exit /b %RC%
