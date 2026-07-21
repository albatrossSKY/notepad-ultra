@echo off
setlocal enabledelayedexpansion

call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 (
    echo Failed to initialize MSVC environment.
    exit /b 1
)

cd /d "%~dp0"

echo ===========================================
echo Compiling Resource Files...
echo ===========================================
rc.exe /nologo /fo src\notepad_ultra.res src\notepad_ultra.rc
if errorlevel 1 exit /b 1

echo ===========================================
echo Compiling Notepad Ultra Source Code...
echo ===========================================
cl.exe /nologo /O2 /GL /MT /EHsc /std:c++17 /W3 /DNDEBUG ^
    /I"%~dp0src" ^
    /I"%~dp0scintilla\include" ^
    /I"%~dp0lexilla\include" ^
    /c ^
    src\editor_view.cpp ^
    src\tab_manager.cpp ^
    src\search_dialog.cpp ^
    src\session_manager.cpp ^
    src\main.cpp

if errorlevel 1 (
    echo Compilation failed!
    exit /b 1
)

echo ===========================================
echo Linking Standalone Executable...
echo ===========================================
link.exe /nologo /SUBSYSTEM:WINDOWS /LTCG /OPT:REF /OPT:ICF ^
    /LIBPATH:"%~dp0scintilla\bin" ^
    /LIBPATH:"%~dp0lexilla\bin" ^
    libscintilla.lib liblexilla.lib ^
    comctl32.lib user32.lib gdi32.lib imm32.lib ole32.lib oleaut32.lib advapi32.lib shell32.lib comdlg32.lib ^
    editor_view.obj tab_manager.obj search_dialog.obj session_manager.obj main.obj src\notepad_ultra.res ^
    /OUT:NotepadUltra.exe

if errorlevel 1 (
    echo Linking failed!
    exit /b 1
)

echo ===========================================
echo BUILD SUCCESSFUL!
echo Output: NotepadUltra.exe
echo ===========================================
