@echo off
cd /d "%~dp0"
java -Djava.library.path=build -cp build\classes defi.Main
