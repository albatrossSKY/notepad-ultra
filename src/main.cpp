#include <windows.h>
#include <commctrl.h>
#include <string>
#include "resource.h"
#include "tab_manager.hpp"
#include "search_dialog.hpp"
#include "session_manager.hpp"

#pragma comment(lib, "comctl32.lib")

#define TIMER_AUTOSAVE 1001

static HWND g_hMainWnd = NULL;
static TabManager g_tabMgr;
static bool g_darkMode = true;

// File Open/Save Dialog Helpers
static bool ShowOpenFileDialog(HWND hWnd, std::wstring& outFilePath) {
    wchar_t szFile[MAX_PATH] = { 0 };
    OPENFILENAMEW ofn = { sizeof(OPENFILENAMEW) };
    ofn.hwndOwner = hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
    ofn.lpstrFilter = L"All Files (*.*)\0*.*\0C/C++ Files (*.cpp;*.c;*.h;*.hpp)\0*.cpp;*.c;*.h;*.hpp\0Python Files (*.py)\0*.py\0HTML/XML Files (*.html;*.htm;*.xml)\0*.html;*.htm;*.xml\0JSON Files (*.json)\0*.json\0Text Files (*.txt)\0*.txt\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (::GetOpenFileNameW(&ofn)) {
        outFilePath = szFile;
        return true;
    }
    return false;
}

static bool ShowSaveFileDialog(HWND hWnd, std::wstring& outFilePath) {
    wchar_t szFile[MAX_PATH] = { 0 };
    OPENFILENAMEW ofn = { sizeof(OPENFILENAMEW) };
    ofn.hwndOwner = hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
    ofn.lpstrFilter = L"All Files (*.*)\0*.*\0Text Files (*.txt)\0*.txt\0C++ File (*.cpp)\0*.cpp\0Python File (*.py)\0*.py\0HTML File (*.html)\0*.html\0JSON File (*.json)\0*.json\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (::GetSaveFileNameW(&ofn)) {
        outFilePath = szFile;
        return true;
    }
    return false;
}

