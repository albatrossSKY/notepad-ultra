#include "tab_manager.hpp"
#include "resource.h"
#include <shellapi.h>

static INT_PTR CALLBACK RenameDlgProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static std::wstring* pOutName = nullptr;

    switch (uMsg) {
    case WM_INITDIALOG:
        pOutName = (std::wstring*)lParam;
        if (pOutName) {
            ::SetDlgItemTextW(hDlg, IDC_RENAME_INPUT, pOutName->c_str());
        }
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t buffer[MAX_PATH] = { 0 };
            ::GetDlgItemTextW(hDlg, IDC_RENAME_INPUT, buffer, MAX_PATH);
            if (pOutName) *pOutName = buffer;
            ::EndDialog(hDlg, IDOK);
            return TRUE;
        } else if (LOWORD(wParam) == IDCANCEL) {
            ::EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

TabManager::TabManager() {}
TabManager::~TabManager() {}

bool TabManager::Create(HWND hParent, int id) {
    m_hParentWnd = hParent;
    HINSTANCE hInstance = (HINSTANCE)::GetWindowLongPtr(hParent, GWLP_HINSTANCE);

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_TAB_CLASSES;
    ::InitCommonControlsEx(&icex);

    m_hTabWnd = ::CreateWindowExW(
        0,
        WC_TABCONTROLW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | TCS_TABS | TCS_FOCUSNEVER,
        0, 0, 100, 100,
        hParent,
        (HMENU)(UINT_PTR)id,
        hInstance,
        NULL
    );

    if (!m_hTabWnd) return false;

    HFONT hFont = ::CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    ::SendMessage(m_hTabWnd, WM_SETFONT, (WPARAM)hFont, TRUE);

    return true;
}

void TabManager::SetBounds(int x, int y, int width, int height) {
    if (m_hTabWnd) {
        ::MoveWindow(m_hTabWnd, x, y, width, height, TRUE);
        LayoutEditors();
    }
}

void TabManager::LayoutEditors() {
    if (!m_hTabWnd) return;

    RECT rcTab;
    ::GetClientRect(m_hTabWnd, &rcTab);
    TabCtrl_AdjustRect(m_hTabWnd, FALSE, &rcTab);

    for (int i = 0; i < (int)m_tabs.size(); ++i) {
        if (m_tabs[i]->editor) {
            if (i == m_activeIndex) {
                m_tabs[i]->editor->SetBounds(rcTab.left, rcTab.top, rcTab.right - rcTab.left, rcTab.bottom - rcTab.top);
                ::ShowWindow(m_tabs[i]->editor->GetHWND(), SW_SHOW);
                m_tabs[i]->editor->Focus();
            } else {
                ::ShowWindow(m_tabs[i]->editor->GetHWND(), SW_HIDE);
            }
        }
    }
}

int TabManager::AddTab(const std::wstring& title, const std::wstring& filePath) {
    auto item = std::make_unique<TabItem>();
    item->filePath = filePath;

    if (title.empty()) {
        item->title = L"Untitled " + std::to_wstring(m_untitledCounter++);
        item->isUntitled = true;
    } else {
        item->title = title;
        item->isUntitled = filePath.empty();
    }

    item->editor = std::make_unique<EditorView>();
    if (!item->editor->Create(m_hTabWnd, 1000 + (int)m_tabs.size())) {
        return -1;
    }

    item->editor->SetDarkMode(m_darkMode);
    if (!filePath.empty()) {
        item->editor->LoadFromFile(filePath);
    }

    m_tabs.push_back(std::move(item));
    int newIndex = (int)m_tabs.size() - 1;

    TCITEMW tci;
    tci.mask = TCIF_TEXT;
    tci.pszText = (LPWSTR)m_tabs[newIndex]->title.c_str();
    TabCtrl_InsertItem(m_hTabWnd, newIndex, &tci);

    SelectTab(newIndex);
    return newIndex;
}

void TabManager::CloseTab(int index) {
    if (index < 0 || index >= (int)m_tabs.size()) return;

    m_tabs[index]->editor->Destroy();
    m_tabs.erase(m_tabs.begin() + index);
    TabCtrl_DeleteItem(m_hTabWnd, index);

    if (m_tabs.empty()) {
        m_activeIndex = -1;
        AddTab();
    } else {
        int nextIndex = m_activeIndex;
        if (nextIndex >= (int)m_tabs.size()) {
            nextIndex = (int)m_tabs.size() - 1;
        }
        m_activeIndex = -1;
        SelectTab(nextIndex);
    }
}

void TabManager::CloseOtherTabs(int keepIndex) {
    if (keepIndex < 0 || keepIndex >= (int)m_tabs.size()) return;
    for (int i = (int)m_tabs.size() - 1; i >= 0; --i) {
        if (i != keepIndex) {
            CloseTab(i);
        }
    }
}

void TabManager::CloseAllTabs() {
    for (int i = (int)m_tabs.size() - 1; i >= 0; --i) {
        CloseTab(i);
    }
}

void TabManager::SelectTab(int index) {
    if (index < 0 || index >= (int)m_tabs.size()) return;
    if (m_activeIndex == index) return;

    m_activeIndex = index;
    TabCtrl_SetCurSel(m_hTabWnd, m_activeIndex);
    LayoutEditors();
}

void TabManager::RenameTabFile(int index) {
    TabItem* item = GetTabItem(index);
    if (!item) return;

    std::wstring newName = item->title;
    HINSTANCE hInstance = (HINSTANCE)::GetWindowLongPtr(m_hParentWnd, GWLP_HINSTANCE);
    INT_PTR res = ::DialogBoxParamW(hInstance, MAKEINTRESOURCEW(IDD_RENAME), m_hParentWnd, RenameDlgProc, (LPARAM)&newName);

    if (res == IDOK && !newName.empty() && newName != item->title) {
        if (!item->filePath.empty()) {
            size_t slashPos = item->filePath.find_last_of(L"\\/");
            if (slashPos != std::wstring::npos) {
                std::wstring dirPath = item->filePath.substr(0, slashPos + 1);
                std::wstring newPath = dirPath + newName;
                if (::MoveFileW(item->filePath.c_str(), newPath.c_str())) {
                    item->filePath = newPath;
                    if (item->editor) item->editor->SetFilePath(newPath);
                }
            }
        }
        item->title = newName;
        item->isUntitled = item->filePath.empty();

        TCITEMW tci;
        tci.mask = TCIF_TEXT;
        tci.pszText = (LPWSTR)item->title.c_str();
        TabCtrl_SetItem(m_hTabWnd, index, &tci);
    }
}

void TabManager::CopyFilePath(int index) {
    TabItem* item = GetTabItem(index);
    if (!item || item->filePath.empty()) return;

    if (::OpenClipboard(m_hParentWnd)) {
        ::EmptyClipboard();
        size_t bytes = (item->filePath.length() + 1) * sizeof(wchar_t);
        HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (hMem) {
            memcpy(::GlobalLock(hMem), item->filePath.c_str(), bytes);
            ::GlobalUnlock(hMem);
            ::SetClipboardData(CF_UNICODETEXT, hMem);
        }
        ::CloseClipboard();
    }
}

void TabManager::OpenContainingFolder(int index) {
    TabItem* item = GetTabItem(index);
    if (!item || item->filePath.empty()) return;

    std::wstring param = L"/select,\"" + item->filePath + L"\"";
    ::ShellExecuteW(NULL, L"open", L"explorer.exe", param.c_str(), NULL, SW_SHOWNORMAL);
}

EditorView* TabManager::GetActiveEditor() { return GetEditor(m_activeIndex); }
EditorView* TabManager::GetEditor(int index) {
    if (index >= 0 && index < (int)m_tabs.size()) return m_tabs[index]->editor.get();
    return nullptr;
}
TabItem* TabManager::GetTabItem(int index) {
    if (index >= 0 && index < (int)m_tabs.size()) return m_tabs[index].get();
    return nullptr;
}

void TabManager::UpdateActiveTabTitle() {
    if (m_activeIndex < 0 || m_activeIndex >= (int)m_tabs.size()) return;

    TabItem* item = m_tabs[m_activeIndex].get();
    if (!item || !item->editor) return;

    std::wstring displayTitle = item->title;
    if (item->editor->IsModified()) {
        displayTitle = L"*" + displayTitle;
    }

    TCITEMW tci;
    tci.mask = TCIF_TEXT;
    tci.pszText = (LPWSTR)displayTitle.c_str();
    TabCtrl_SetItem(m_hTabWnd, m_activeIndex, &tci);
}

void TabManager::SetDarkMode(bool enable) {
    m_darkMode = enable;
    for (auto& tab : m_tabs) {
        if (tab->editor) tab->editor->SetDarkMode(enable);
    }
}

int TabManager::HitTestTab(POINT ptClient) {
    TCHITTESTINFO hti;
    hti.pt = ptClient;
    hti.flags = 0;
    return TabCtrl_HitTest(m_hTabWnd, &hti);
}

void TabManager::ShowContextMenu(POINT ptScreen) {
    POINT ptClient = ptScreen;
    ::ScreenToClient(m_hTabWnd, &ptClient);
    int index = HitTestTab(ptClient);
    if (index < 0) index = m_activeIndex;

    HINSTANCE hInstance = (HINSTANCE)::GetWindowLongPtr(m_hParentWnd, GWLP_HINSTANCE);
    HMENU hMenuLoaded = ::LoadMenuW(hInstance, MAKEINTRESOURCEW(IDR_TAB_CONTEXT_MENU));
    if (!hMenuLoaded) return;

    HMENU hSubMenu = ::GetSubMenu(hMenuLoaded, 0);
    if (hSubMenu) {
        int cmd = ::TrackPopupMenu(hSubMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, 0, m_hParentWnd, NULL);
        switch (cmd) {
        case IDM_TAB_RENAME: RenameTabFile(index); break;
        case IDM_TAB_CLOSE: CloseTab(index); break;
        case IDM_TAB_CLOSEOTHERS: CloseOtherTabs(index); break;
        case IDM_TAB_CLOSEALL: CloseAllTabs(); break;
        case IDM_TAB_COPYPATH: CopyFilePath(index); break;
        case IDM_TAB_OPENEXPLORER: OpenContainingFolder(index); break;
        }
    }
    ::DestroyMenu(hMenuLoaded);
}
