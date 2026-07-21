@echo off
echo ====================================================
echo Notepad Ultra GitHub Deployment & Release Helper
echo ====================================================
echo.
echo Step 1: Authenticating with GitHub...
gh auth login

echo.
echo Step 2: Creating GitHub Repository...
gh repo create notepad-ultra --public --source=. --remote=origin --push

echo.
echo Step 3: Creating GitHub Release v3.0 with NotepadUltra.exe...
gh release create v3.0 NotepadUltra.exe --title "Notepad Ultra v3.0 Standalone Portable Release" --notes "Initial standalone portable executable release of Notepad Ultra with Scintilla 5.5, tab management, auto language detection, auto-formatter, and toolbar."

echo ====================================================
echo GitHub Deployment & Release Complete!
echo ====================================================
