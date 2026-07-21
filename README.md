# Notepad Ultra 🚀

**Notepad Ultra** is a high-performance, single-file portable text editor for Windows built in C++20 using the Win32 API and statically linked Scintilla 5.5 + Lexilla 5.4.

It combines the instant startup and minimalist feel of classic Windows Notepad with essential power features inspired by Notepad++.

---

## ✨ Features

- **🚀 Tiny & Portable**: Single 2.27 MB executable requiring zero installation or external DLL dependencies.
- **⚡ Instant Launch**: Opens in under 15ms with minimal memory footprint (~20 MB RAM).
- **📑 Tabbed Interface**: Easily manage multiple documents concurrently (`Ctrl+N`, `Ctrl+W`, `Ctrl+Tab`).
- **🎨 Syntax Highlighting**: Native syntax highlighting for C/C++, Python, HTML, JavaScript, JSON, CSS, Markdown, XML.
- **🔍 Regex Search & Replace**: Full Regular Expression matching and replace operations (`Ctrl+F`, `Ctrl+H`).
- **⚡ Power Shortcuts**:
  - `Ctrl+D`: Duplicate current line or selection
  - `Alt+Up` / `Alt+Down`: Move lines up or down
  - `Ctrl+S` / `Ctrl+Shift+S`: Save / Save As
- **💾 Auto-Save & Session Restore**:
  - Automatically saves unsaved buffer drafts in the background every 30 seconds.
  - Automatically restores all open tabs, unsaved drafts, and language selections upon reopening.
- **🌙 Dark & Light Themes**: Sleek VS Code inspired dark mode by default, toggleable via View menu.

---

## 🛠️ Build Instructions

### Prerequisites
- Windows 10 / 11
- Visual Studio 2019 / 2022 C++ Build Tools (with `vcvars64.bat`)

### Building from Source

1. Clone repository:
   ```cmd
   git clone https://github.com/your-username/notepad-ultra.git
   cd notepad-ultra
   ```

2. Download and extract Scintilla 5.5.2 and Lexilla 5.4.1:
   ```cmd
   curl -s -o scintilla.zip https://www.scintilla.org/scintilla552.zip
   curl -s -o lexilla.zip https://www.scintilla.org/lexilla541.zip
   powershell Expand-Archive scintilla.zip . -Force
   powershell Expand-Archive lexilla.zip . -Force
   ```

3. Build static libraries:
   ```cmd
   build_deps.bat
   ```

4. Build standalone `NotepadUltra.exe`:
   ```cmd
   build.bat
   ```

Output executable will be generated at `./NotepadUltra.exe`.

---

## 📜 License
MIT License.
