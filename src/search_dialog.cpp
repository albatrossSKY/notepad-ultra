#include "search_dialog.hpp"
#include "tab_manager.hpp"
#include "resource.h"

SearchDialog& SearchDialog::Instance() {
    static SearchDialog instance;
    return instance;
}

void SearchDialog::Show(HWND hParent, TabManager* tabMgr, bool replaceMode) {
    m_tabMgr = tabMgr;
    if (!m_hDlg) {
        HINSTANCE hInstance = (HINSTANCE)::GetWindowLongPtr(hParent, GWLP_HINSTANCE);
        m_hDlg = ::CreateDialogParamW(hInstance, MAKEINTRESOURCEW(IDD_FIND_REPLACE), hParent, DialogProc, (LPARAM)this);
    }

    if (m_hDlg) {
        ::ShowWindow(m_hDlg, SW_SHOW);
        ::SetFocus(::GetDlgItem(m_hDlg, IDC_FIND_TEXT));
    }
}

void SearchDialog::Hide() {
    if (m_hDlg) {
        ::DestroyWindow(m_hDlg);
        m_hDlg = NULL;
    }
}

static std::string GetDlgText(HWND hDlg, int itemID) {
    char buffer[1024] = {0};
    ::GetDlgItemTextA(hDlg, itemID, buffer, sizeof(buffer));
    return std::string(buffer);
}

void SearchDialog::OnFindNext(HWND hDlg) {
    if (!m_tabMgr) return;
    EditorView* editor = m_tabMgr->GetActiveEditor();
    if (!editor) return;

    std::string findText = GetDlgText(hDlg, IDC_FIND_TEXT);
    bool matchCase = (::IsDlgButtonChecked(hDlg, IDC_MATCH_CASE) == BST_CHECKED);
    bool wholeWord = (::IsDlgButtonChecked(hDlg, IDC_WHOLE_WORD) == BST_CHECKED);
    bool useRegex = (::IsDlgButtonChecked(hDlg, IDC_USE_REGEX) == BST_CHECKED);

    int count = editor->CountMatches(findText, matchCase, wholeWord, useRegex);
    wchar_t statusMsg[128];
    if (count > 0) {
        swprintf_s(statusMsg, L"Found %d occurrence(s).", count);
    } else {
        swprintf_s(statusMsg, L"No matches found.");
    }
    ::SetDlgItemTextW(hDlg, IDC_MATCH_STATUS, statusMsg);

    if (!editor->FindNext(findText, matchCase, wholeWord, useRegex, true)) {
        ::MessageBoxW(hDlg, L"Cannot find search pattern.", L"Notepad Ultra", MB_OK | MB_ICONINFORMATION);
    }
}

void SearchDialog::OnReplace(HWND hDlg) {
    if (!m_tabMgr) return;
    EditorView* editor = m_tabMgr->GetActiveEditor();
    if (!editor) return;

    std::string findText = GetDlgText(hDlg, IDC_FIND_TEXT);
    std::string replaceText = GetDlgText(hDlg, IDC_REPLACE_TEXT);
    bool matchCase = (::IsDlgButtonChecked(hDlg, IDC_MATCH_CASE) == BST_CHECKED);
    bool wholeWord = (::IsDlgButtonChecked(hDlg, IDC_WHOLE_WORD) == BST_CHECKED);
    bool useRegex = (::IsDlgButtonChecked(hDlg, IDC_USE_REGEX) == BST_CHECKED);

    editor->ReplaceCurrent(findText, replaceText, matchCase, wholeWord, useRegex);

    int count = editor->CountMatches(findText, matchCase, wholeWord, useRegex);
    wchar_t statusMsg[128];
    swprintf_s(statusMsg, L"Found %d occurrence(s).", count);
    ::SetDlgItemTextW(hDlg, IDC_MATCH_STATUS, statusMsg);
}

void SearchDialog::OnReplaceAll(HWND hDlg) {
    if (!m_tabMgr) return;
    EditorView* editor = m_tabMgr->GetActiveEditor();
    if (!editor) return;

    std::string findText = GetDlgText(hDlg, IDC_FIND_TEXT);
    std::string replaceText = GetDlgText(hDlg, IDC_REPLACE_TEXT);
    bool matchCase = (::IsDlgButtonChecked(hDlg, IDC_MATCH_CASE) == BST_CHECKED);
    bool wholeWord = (::IsDlgButtonChecked(hDlg, IDC_WHOLE_WORD) == BST_CHECKED);
    bool useRegex = (::IsDlgButtonChecked(hDlg, IDC_USE_REGEX) == BST_CHECKED);

    int count = editor->ReplaceAll(findText, replaceText, matchCase, wholeWord, useRegex);
    wchar_t msg[128];
    swprintf_s(msg, L"Replaced %d occurrence(s).", count);
    ::SetDlgItemTextW(hDlg, IDC_MATCH_STATUS, msg);
    ::MessageBoxW(hDlg, msg, L"Replace All Results", MB_OK | MB_ICONINFORMATION);
}

INT_PTR CALLBACK SearchDialog::DialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    SearchDialog* self = reinterpret_cast<SearchDialog*>(::GetWindowLongPtr(hDlg, GWLP_USERDATA));

    switch (uMsg) {
    case WM_INITDIALOG:
        self = reinterpret_cast<SearchDialog*>(lParam);
        ::SetWindowLongPtr(hDlg, GWLP_USERDATA, (LONG_PTR)self);
        return TRUE;

    case WM_COMMAND:
        if (!self) return FALSE;

        if (HIWORD(wParam) == EN_CHANGE && LOWORD(wParam) == IDC_FIND_TEXT) {
            EditorView* editor = self->m_tabMgr ? self->m_tabMgr->GetActiveEditor() : nullptr;
            if (editor) {
                std::string findText = GetDlgText(hDlg, IDC_FIND_TEXT);
                bool matchCase = (::IsDlgButtonChecked(hDlg, IDC_MATCH_CASE) == BST_CHECKED);
                bool wholeWord = (::IsDlgButtonChecked(hDlg, IDC_WHOLE_WORD) == BST_CHECKED);
                bool useRegex = (::IsDlgButtonChecked(hDlg, IDC_USE_REGEX) == BST_CHECKED);
                int count = editor->CountMatches(findText, matchCase, wholeWord, useRegex);
                wchar_t statusMsg[128];
                if (!findText.empty()) {
                    swprintf_s(statusMsg, L"Found %d occurrence(s)", count);
                } else {
                    statusMsg[0] = L'\0';
                }
                ::SetDlgItemTextW(hDlg, IDC_MATCH_STATUS, statusMsg);
            }
        }

        switch (LOWORD(wParam)) {
        case IDC_BTN_FINDNEXT:
            self->OnFindNext(hDlg);
            return TRUE;

        case IDC_BTN_REPLACE:
            self->OnReplace(hDlg);
            return TRUE;

        case IDC_BTN_REPLACEALL:
            self->OnReplaceAll(hDlg);
            return TRUE;

        case IDCANCEL:
            self->Hide();
            return TRUE;
        }
        break;

    case WM_CLOSE:
        if (self) self->Hide();
        return TRUE;
    }

    return FALSE;
}
