@echo off
setlocal
pushd "%~dp0\..\..\.."
if not exist generated\tests\BossMotion mkdir generated\tests\BossMotion
cl /nologo /std:c++20 /EHsc /utf-8 /W3 /MT /IEngine\include /IGameProject\AL4_Game1 GameProject\AL4_Game1\Tests\BossMotionTests.cpp GameProject\AL4_Game1\Game\Object\Boss\BossMotion.cpp Engine\src\Core\Utility\Easing\Easing.cpp Engine\src\Math\Vector\Vector.cpp Engine\src\Math\Quaternion\Quaternion.cpp /Fogenerated\tests\BossMotion\ /Fegenerated\tests\BossMotion\BossMotionTests.exe
if errorlevel 1 exit /b 1
generated\tests\BossMotion\BossMotionTests.exe
set taskResult=%errorlevel%
popd
exit /b %taskResult%
