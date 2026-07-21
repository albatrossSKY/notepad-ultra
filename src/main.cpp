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
static HWND g_hToolbarWnd = NULL;
static HWND g_hStatusWnd = NULL;
static TabManager g_tabMgr;
static bool g_darkMode = true;

#ifndef IDB_STD_SMALLCOLOR
#define IDB_STD_SMALLCOLOR 0
#endif

static void CreateNavigationToolbar(HWND hWnd) {
    HINSTANCE hInstance = (HINSTANCE)::GetWindowLongPtr(hWnd, GWLP_HINSTANCE);

    g_hToolbarWnd = ::CreateWindowExW(
        0, TOOLBARCLASSNAMEW, NULL,
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_TOP | WS_CLIPSIBLINGS,
        0, 0, 0, 0,
        hWnd, (HMENU)IDC_TOOLBAR,
        hInstance, NULL
    );

    if (!g_hToolbarWnd) return;

    ::SendMessageW(g_hToolbarWnd, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), 0);

    TBADDBITMAP tbab;
    tbab.hInst = HINST_COMMCTRL;
    tbab.nID = IDB_STD_SMALLCOLOR;
    ::SendMessageW(g_hToolbarWnd, TB_ADDBITMAP, 15, (LPARAM)&tbab);

    wchar_t strings[] = L"New\0Open\0Save\0Save As\0Close\0Find\0Replace\0Undo\0Redo\0Duplicate\0Format\0Theme\0\0";
    INT_PTR strOffset = ::SendMessageW(g_hToolbarWnd, TB_ADDSTRINGW, 0, (LPARAM)strings);

    TBBUTTON tbButtons[] = {
        { STD_FILENEW,  IDM_FILE_NEW,       TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 0 },
        { STD_FILEOPEN, IDM_FILE_OPEN,      TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 1 },
        { STD_FILESAVE, IDM_FILE_SAVE,      TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 2 },
        { STD_FILESAVE, IDM_FILE_SAVEAS,    TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 3 },
        { STD_DELETE,   IDM_FILE_CLOSE,     TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 4 },
        { 0, 0, TBSTATE_ENABLED, BTNS_SEP, {0}, 0, -1 },
        { STD_FIND,     IDM_EDIT_FIND,      TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 5 },
        { STD_REPLACE,  IDM_EDIT_REPLACE,   TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 6 },
        { 0, 0, TBSTATE_ENABLED, BTNS_SEP, {0}, 0, -1 },
        { STD_UNDO,     IDM_EDIT_UNDO,      TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 7 },
        { STD_REDOW,    IDM_EDIT_REDO,      TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 8 },
        { STD_COPY,     IDM_EDIT_DUPLICATE, TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 9 },
        { STD_PROPERTIES, IDM_EDIT_AUTOFORMAT, TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 10 },
        { 0, 0, TBSTATE_ENABLED, BTNS_SEP, {0}, 0, -1 },
        { STD_PROPERTIES, IDM_VIEW_DARKTHEME, TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT, {0}, 0, strOffset + 11 }
    };

    ::SendMessageW(g_hToolbarWnd, TB_ADDBUTTONSW, sizeof(tbButtons) / sizeof(TBBUTTON), (LPARAM)tbButtons);
    ::SendMessageW(g_hToolbarWnd, TB_AUTOSIZE, 0, 0);
    ::ShowWindow(g_hToolbarWnd, SW_SHOW);
}

static void UpdateStatusBar() {
    if (!g_hStatusWnd) return;

    EditorView* editor = g_tabMgr.GetActiveEditor();
    if (!editor) return;

    wchar_t posBuf[64];
    swprintf_s(posBuf, L" Ln %d, Col %d", editor->GetCaretLine(), editor->GetCaretColumn());
    ::SendMessageW(g_hStatusWnd, SB_SETTEXTW, 0, (LPARAM)posBuf);

    wchar_t statsBuf[64];
    swprintf_s(statsBuf, L" %d lines | %d chars", editor->GetLineCount(), editor->GetTextLength());
    ::SendMessageW(g_hStatusWnd, SB_SETTEXTW, 1, (LPARAM)statsBuf);

    ::SendMessageW(g_hStatusWnd, SB_SETTEXTW, 2, (LPARAM)L" UTF-8");

    std::string lang = editor->GetLanguage();
    std::wstring wLang(lang.begin(), lang.end());
    if (wLang.empty() || wLang == L"plain") wLang = L"Plain Text";
    else if (wLang == L"cpp") wLang = L"C / C++";
    else if (wLang == L"python") wLang = L"Python";

    int zoom = 100 + editor->GetZoom() * 10;
    wchar_t infoBuf[64];
    swprintf_s(infoBuf, L" %s | %d%%", wLang.c_str(), zoom);
    ::SendMessageW(g_hStatusWnd, SB_SETTEXTW, 3, (LPARAM)infoBuf);
}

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

