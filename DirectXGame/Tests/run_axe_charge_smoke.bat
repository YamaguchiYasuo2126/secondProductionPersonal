@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /utf-8 /EHsc /std:c++20 /W4 /WX /MP4 /MDd /D_DEBUG /DUSE_IMGUI ^
  /I..\External\KamataEngine\include /I..\External\DirectXTex\include /I..\External\imgui ^
  /Fo:..\Generated\ /Fe:..\Generated\Outputs\Debug\axe_charge_smoke.exe ^
  Tests\AxeChargeSmoke.cpp Axe.cpp AxeShockwave.cpp CircleArea.cpp CircleGeometry.cpp BowShotEffect.cpp TopDownMap.cpp MyMathUtility.cpp ^
  /link /SUBSYSTEM:WINDOWS /DEBUG /OPT:NOICF /LIBPATH:..\External\KamataEngine\lib\Debug ^
  /LIBPATH:..\External\DirectXTex\lib\Debug KamataEngine.lib DirectXTex.lib ^
  kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib
exit /b %errorlevel%
