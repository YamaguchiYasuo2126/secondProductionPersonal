@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /utf-8 /EHsc /std:c++20 /W4 /WX /Fo:..\Generated\ /Fe:..\Generated\phase_tests.exe Tests\PhaseControllerTests.cpp PhaseController.cpp
if errorlevel 1 exit /b %errorlevel%
..\Generated\phase_tests.exe
if errorlevel 1 exit /b %errorlevel%
cl /nologo /utf-8 /EHsc /std:c++20 /W4 /WX /Fo:..\Generated\ /Fe:..\Generated\boss_progression_tests.exe Tests\BossProgressionTests.cpp RunProgress.cpp Bow.cpp Axe.cpp
if errorlevel 1 exit /b %errorlevel%
..\Generated\boss_progression_tests.exe
if errorlevel 1 exit /b %errorlevel%
cl /nologo /utf-8 /EHsc /std:c++20 /W4 /WX /Fo:..\Generated\ /Fe:..\Generated\walk_enemy_attack_tests.exe Tests\WalkEnemyAttackTests.cpp
if errorlevel 1 exit /b %errorlevel%
..\Generated\walk_enemy_attack_tests.exe
if errorlevel 1 exit /b %errorlevel%
cl /nologo /utf-8 /EHsc /std:c++20 /W4 /WX /Fo:..\Generated\ /Fe:..\Generated\ranged_enemy_attack_tests.exe Tests\RangedEnemyAttackTests.cpp
if errorlevel 1 exit /b %errorlevel%
..\Generated\ranged_enemy_attack_tests.exe
if errorlevel 1 exit /b %errorlevel%
cl /nologo /utf-8 /EHsc /std:c++20 /W4 /WX /Fo:..\Generated\ /Fe:..\Generated\upgrade_behavior_tests.exe Tests\UpgradeBehaviorTests.cpp RunProgress.cpp Bow.cpp Axe.cpp
if errorlevel 1 exit /b %errorlevel%
..\Generated\upgrade_behavior_tests.exe
exit /b %errorlevel%
