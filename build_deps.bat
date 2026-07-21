@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1

echo ===========================================
echo Building Scintilla Static Library...
echo ===========================================
cd /d "%~dp0scintilla\win32"
nmake -f scintilla.mak ..\bin\libscintilla.lib
if errorlevel 1 (
    echo Failed to build Scintilla.
    exit /b 1
)

echo ===========================================
echo Building Lexilla Static Library...
echo ===========================================
cd /d "%~dp0lexilla\src"
nmake -f lexilla.mak ..\bin\liblexilla.lib
if errorlevel 1 (
    echo Failed to build Lexilla.
    exit /b 1
)

echo ===========================================
echo Scintilla and Lexilla built successfully!
echo ===========================================