// Window Procedure
LRESULT CALLBACK MainWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE: {
        g_hMainWnd = hWnd;
        g_tabMgr.Create(hWnd, 2001);

        // Initialize Session Manager & Restore Session
        SessionManager::Instance().Initialize();
        if (!SessionManager::Instance().RestoreSession(&g_tabMgr)) {
            g_tabMgr.AddTab(); // Default tab if no session restored
        }

        // Set 30 second auto-save timer
        ::SetTimer(hWnd, TIMER_AUTOSAVE, 30000, NULL);
        return 0;
    }

    case WM_SIZE: {
        int width = LOWORD(lParam);
        int height = HIWORD(lParam);
        g_tabMgr.SetBounds(0, 0, width, height);
        return 0;
    }

    case WM_TIMER: {
        if (wParam == TIMER_AUTOSAVE) {
            SessionManager::Instance().SaveSession(&g_tabMgr);
        }
        return 0;
    }

    case WM_NOTIFY: {
        LPNMHDR pnmh = (LPNMHDR)lParam;
        if (pnmh->hwndFrom == g_tabMgr.GetHWND() && pnmh->code == TCN_SELCHANGE) {
            int sel = TabCtrl_GetCurSel(g_tabMgr.GetHWND());
            g_tabMgr.SelectTab(sel);
        }
        return 0;
    }

    case WM_COMMAND: {
        int wmId = LOWORD(wParam);
        EditorView* editor = g_tabMgr.GetActiveEditor();

        switch (wmId) {
        case IDM_FILE_NEW:
            g_tabMgr.AddTab();
            break;

        case IDM_FILE_OPEN: {
            std::wstring filePath;
            if (ShowOpenFileDialog(hWnd, filePath)) {
                // Extract title
                size_t slashPos = filePath.find_last_of(L"\\/");
                std::wstring title = (slashPos != std::wstring::npos) ? filePath.substr(slashPos + 1) : filePath;
                g_tabMgr.AddTab(title, filePath);
            }
            break;
        }

        case IDM_FILE_SAVE: {
            if (editor) {
                if (editor->GetFilePath().empty()) {
                    std::wstring filePath;
                    if (ShowSaveFileDialog(hWnd, filePath)) {
                        editor->SaveToFile(filePath);
                        g_tabMgr.UpdateActiveTabTitle();
                    }
                } else {
                    editor->SaveToFile(editor->GetFilePath());
                    g_tabMgr.UpdateActiveTabTitle();
                }
            }
            break;
        }

        case IDM_FILE_SAVEAS: {
            if (editor) {
                std::wstring filePath;
                if (ShowSaveFileDialog(hWnd, filePath)) {
                    editor->SaveToFile(filePath);
                    g_tabMgr.UpdateActiveTabTitle();
                }
            }
            break;
        }

        case IDM_FILE_CLOSE:
            g_tabMgr.CloseTab(g_tabMgr.GetActiveIndex());
            break;

        case IDM_FILE_EXIT:
            ::DestroyWindow(hWnd);
            break;

        case IDM_EDIT_UNDO: if (editor) editor->Undo(); break;
        case IDM_EDIT_REDO: if (editor) editor->Redo(); break;
        case IDM_EDIT_CUT: if (editor) editor->Cut(); break;
        case IDM_EDIT_COPY: if (editor) editor->Copy(); break;
        case IDM_EDIT_PASTE: if (editor) editor->Paste(); break;
        case IDM_EDIT_SELECTALL: if (editor) editor->SelectAll(); break;

        case IDM_EDIT_DUPLICATE: if (editor) editor->DuplicateLine(); break;
        case IDM_EDIT_MOVEUP: if (editor) editor->MoveLineUp(); break;
        case IDM_EDIT_MOVEDOWN: if (editor) editor->MoveLineDown(); break;

        case IDM_EDIT_FIND:
            SearchDialog::Instance().Show(hWnd, &g_tabMgr, false);
            break;

        case IDM_EDIT_REPLACE:
            SearchDialog::Instance().Show(hWnd, &g_tabMgr, true);
            break;

        case IDM_VIEW_WRAP:
            if (editor) editor->ToggleWordWrap();
            break;

        case IDM_VIEW_DARKTHEME:
            g_darkMode = !g_darkMode;
            g_tabMgr.SetDarkMode(g_darkMode);
            break;

        case IDM_LANG_PLAIN: if (editor) editor->SetLanguage("plain"); break;
        case IDM_LANG_CPP: if (editor) editor->SetLanguage("cpp"); break;
        case IDM_LANG_PYTHON: if (editor) editor->SetLanguage("python"); break;
        case IDM_LANG_HTML: if (editor) editor->SetLanguage("html"); break;
        case IDM_LANG_JS: if (editor) editor->SetLanguage("javascript"); break;
        case IDM_LANG_JSON: if (editor) editor->SetLanguage("json"); break;
        case IDM_LANG_CSS: if (editor) editor->SetLanguage("css"); break;
        case IDM_LANG_MARKDOWN: if (editor) editor->SetLanguage("markdown"); break;
        case IDM_LANG_XML: if (editor) editor->SetLanguage("xml"); break;

        case IDM_HELP_ABOUT:
            ::MessageBoxW(hWnd,
                L"Notepad Ultra v1.0\n\n"
                L"A lightweight, portable text editor built with Win32 API and Scintilla.\n"
                L"Combines Notepad speed with Notepad++ power features.",
                L"About Notepad Ultra", MB_OK | MB_ICONINFORMATION);
            break;
        }
        return 0;
    }

    case WM_CLOSE:
        SessionManager::Instance().SaveSession(&g_tabMgr);
        ::DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        ::KillTimer(hWnd, TIMER_AUTOSAVE);
        ::PostQuitMessage(0);
        return 0;
    }

    return ::DefWindowProcW(hWnd, uMsg, wParam, lParam);
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    // Enable DPI Awareness V2 if supported
    HMODULE hUser32 = ::GetModuleHandleW(L"user32.dll");
    if (hUser32) {
        typedef BOOL(WINAPI* SetProcessDpiAwarenessContextFn)(HANDLE);
        SetProcessDpiAwarenessContextFn pSetDpi = (SetProcessDpiAwarenessContextFn)::GetProcAddress(hUser32, "SetProcessDpiAwarenessContext");
        if (pSetDpi) {
            pSetDpi((HANDLE)-4); // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
        }
    }

    WNDCLASSEXW wcex = { sizeof(WNDCLASSEXW) };
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = MainWndProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = ::LoadIcon(NULL, IDI_APPLICATION);
    wcex.hCursor = ::LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDR_MAIN_MENU);
    wcex.lpszClassName = L"NotepadUltraClass";

    if (!::RegisterClassExW(&wcex)) return 0;

    HWND hWnd = ::CreateWindowExW(
        0,
        L"NotepadUltraClass",
        L"Notepad Ultra",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1024, 720,
        NULL, NULL, hInstance, NULL
    );

    if (!hWnd) return 0;

    ::ShowWindow(hWnd, nCmdShow);
    ::UpdateWindow(hWnd);

    HACCEL hAccel = ::LoadAcceleratorsW(hInstance, MAKEINTRESOURCEW(IDR_ACCELERATOR));

    MSG msg;
    while (::GetMessageW(&msg, NULL, 0, 0)) {
        if (SearchDialog::Instance().IsOpen() && ::IsDialogMessageW(SearchDialog::Instance().IsOpen() ? ::GetWindow(hWnd, GW_ENABLEDPOPUP) : NULL, &msg)) {
            continue;
        }
        if (!::TranslateAcceleratorW(hWnd, hAccel, &msg)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
    }

    return (int)msg.wParam;
}
