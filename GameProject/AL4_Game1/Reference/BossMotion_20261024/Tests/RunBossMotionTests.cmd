@echo off
setlocal
pushd "%~dp0\..\..\.."
if not exist generated\tests\BossMotion mkdir generated\tests\BossMotion
cl /nologo /std:c++20 /EHsc /utf-8 /FC /DNEMO_DEV_TOOLS /W3 /MT /Gy /IEngine\include /IGameProject\AL4_Game1 /Iexternals\json\nlohmann GameProject\AL4_Game1\Tests\BossMotionTests.cpp GameProject\AL4_Game1\Game\System\BossMotion.cpp Engine\src\Math\Vector\Vector.cpp Engine\src\Math\Quaternion\Quaternion.cpp Engine\src\Math\Transform\Transform.cpp Engine\src\Math\Math3D\Math3D.cpp Engine\src\Math\Matrix\Matrix.cpp /Fogenerated\tests\BossMotion\ /Fegenerated\tests\BossMotion\BossMotionTests.exe /link /OPT:REF
if errorlevel 1 exit /b 1
generated\tests\BossMotion\BossMotionTests.exe GameProject\AL4_Game1\resources\Boss generated\tests\BossMotion\data
set taskResult=%errorlevel%
popd
exit /b %taskResult%
