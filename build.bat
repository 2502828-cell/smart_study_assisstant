@echo off
REM Builds Smart Study Assistant with g++ (MSYS2 UCRT64). Run this inside the SmartStudyAssistant folder.
REM -Wa,-mbig-obj is needed because the two big library headers make a very large object file.
REM -lws2_32 is the Windows networking library used by the web page and the Ollama calls.
g++ -std=c++17 main.cpp -o smart_study_assistant.exe -Wa,-mbig-obj -lws2_32
if errorlevel 1 (echo BUILD FAILED) else (echo Build finished: smart_study_assistant.exe)
pause
