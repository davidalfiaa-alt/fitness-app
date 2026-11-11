@echo off
rem Configure + build with MSVC and Ninja. Run from anywhere.
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
set "PATH=%~dp0..\venv\Scripts;%PATH%"
set "TP=%~dp0..\third_party"
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
    "-DOpenCV_DIR=%TP%\opencv\build\x64\vc16\lib" ^
    "-DONNXRUNTIME_DIR=%TP%\onnxruntime-win-x64-1.20.1" || exit /b 1
cmake --build build || exit /b 1
copy /y "%TP%\opencv\build\x64\vc16\bin\opencv_world4100.dll" build\ >nul
copy /y "%TP%\opencv\build\x64\vc16\bin\opencv_videoio_ffmpeg4100_64.dll" build\ >nul
echo BUILD OK: %~dp0build\fitness_app.exe