LRESULT CALLBACK MainWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE: {
        g_hMainWnd = hWnd;

        CreateNavigationToolbar(hWnd);
        g_tabMgr.Create(hWnd, IDC_TABCONTROL);

        // Status Bar
        g_hStatusWnd = ::CreateWindowExW(
            0, STATUSCLASSNAMEW, NULL,
            WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
            0, 0, 0, 0,
            hWnd, (HMENU)IDC_STATUSBAR,
            (HINSTANCE)::GetWindowLongPtr(hWnd, GWLP_HINSTANCE), NULL
        );

        int sbParts[4] = { 160, 360, 480, -1 };
        ::SendMessageW(g_hStatusWnd, SB_SETPARTS, 4, (LPARAM)sbParts);

        // Restore Session
        SessionManager::Instance().Initialize();
        if (!SessionManager::Instance().RestoreSession(&g_tabMgr)) {
            g_tabMgr.AddTab();
        }

        ::SetTimer(hWnd, TIMER_AUTOSAVE, 30000, NULL);
        UpdateStatusBar();
        return 0;
    }

    case WM_SIZE: {
        int width = LOWORD(lParam);
        int height = HIWORD(lParam);

        int toolbarHeight = 0;
        if (g_hToolbarWnd) {
            ::SendMessageW(g_hToolbarWnd, TB_AUTOSIZE, 0, 0);
            RECT rcTb;
            ::GetWindowRect(g_hToolbarWnd, &rcTb);
            toolbarHeight = rcTb.bottom - rcTb.top;
            if (toolbarHeight <= 0) toolbarHeight = 28;
        }

        int statusHeight = 0;
        if (g_hStatusWnd) {
            ::SendMessageW(g_hStatusWnd, WM_SIZE, 0, 0);
            RECT rcStatus;
            ::GetWindowRect(g_hStatusWnd, &rcStatus);
            statusHeight = rcStatus.bottom - rcStatus.top;
        }

        g_tabMgr.SetBounds(0, toolbarHeight, width, height - toolbarHeight - statusHeight);
        UpdateStatusBar();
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

        if (pnmh->hwndFrom == g_tabMgr.GetHWND()) {
            if (pnmh->code == TCN_SELCHANGE) {
                int sel = TabCtrl_GetCurSel(g_tabMgr.GetHWND());
                g_tabMgr.SelectTab(sel);
                UpdateStatusBar();
            } else if (pnmh->code == NM_RCLICK) {
                POINT pt;
                ::GetCursorPos(&pt);
                g_tabMgr.ShowContextMenu(pt);
            } else if (pnmh->code == NM_CLICK) {
                if (::GetAsyncKeyState(VK_MBUTTON) & 0x8000) {
                    POINT pt;
                    ::GetCursorPos(&pt);
                    POINT ptClient = pt;
                    ::ScreenToClient(g_tabMgr.GetHWND(), &ptClient);
                    int tabIdx = g_tabMgr.HitTestTab(ptClient);
                    if (tabIdx >= 0) {
                        g_tabMgr.CloseTab(tabIdx);
                        UpdateStatusBar();
                    }
                }
            } else if (pnmh->code == NM_DBLCLK) {
                POINT pt;
                ::GetCursorPos(&pt);
                POINT ptClient = pt;
                ::ScreenToClient(g_tabMgr.GetHWND(), &ptClient);
                int tabIdx = g_tabMgr.HitTestTab(ptClient);
                if (tabIdx >= 0) {
                    g_tabMgr.RenameTabFile(tabIdx);
                } else {
                    g_tabMgr.AddTab();
                }
            }
        }

        if (pnmh->code == SCN_UPDATEUI) {
            UpdateStatusBar();
            EditorView* editor = g_tabMgr.GetActiveEditor();
            if (editor) {
                editor->HighlightOccurrences();
            }
        } else if (pnmh->code == SCN_MODIFIED) {
            EditorView* editor = g_tabMgr.GetActiveEditor();
            if (editor) {
                if (editor->AutoDetectLanguage()) {
                    UpdateStatusBar();
                }
            }
        } else if (pnmh->code == SCN_MARGINCLICK) {
            SCNotification* pSCN = (SCNotification*)lParam;
            if (pSCN->margin == 1) {
                EditorView* editor = g_tabMgr.GetActiveEditor();
                if (editor) {
                    ::SendMessage(editor->GetHWND(), SCI_TOGGLEFOLD, ::SendMessage(editor->GetHWND(), SCI_LINEFROMPOSITION, pSCN->position, 0), 0);
                }
            }
        }
        return 0;
    }

    case WM_COMMAND: {
        int wmId = LOWORD(wParam);
        EditorView* editor = g_tabMgr.GetActiveEditor();

        switch (wmId) {
        case IDM_FILE_NEW:
            g_tabMgr.AddTab();
            UpdateStatusBar();
            break;

        case IDM_FILE_OPEN: {
            std::wstring filePath;
            if (ShowOpenFileDialog(hWnd, filePath)) {
                size_t slashPos = filePath.find_last_of(L"\\/");
                std::wstring title = (slashPos != std::wstring::npos) ? filePath.substr(slashPos + 1) : filePath;
                g_tabMgr.AddTab(title, filePath);
                UpdateStatusBar();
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
            UpdateStatusBar();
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

        case IDM_EDIT_AUTOFORMAT: if (editor) { editor->AutoFormatCode(); UpdateStatusBar(); } break;
        case IDM_EDIT_UPPERCASE: if (editor) editor->MakeUppercase(); break;
        case IDM_EDIT_LOWERCASE: if (editor) editor->MakeLowercase(); break;
        case IDM_EDIT_TRIMTRAILING: if (editor) editor->TrimTrailingWhitespace(); break;
        case IDM_EDIT_SORTLINES: if (editor) editor->SortLines(); break;
        case IDM_EDIT_INSERTDATETIME: if (editor) editor->InsertDateTime(); break;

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

        case IDM_VIEW_FOLDING:
            if (editor) editor->ToggleFolding();
            break;

        case IDM_VIEW_ZOOMIN: if (editor) { editor->ZoomIn(); UpdateStatusBar(); } break;
        case IDM_VIEW_ZOOMOUT: if (editor) { editor->ZoomOut(); UpdateStatusBar(); } break;
        case IDM_VIEW_ZOOMRESET: if (editor) { editor->ResetZoom(); UpdateStatusBar(); } break;

        case IDM_LANG_PLAIN: if (editor) { editor->SetLanguage("plain"); UpdateStatusBar(); } break;
        case IDM_LANG_CPP: if (editor) { editor->SetLanguage("cpp"); UpdateStatusBar(); } break;
        case IDM_LANG_PYTHON: if (editor) { editor->SetLanguage("python"); UpdateStatusBar(); } break;
        case IDM_LANG_HTML: if (editor) { editor->SetLanguage("html"); UpdateStatusBar(); } break;
        case IDM_LANG_JS: if (editor) { editor->SetLanguage("javascript"); UpdateStatusBar(); } break;
        case IDM_LANG_JSON: if (editor) { editor->SetLanguage("json"); UpdateStatusBar(); } break;
        case IDM_LANG_CSS: if (editor) { editor->SetLanguage("css"); UpdateStatusBar(); } break;
        case IDM_LANG_MARKDOWN: if (editor) { editor->SetLanguage("markdown"); UpdateStatusBar(); } break;
        case IDM_LANG_XML: if (editor) { editor->SetLanguage("xml"); UpdateStatusBar(); } break;

        case IDM_HELP_ABOUT:
            ::MessageBoxW(hWnd,
                L"Notepad Ultra v3.0 Ultra\n\n"
                L"A lightweight, portable text editor built with Win32 API and Scintilla.\n"
                L"Features Auto Language Detection, Code Auto-Formatter, Custom Icon, and Toolbar.",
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
    HMODULE hUser32 = ::GetModuleHandleW(L"user32.dll");
    if (hUser32) {
        typedef BOOL(WINAPI* SetProcessDpiAwarenessContextFn)(HANDLE);
        SetProcessDpiAwarenessContextFn pSetDpi = (SetProcessDpiAwarenessContextFn)::GetProcAddress(hUser32, "SetProcessDpiAwarenessContext");
        if (pSetDpi) {
            pSetDpi((HANDLE)-4);
        }
    }

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_BAR_CLASSES | ICC_TAB_CLASSES | ICC_COOL_CLASSES;
    ::InitCommonControlsEx(&icex);

    WNDCLASSEXW wcex = { sizeof(WNDCLASSEXW) };
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = MainWndProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = ::LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_MAIN_ICON));
    wcex.hIconSm = (HICON)::LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_MAIN_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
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
        CW_USEDEFAULT, CW_USEDEFAULT, 1080, 720,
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
