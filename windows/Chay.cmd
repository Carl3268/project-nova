@echo off
setlocal EnableExtensions
cd /d "%~dp0" || exit /b 1
if not exist "bin\phanloairac.exe" goto :missing
if not "%~1"=="" goto :args
:menu
echo.
echo PHAN LOAI RAC - Windows x64
echo 1. Xem demo ba thung tu anh mau
echo 2. Mo webcam laptop va mo phong ba thung
echo 3. Kiem tra mo hinh tren ba bo anh
echo Q. Thoat
choice /n /c 123Q /m "Chon 1, 2, 3 hoac Q: "
if errorlevel 4 exit /b 0
if errorlevel 3 goto :test
if errorlevel 2 goto :webcam
if errorlevel 1 goto :demo
exit /b 1
:demo
"bin\phanloairac.exe" --demo --show --log
goto :after
:webcam
"bin\phanloairac.exe" --camera 0 --log
goto :after
:test
"bin\phanloairac.exe" --eval du-lieu/test
if not "%ERRORLEVEL%"=="0" goto :error
"bin\phanloairac.exe" --eval du-lieu/test-moi
if not "%ERRORLEVEL%"=="0" goto :error
"bin\phanloairac.exe" --eval du-lieu/test-la
:after
if not "%ERRORLEVEL%"=="0" goto :error
goto :menu
:error
echo Xem BAT-DAU.txt. Neu bao thieu MSVCP hoac VCRUNTIME, cai Visual C++ Redistributable x64.
pause
goto :menu
:args
"bin\phanloairac.exe" %*
exit /b %ERRORLEVEL%
:missing
echo Khong tim thay bin\phanloairac.exe. Hay giai nen toan bo goi Windows truoc khi chay.
pause
exit /b 1
