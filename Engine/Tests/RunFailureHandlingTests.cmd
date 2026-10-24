@echo off
setlocal
pushd "%~dp0\..\.."
if not exist Generated\tests\FailureHandling mkdir Generated\tests\FailureHandling
cl /nologo /std:c++20 /EHsc /utf-8 /W3 /WX /MT /Gy /Z7 /IEngine\include /IEngine\src /I. Engine\Tests\FailureHandlingTests.cpp Engine\src\Assets\Sprite\Sprite.cpp Engine\src\Graphics\Surface\Surface.cpp /FoGenerated\tests\FailureHandling\ /FeGenerated\tests\FailureHandling\FailureHandlingTests.exe /link /OPT:REF
if errorlevel 1 exit /b 1
Generated\tests\FailureHandling\FailureHandlingTests.exe
set taskResult=%errorlevel%
if %taskResult% equ 0 echo Failure handling checks passed.
popd
exit /b %taskResult%
