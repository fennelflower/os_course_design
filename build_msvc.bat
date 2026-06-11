@echo off
setlocal

set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    echo Visual Studio 2019 Build Tools not found.
    echo Please install Visual Studio Build Tools or use MinGW GCC.
    exit /b 1
)

call "%VCVARS%" >nul
cl /nologo /W4 /wd5105 /std:c11 /O2 src\*.c /Fe:os_course_design.exe
