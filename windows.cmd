@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not defined RAC_OPENCV set "RAC_OPENCV=C:\AI\opencv\build"
if not defined RAC_OPENVINO set "RAC_OPENVINO=C:\AI\openvino"
if not exist "%RAC_OPENCV%\x64\vc16\lib\OpenCVConfig.cmake" goto :opencv
if not exist "%RAC_OPENVINO%\runtime\cmake\OpenVINOConfig.cmake" goto :openvino
if not exist "%RAC_OPENVINO%\setupvars.bat" goto :openvino
call "%RAC_OPENVINO%\setupvars.bat"
if errorlevel 1 exit /b 1
set "PATH=%RAC_OPENCV%\x64\vc16\bin;%PATH%"
if /i "%~1"=="build" goto :build
if not exist "build\Release\phanloairac.exe" (
  echo Hay chay windows.cmd build truoc.
  exit /b 1
)
"build\Release\phanloairac.exe" %*
exit /b %errorlevel%
:build
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DOpenCV_DIR=%RAC_OPENCV%\x64\vc16\lib" "-DOpenVINO_DIR=%RAC_OPENVINO%\runtime\cmake"
if errorlevel 1 exit /b 1
cmake --build build --config Release --parallel
if errorlevel 1 exit /b 1
ctest --test-dir build -C Release --output-on-failure
exit /b %errorlevel%
:opencv
echo Thieu OpenCV 4.11 Windows x64. Dat RAC_OPENCV den thu muc build cua OpenCV. Xem README.
exit /b 1
:openvino
echo Thieu OpenVINO 2025.4 Windows x64. Dat RAC_OPENVINO den thu muc chua setupvars.bat. Xem README.
exit /b 1
