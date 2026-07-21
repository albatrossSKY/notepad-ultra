#pragma once

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <memory>
#include "editor_view.hpp"

struct TabItem {
    std::unique_ptr<EditorView> editor;
    std::wstring filePath;
    std::wstring title;
    bool isUntitled = true;
};

class TabManager {
public:
    TabManager();
    ~TabManager();

    bool Create(HWND hParent, int id);
    HWND GetHWND() const { return m_hTabWnd; }
    void SetBounds(int x, int y, int width, int height);

    int AddTab(const std::wstring& title = L"Untitled", const std::wstring& filePath = L"");
    void CloseTab(int index);
    void CloseOtherTabs(int keepIndex);
    void CloseAllTabs();
    void SelectTab(int index);

    void RenameTabFile(int index);
    void CopyFilePath(int index);
    void OpenContainingFolder(int index);

    EditorView* GetActiveEditor();
    EditorView* GetEditor(int index);
    TabItem* GetTabItem(int index);

    int GetActiveIndex() const { return m_activeIndex; }
    int GetTabCount() const { return static_cast<int>(m_tabs.size()); }

    void UpdateActiveTabTitle();
    void SetDarkMode(bool enable);

    void ShowContextMenu(POINT ptScreen);
    int HitTestTab(POINT ptClient);

private:
    HWND m_hParentWnd = NULL;
    HWND m_hTabWnd = NULL;
    std::vector<std::unique_ptr<TabItem>> m_tabs;
    int m_activeIndex = -1;
    int m_untitledCounter = 1;
    bool m_darkMode = true;

    void LayoutEditors();
};
