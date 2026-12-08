@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /utf-8 /EHsc /std:c++20 /W4 /WX /Fo:..\Generated\ /Fe:..\Generated\circle_tests.exe Tests\CircleGeometryTests.cpp CircleGeometry.cpp TopDownMap.cpp
if errorlevel 1 exit /b %errorlevel%
..\Generated\circle_tests.exe
exit /b %errorlevel%
