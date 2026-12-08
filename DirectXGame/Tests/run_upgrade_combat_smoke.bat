@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /utf-8 /EHsc /std:c++20 /W4 /WX /MP4 /MDd /D_DEBUG /DUSE_IMGUI ^
  /I..\External\KamataEngine\include /I..\External\DirectXTex\include /I..\External\imgui ^
  /Fo:..\Generated\ /Fe:..\Generated\Outputs\Debug\upgrade_combat_smoke.exe ^
  Tests\UpgradeCombatSmoke.cpp Arrow.cpp AxeSlash.cpp CircleArea.cpp CircleGeometry.cpp ^
  BaseEnemy.cpp WalkEnemy.cpp Player.cpp WeaponController.cpp Bow.cpp Axe.cpp GamePadInput.cpp ^
  RunProgress.cpp UpgradeMenu.cpp RushAimScreenEffect.cpp TopDownMap.cpp MyMathUtility.cpp ^
  /link /SUBSYSTEM:WINDOWS /DEBUG /OPT:NOICF /LIBPATH:..\External\KamataEngine\lib\Debug ^
  /LIBPATH:..\External\DirectXTex\lib\Debug KamataEngine.lib DirectXTex.lib ^
  kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib
exit /b %errorlevel%
