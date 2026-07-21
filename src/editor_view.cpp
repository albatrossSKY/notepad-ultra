#include "editor_view.hpp"
#include <fstream>
#include <sstream>
#include "SciLexer.h"
#include "Lexilla.h"

// Scintilla static class registration
extern "C" int Scintilla_RegisterClasses(void *hInstance);

EditorView::EditorView() {}

EditorView::~EditorView() {
    Destroy();
}

LRESULT EditorView::SendSci(UINT msg, WPARAM wParam, LPARAM lParam) const {
    if (!m_hWnd) return 0;
    return ::SendMessage(m_hWnd, msg, wParam, lParam);
}

bool EditorView::Create(HWND hParent, int id) {
    HINSTANCE hInstance = (HINSTANCE)::GetWindowLongPtr(hParent, GWLP_HINSTANCE);
    Scintilla_RegisterClasses(hInstance);

    m_hWnd = ::CreateWindowExA(
        0,
        "Scintilla",
        "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPCHILDREN,
        0, 0, 100, 100,
        hParent,
        (HMENU)(UINT_PTR)id,
        hInstance,
        NULL
    );

    if (!m_hWnd) return false;

    SetupBaseStyles();
    SetDarkMode(true);
    return true;
}

void EditorView::Destroy() {
    if (m_hWnd) {
        ::DestroyWindow(m_hWnd);
        m_hWnd = NULL;
    }
}

void EditorView::SetBounds(int x, int y, int width, int height) {
    if (m_hWnd) {
        ::MoveWindow(m_hWnd, x, y, width, height, TRUE);
    }
}

void EditorView::Focus() {
    if (m_hWnd) {
        ::SetFocus(m_hWnd);
    }
}

