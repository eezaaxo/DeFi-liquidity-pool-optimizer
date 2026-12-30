@echo off
REM Runs all C++ tests, then the Java/JNI test (if the library was built).
cd /d "%~dp0"
if not exist build mkdir build
for %%t in (segment_tree heap graph engine) do (
  g++ -std=c++17 -O2 -Wall -Wextra -o build\test_%%t.exe backend\tests\test_%%t.cpp backend\engine.cpp
  if errorlevel 1 exit /b 1
  build\test_%%t.exe
  if errorlevel 1 exit /b 1
)
if exist build\defi_engine.dll (
  javac -d build\classes frontend\src\defi\*.java frontend\test\defi\BridgeSmokeTest.java
  java -Djava.library.path=build -cp build\classes defi.BridgeSmokeTest
) else (
  echo Java/JNI test skipped: run build.bat first
)
