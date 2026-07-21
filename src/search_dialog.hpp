#pragma once

#include <windows.h>
#include <string>

class TabManager;

class SearchDialog {
public:
    static SearchDialog& Instance();

    void Show(HWND hParent, TabManager* tabMgr, bool replaceMode = false);
    void Hide();
    bool IsOpen() const { return m_hDlg != NULL; }

private:
    SearchDialog() = default;
    ~SearchDialog() = default;

    HWND m_hDlg = NULL;
    TabManager* m_tabMgr = nullptr;

    static INT_PTR CALLBACK DialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
    void OnFindNext(HWND hDlg);
    void OnReplace(HWND hDlg);
    void OnReplaceAll(HWND hDlg);
};
