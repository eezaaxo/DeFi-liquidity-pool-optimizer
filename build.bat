@echo off
REM Builds the C++ library (JNI) and the Java classes on Windows.
REM Needs: JDK (64-bit) with JAVA_HOME set, and MinGW-w64 g++ (64-bit) in PATH.
cd /d "%~dp0"
if "%JAVA_HOME%"=="" (
  echo Please set JAVA_HOME to your JDK folder, for example C:\Program Files\Java\jdk-21
  exit /b 1
)
if not exist build\classes mkdir build\classes

echo Compiling C++ library...
g++ -std=c++17 -O2 -shared -I"%JAVA_HOME%\include" -I"%JAVA_HOME%\include\win32" backend\engine.cpp backend\jni_bridge.cpp -o build\defi_engine.dll -static-libgcc -static-libstdc++
if errorlevel 1 exit /b 1

echo Compiling Java...
javac -d build\classes frontend\src\defi\*.java
if errorlevel 1 exit /b 1

echo Build finished. Start the program with run.bat
