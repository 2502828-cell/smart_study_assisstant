@echo off
REM Builds Smart Study Assistant with Microsoft Visual C++ (Visual Studio or Build Tools).
REM Run this from a "Developer Command Prompt for VS", inside the SmartStudyAssistant folder.
REM /EHsc = exceptions, /std:c++17 = C++17, /utf-8 = read source as UTF-8, /bigobj = big object file.
cl /EHsc /std:c++17 /utf-8 /bigobj main.cpp /Fe:smart_study_assistant.exe
if errorlevel 1 (echo BUILD FAILED) else (echo Build finished: smart_study_assistant.exe)
pause