void EditorView::SetupBaseStyles() {
    // UTF-8 code page
    SendSci(SCI_SETCODEPAGE, SC_CP_UTF8);

    // Font setup
    SendSci(SCI_STYLESETFONT, STYLE_DEFAULT, (LPARAM)"Consolas");
    SendSci(SCI_STYLESETSIZE, STYLE_DEFAULT, 11);
    SendSci(SCI_STYLECLEARALL);

    // Line number margin (margin 0)
    SendSci(SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    SendSci(SCI_SETMARGINWIDTHN, 0, 48);

    // Caret line highlight
    SendSci(SCI_SETCARETLINEVISIBLE, TRUE);
    SendSci(SCI_SETTABWIDTH, 4);
    SendSci(SCI_SETUSETABS, FALSE);
}

void EditorView::SetDarkMode(bool enable) {
    m_darkMode = enable;
    ApplyThemeStyles();
}

void EditorView::ApplyThemeStyles() {
    COLORREF bg = m_darkMode ? RGB(30, 30, 30) : RGB(255, 255, 255);
    COLORREF fg = m_darkMode ? RGB(214, 214, 214) : RGB(30, 30, 30);
    COLORREF lineNumBg = m_darkMode ? RGB(37, 37, 38) : RGB(240, 240, 240);
    COLORREF lineNumFg = m_darkMode ? RGB(133, 133, 133) : RGB(100, 100, 100);
    COLORREF caretLineBg = m_darkMode ? RGB(45, 45, 48) : RGB(234, 243, 253);

    SendSci(SCI_STYLESETFORE, STYLE_DEFAULT, fg);
    SendSci(SCI_STYLESETBACK, STYLE_DEFAULT, bg);
    SendSci(SCI_STYLECLEARALL);

    SendSci(SCI_STYLESETFORE, STYLE_LINENUMBER, lineNumFg);
    SendSci(SCI_STYLESETBACK, STYLE_LINENUMBER, lineNumBg);

    SendSci(SCI_SETCARETLINEBACK, caretLineBg);
    SendSci(SCI_SETCARETFORE, fg);

    // Re-apply language styling if active
    SetLanguage(m_language);
}

void EditorView::SetLanguage(const std::string& language) {
    m_language = language;

    std::string lexerName = "null";
    if (language == "cpp" || language == "c") lexerName = "cpp";
    else if (language == "python") lexerName = "python";
    else if (language == "html" || language == "xml") lexerName = "hypertext";
    else if (language == "javascript" || language == "json") lexerName = "cpp";
    else if (language == "css") lexerName = "css";
    else if (language == "markdown") lexerName = "markdown";

    if (lexerName != "null") {
        Scintilla::ILexer5* pLexer = CreateLexer(lexerName.c_str());
        if (pLexer) {
            SendSci(SCI_SETILEXER, 0, (LPARAM)pLexer);
        }
    } else {
        SendSci(SCI_SETILEXER, 0, 0);
    }

    // Configure common lexer styles based on theme
    COLORREF kwColor = m_darkMode ? RGB(86, 156, 214) : RGB(0, 0, 255);
    COLORREF strColor = m_darkMode ? RGB(206, 145, 120) : RGB(163, 21, 21);
    COLORREF commentColor = m_darkMode ? RGB(106, 153, 85) : RGB(0, 128, 0);
    COLORREF numColor = m_darkMode ? RGB(181, 206, 168) : RGB(9, 134, 88);

    // CPP / JS / JSON
    SendSci(SCI_STYLESETFORE, SCE_C_WORD, kwColor);
    SendSci(SCI_STYLESETFORE, SCE_C_WORD2, kwColor);
    SendSci(SCI_STYLESETFORE, SCE_C_STRING, strColor);
    SendSci(SCI_STYLESETFORE, SCE_C_COMMENT, commentColor);
    SendSci(SCI_STYLESETFORE, SCE_C_COMMENTLINE, commentColor);
    SendSci(SCI_STYLESETFORE, SCE_C_NUMBER, numColor);

    // Python
    SendSci(SCI_STYLESETFORE, SCE_P_WORD, kwColor);
    SendSci(SCI_STYLESETFORE, SCE_P_STRING, strColor);
    SendSci(SCI_STYLESETFORE, SCE_P_COMMENTLINE, commentColor);
    SendSci(SCI_STYLESETFORE, SCE_P_NUMBER, numColor);

    // HTML / XML
    SendSci(SCI_STYLESETFORE, SCE_H_TAG, kwColor);
    SendSci(SCI_STYLESETFORE, SCE_H_ATTRIBUTE, m_darkMode ? RGB(156, 220, 254) : RGB(255, 0, 0));
    SendSci(SCI_STYLESETFORE, SCE_H_DOUBLESTRING, strColor);
    SendSci(SCI_STYLESETFORE, SCE_H_COMMENT, commentColor);

    SendSci(SCI_COLOURISE, 0, -1);
}

std::string EditorView::GetText() const {
    size_t length = SendSci(SCI_GETTEXTLENGTH);
    std::string text(length, '\0');
    SendSci(SCI_GETTEXT, length + 1, (LPARAM)text.data());
    return text;
}

void EditorView::SetText(const std::string& text) {
    SendSci(SCI_SETTEXT, 0, (LPARAM)text.c_str());
    SendSci(SCI_EMPTYUNDOBUFFER);
    SendSci(SCI_SETSAVEPOINT);
}

bool EditorView::LoadFromFile(const std::wstring& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) return false;

    std::stringstream buffer;
    buffer << file.rdbuf();
    SetText(buffer.str());
    m_filePath = filePath;
    SendSci(SCI_SETSAVEPOINT);

    // Auto-detect language by file extension
    size_t dotPos = filePath.find_last_of(L'.');
    if (dotPos != std::wstring::npos) {
        std::wstring ext = filePath.substr(dotPos + 1);
        if (ext == L"cpp" || ext == L"c" || ext == L"h" || ext == L"hpp") SetLanguage("cpp");
        else if (ext == L"py") SetLanguage("python");
        else if (ext == L"html" || ext == L"htm") SetLanguage("html");
        else if (ext == L"js" || ext == L"ts") SetLanguage("javascript");
        else if (ext == L"json") SetLanguage("json");
        else if (ext == L"css") SetLanguage("css");
        else if (ext == L"md") SetLanguage("markdown");
        else if (ext == L"xml") SetLanguage("xml");
        else SetLanguage("plain");
    }

    return true;
}

bool EditorView::SaveToFile(const std::wstring& filePath) {
    std::string text = GetText();
    std::ofstream file(filePath, std::ios::binary);
    if (!file.is_open()) return false;

    file.write(text.data(), text.size());
    m_filePath = filePath;
    SendSci(SCI_SETSAVEPOINT);
    return true;
}

bool EditorView::IsModified() const {
    return SendSci(SCI_GETMODIFY) != 0;
}

void EditorView::SetModified(bool modified) {
    if (!modified) {
        SendSci(SCI_SETSAVEPOINT);
    }
}

void EditorView::Undo() { SendSci(SCI_UNDO); }
void EditorView::Redo() { SendSci(SCI_REDO); }
void EditorView::Cut() { SendSci(SCI_CUT); }
void EditorView::Copy() { SendSci(SCI_COPY); }
void EditorView::Paste() { SendSci(SCI_PASTE); }
void EditorView::SelectAll() { SendSci(SCI_SELECTALL); }

void EditorView::DuplicateLine() {
    SendSci(SCI_SELECTIONDUPLICATE);
}

void EditorView::MoveLineUp() {
    SendSci(SCI_MOVESELECTEDLINESUP);
}

void EditorView::MoveLineDown() {
    SendSci(SCI_MOVESELECTEDLINESDOWN);
}

void EditorView::ToggleWordWrap() {
    m_wordWrap = !m_wordWrap;
    SendSci(SCI_SETWRAPMODE, m_wordWrap ? SC_WRAP_WORD : SC_WRAP_NONE);
}

bool EditorView::FindNext(const std::string& findText, bool matchCase, bool wholeWord, bool useRegex, bool searchDown) {
    if (findText.empty()) return false;

    int flags = 0;
    if (matchCase) flags |= SCFIND_MATCHCASE;
    if (wholeWord) flags |= SCFIND_WHOLEWORD;
    if (useRegex) flags |= SCFIND_REGEXP | SCFIND_POSIX;

    SendSci(SCI_SETSEARCHFLAGS, flags);

    LRESULT selStart = SendSci(SCI_GETSELECTIONSTART);
    LRESULT selEnd = SendSci(SCI_GETSELECTIONEND);
    LRESULT docLen = SendSci(SCI_GETTEXTLENGTH);

    if (searchDown) {
        SendSci(SCI_SETTARGETSTART, selEnd);
        SendSci(SCI_SETTARGETEND, docLen);
    } else {
        SendSci(SCI_SETTARGETSTART, selStart);
        SendSci(SCI_SETTARGETEND, 0);
    }

    LRESULT pos = SendSci(SCI_SEARCHINTARGET, findText.length(), (LPARAM)findText.c_str());
    if (pos == -1) {
        // Wrap around search
        if (searchDown) {
            SendSci(SCI_SETTARGETSTART, 0);
            SendSci(SCI_SETTARGETEND, docLen);
        } else {
            SendSci(SCI_SETTARGETSTART, docLen);
            SendSci(SCI_SETTARGETEND, 0);
        }
        pos = SendSci(SCI_SEARCHINTARGET, findText.length(), (LPARAM)findText.c_str());
    }

    if (pos != -1) {
        LRESULT targetStart = SendSci(SCI_GETTARGETSTART);
        LRESULT targetEnd = SendSci(SCI_GETTARGETEND);
        SendSci(SCI_SETSEL, targetStart, targetEnd);
        SendSci(SCI_SCROLLCARET);
        return true;
    }
    return false;
}

bool EditorView::ReplaceCurrent(const std::string& findText, const std::string& replaceText, bool matchCase, bool wholeWord, bool useRegex) {
    LRESULT selStart = SendSci(SCI_GETSELECTIONSTART);
    LRESULT selEnd = SendSci(SCI_GETSELECTIONEND);
    if (selStart == selEnd) {
        return FindNext(findText, matchCase, wholeWord, useRegex, true);
    }

    if (useRegex) {
        SendSci(SCI_TARGETFROMSELECTION);
        SendSci(SCI_REPLACETARGETRE, replaceText.length(), (LPARAM)replaceText.c_str());
    } else {
        SendSci(SCI_REPLACESEL, 0, (LPARAM)replaceText.c_str());
    }

    return FindNext(findText, matchCase, wholeWord, useRegex, true);
}

int EditorView::ReplaceAll(const std::string& findText, const std::string& replaceText, bool matchCase, bool wholeWord, bool useRegex) {
    if (findText.empty()) return 0;

    int flags = 0;
    if (matchCase) flags |= SCFIND_MATCHCASE;
    if (wholeWord) flags |= SCFIND_WHOLEWORD;
    if (useRegex) flags |= SCFIND_REGEXP | SCFIND_POSIX;

    SendSci(SCI_SETSEARCHFLAGS, flags);
    SendSci(SCI_BEGINUNDOACTION);

    int count = 0;
    LRESULT docLen = SendSci(SCI_GETTEXTLENGTH);
    SendSci(SCI_SETTARGETSTART, 0);
    SendSci(SCI_SETTARGETEND, docLen);

    while (SendSci(SCI_SEARCHINTARGET, findText.length(), (LPARAM)findText.c_str()) != -1) {
        LRESULT targetStart = SendSci(SCI_GETTARGETSTART);
        LRESULT targetEnd = SendSci(SCI_GETTARGETEND);

        LRESULT replaceLen = useRegex ? 
            SendSci(SCI_REPLACETARGETRE, replaceText.length(), (LPARAM)replaceText.c_str()) :
            SendSci(SCI_REPLACETARGET, replaceText.length(), (LPARAM)replaceText.c_str());

        count++;
        docLen = SendSci(SCI_GETTEXTLENGTH);
        SendSci(SCI_SETTARGETSTART, targetStart + replaceLen);
        SendSci(SCI_SETTARGETEND, docLen);
    }

    SendSci(SCI_ENDUNDOACTION);
    return count;
}
