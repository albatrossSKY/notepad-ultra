#include "editor_view.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>
#include "SciLexer.h"
#include "Lexilla.h"

extern "C" int Scintilla_RegisterClasses(void *hInstance);

EditorView::EditorView() {}
EditorView::~EditorView() { Destroy(); }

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
    SendSci(SCI_SETCODEPAGE, SC_CP_UTF8);

    SendSci(SCI_STYLESETFONT, STYLE_DEFAULT, (LPARAM)"Consolas");
    SendSci(SCI_STYLESETSIZE, STYLE_DEFAULT, 11);
    SendSci(SCI_STYLECLEARALL);

    SendSci(SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    SendSci(SCI_SETMARGINWIDTHN, 0, 48);

    ConfigureFolding();

    SendSci(SCI_SETINDENTATIONGUIDES, SC_IV_LOOKBOTH);

    SendSci(SCI_SETCARETLINEVISIBLE, TRUE);
    SendSci(SCI_SETTABWIDTH, 4);
    SendSci(SCI_SETUSETABS, FALSE);

    SendSci(SCI_INDICSETSTYLE, 0, INDIC_ROUNDBOX);
    SendSci(SCI_INDICSETFORE, 0, RGB(0, 122, 204));
    SendSci(SCI_INDICSETALPHA, 0, 80);
    SendSci(SCI_INDICSETOUTLINEALPHA, 0, 200);
}

void EditorView::ConfigureFolding() {
    if (m_foldingEnabled) {
        SendSci(SCI_SETPROPERTY, (WPARAM)"fold", (LPARAM)"1");
        SendSci(SCI_SETPROPERTY, (WPARAM)"fold.compact", (LPARAM)"0");
        SendSci(SCI_SETPROPERTY, (WPARAM)"fold.comment", (LPARAM)"1");
        SendSci(SCI_SETPROPERTY, (WPARAM)"fold.html", (LPARAM)"1");

        SendSci(SCI_SETMARGINTYPEN, 1, SC_MARGIN_SYMBOL);
        SendSci(SCI_SETMARGINMASKN, 1, SC_MASK_FOLDERS);
        SendSci(SCI_SETMARGINWIDTHN, 1, 16);
        SendSci(SCI_SETMARGINSENSITIVEN, 1, TRUE);

        SendSci(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS);
        SendSci(SCI_MARKERDEFINE, SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS);
        SendSci(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE);
        SendSci(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER);
        SendSci(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED);
        SendSci(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED);
        SendSci(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER);
    } else {
        SendSci(SCI_SETMARGINWIDTHN, 1, 0);
    }
}

void EditorView::ToggleFolding() {
    m_foldingEnabled = !m_foldingEnabled;
    ConfigureFolding();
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

    COLORREF foldBg = m_darkMode ? RGB(45, 45, 48) : RGB(220, 220, 220);
    COLORREF foldFg = m_darkMode ? RGB(160, 160, 160) : RGB(80, 80, 80);
    for (int i = 25; i <= 31; ++i) {
        SendSci(SCI_MARKERSETFORE, i, foldBg);
        SendSci(SCI_MARKERSETBACK, i, foldFg);
    }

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

    COLORREF kwColor = m_darkMode ? RGB(86, 156, 214) : RGB(0, 0, 255);
    COLORREF strColor = m_darkMode ? RGB(206, 145, 120) : RGB(163, 21, 21);
    COLORREF commentColor = m_darkMode ? RGB(106, 153, 85) : RGB(0, 128, 0);
    COLORREF numColor = m_darkMode ? RGB(181, 206, 168) : RGB(9, 134, 88);

    SendSci(SCI_STYLESETFORE, SCE_C_WORD, kwColor);
    SendSci(SCI_STYLESETFORE, SCE_C_WORD2, kwColor);
    SendSci(SCI_STYLESETFORE, SCE_C_STRING, strColor);
    SendSci(SCI_STYLESETFORE, SCE_C_COMMENT, commentColor);
    SendSci(SCI_STYLESETFORE, SCE_C_COMMENTLINE, commentColor);
    SendSci(SCI_STYLESETFORE, SCE_C_NUMBER, numColor);

    SendSci(SCI_STYLESETFORE, SCE_P_WORD, kwColor);
    SendSci(SCI_STYLESETFORE, SCE_P_STRING, strColor);
    SendSci(SCI_STYLESETFORE, SCE_P_COMMENTLINE, commentColor);
    SendSci(SCI_STYLESETFORE, SCE_P_NUMBER, numColor);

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
    AutoDetectLanguage();
}

bool EditorView::AutoDetectLanguage() {
    std::string text = GetText();
    if (text.length() < 5) return false;

    std::string detected = "plain";

    if (text.find("#include") != std::string::npos || text.find("int main(") != std::string::npos || text.find("std::") != std::string::npos) {
        detected = "cpp";
    } else if (text.find("def ") != std::string::npos || text.find("import ") != std::string::npos || text.find("if __name__ ==") != std::string::npos) {
        detected = "python";
    } else if (text.find("<!DOCTYPE html>") != std::string::npos || text.find("<html") != std::string::npos || text.find("</div>") != std::string::npos) {
        detected = "html";
    } else if (text.find("function ") != std::string::npos || text.find("const ") != std::string::npos || text.find("console.log(") != std::string::npos) {
        detected = "javascript";
    } else if ((text.find("{") != std::string::npos && text.find("\":") != std::string::npos) || (text.rfind("[", 0) == 0 && text.find("}") != std::string::npos)) {
        detected = "json";
    } else if (text.find("{") != std::string::npos && (text.find("color:") != std::string::npos || text.find("margin:") != std::string::npos)) {
        detected = "css";
    } else if (text.find("# ") != std::string::npos || text.find("## ") != std::string::npos) {
        detected = "markdown";
    }

    if (detected != m_language && detected != "plain") {
        SetLanguage(detected);
        return true;
    }
    return false;
}

void EditorView::AutoFormatCode() {
    SendSci(SCI_BEGINUNDOACTION);
    TrimTrailingWhitespace();

    std::string text = GetText();
    std::stringstream ss(text);
    std::string line;
    std::string formattedText;
    int indentLevel = 0;

    while (std::getline(ss, line)) {
        // Trim leading spaces
        size_t start = line.find_first_not_of(" \t");
        if (start != std::string::npos) {
            line = line.substr(start);
        } else {
            line = "";
        }

        if (line.empty()) {
            formattedText += "\r\n";
            continue;
        }

        // Adjust indent for closing brackets
        if (line[0] == '}' || line[0] == ')') {
            if (indentLevel > 0) indentLevel--;
        }

        std::string indentStr(indentLevel * 4, ' ');
        formattedText += indentStr + line + "\r\n";

        // Adjust indent for opening brackets
        if (line.back() == '{' || line.back() == '(') {
            indentLevel++;
        }
    }

    SetText(formattedText);
    SendSci(SCI_ENDUNDOACTION);
}

bool EditorView::LoadFromFile(const std::wstring& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) return false;

    std::stringstream buffer;
    buffer << file.rdbuf();
    SetText(buffer.str());
    m_filePath = filePath;
    SendSci(SCI_SETSAVEPOINT);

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
        else AutoDetectLanguage();
    } else {
        AutoDetectLanguage();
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

bool EditorView::IsModified() const { return SendSci(SCI_GETMODIFY) != 0; }
void EditorView::SetModified(bool modified) { if (!modified) SendSci(SCI_SETSAVEPOINT); }

void EditorView::Undo() { SendSci(SCI_UNDO); }
void EditorView::Redo() { SendSci(SCI_REDO); }
void EditorView::Cut() { SendSci(SCI_CUT); }
void EditorView::Copy() { SendSci(SCI_COPY); }
void EditorView::Paste() { SendSci(SCI_PASTE); }
void EditorView::SelectAll() { SendSci(SCI_SELECTALL); }

void EditorView::DuplicateLine() { SendSci(SCI_SELECTIONDUPLICATE); }
void EditorView::MoveLineUp() { SendSci(SCI_MOVESELECTEDLINESUP); }
void EditorView::MoveLineDown() { SendSci(SCI_MOVESELECTEDLINESDOWN); }

void EditorView::MakeUppercase() { SendSci(SCI_UPPERCASE); }
void EditorView::MakeLowercase() { SendSci(SCI_LOWERCASE); }

void EditorView::InsertDateTime() {
    std::time_t now = std::time(nullptr);
    struct tm timeInfo;
    localtime_s(&timeInfo, &now);

    char buffer[64];
    std::strftime(buffer, sizeof(buffer), "%H:%M %Y-%m-%d", &timeInfo);
    SendSci(SCI_REPLACESEL, 0, (LPARAM)buffer);
}

void EditorView::SortLines() {
    LRESULT selStart = SendSci(SCI_GETSELECTIONSTART);
    LRESULT selEnd = SendSci(SCI_GETSELECTIONEND);

    int startLine = (int)SendSci(SCI_LINEFROMPOSITION, selStart);
    int endLine = (int)SendSci(SCI_LINEFROMPOSITION, selEnd);

    if (startLine == endLine) {
        startLine = 0;
        endLine = GetLineCount() - 1;
    }

    std::vector<std::string> lines;
    for (int i = startLine; i <= endLine; ++i) {
        LRESULT lineLen = SendSci(SCI_LINELENGTH, i);
        std::string lineStr(lineLen, '\0');
        SendSci(SCI_GETLINE, i, (LPARAM)lineStr.data());
        
        while (!lineStr.empty() && (lineStr.back() == '\r' || lineStr.back() == '\n')) {
            lineStr.pop_back();
        }
        lines.push_back(lineStr);
    }

    std::sort(lines.begin(), lines.end());

    std::string sortedContent;
    for (size_t i = 0; i < lines.size(); ++i) {
        sortedContent += lines[i];
        if (i < lines.size() - 1 || endLine < GetLineCount() - 1) {
            sortedContent += "\r\n";
        }
    }

    LRESULT replaceStart = SendSci(SCI_POSITIONFROMLINE, startLine);
    LRESULT replaceEnd = SendSci(SCI_POSITIONFROMLINE, endLine) + SendSci(SCI_LINELENGTH, endLine);

    SendSci(SCI_BEGINUNDOACTION);
    SendSci(SCI_SETTARGETSTART, replaceStart);
    SendSci(SCI_SETTARGETEND, replaceEnd);
    SendSci(SCI_REPLACETARGET, sortedContent.length(), (LPARAM)sortedContent.c_str());
    SendSci(SCI_ENDUNDOACTION);
}

void EditorView::TrimTrailingWhitespace() {
    SendSci(SCI_BEGINUNDOACTION);
    int lineCount = GetLineCount();
    for (int i = 0; i < lineCount; ++i) {
        LRESULT lineStart = SendSci(SCI_POSITIONFROMLINE, i);
        LRESULT lineLen = SendSci(SCI_LINELENGTH, i);
        LRESULT lineEnd = lineStart + lineLen;

        while (lineEnd > lineStart) {
            char ch = (char)SendSci(SCI_GETCHARAT, lineEnd - 1);
            if (ch == ' ' || ch == '\t') {
                lineEnd--;
            } else {
                break;
            }
        }
        if (lineStart + lineLen > lineEnd) {
            SendSci(SCI_SETTARGETSTART, lineEnd);
            SendSci(SCI_SETTARGETEND, lineStart + lineLen);
            SendSci(SCI_REPLACETARGET, 0, (LPARAM)"");
        }
    }
    SendSci(SCI_ENDUNDOACTION);
}

void EditorView::ZoomIn() { SendSci(SCI_ZOOMIN); }
void EditorView::ZoomOut() { SendSci(SCI_ZOOMOUT); }
void EditorView::ResetZoom() { SendSci(SCI_SETZOOM, 0); }
int EditorView::GetZoom() const { return (int)SendSci(SCI_GETZOOM); }

void EditorView::ToggleWordWrap() {
    m_wordWrap = !m_wordWrap;
    SendSci(SCI_SETWRAPMODE, m_wordWrap ? SC_WRAP_WORD : SC_WRAP_NONE);
}

int EditorView::GetCaretLine() const {
    LRESULT pos = SendSci(SCI_GETCURRENTPOS);
    return (int)SendSci(SCI_LINEFROMPOSITION, pos) + 1;
}

int EditorView::GetCaretColumn() const {
    LRESULT pos = SendSci(SCI_GETCURRENTPOS);
    return (int)SendSci(SCI_GETCOLUMN, pos) + 1;
}

int EditorView::GetLineCount() const { return (int)SendSci(SCI_GETLINECOUNT); }
int EditorView::GetTextLength() const { return (int)SendSci(SCI_GETTEXTLENGTH); }

void EditorView::HighlightOccurrences() {
    LRESULT selStart = SendSci(SCI_GETSELECTIONSTART);
    LRESULT selEnd = SendSci(SCI_GETSELECTIONEND);
    LRESULT docLen = SendSci(SCI_GETTEXTLENGTH);

    SendSci(SCI_SETINDICATORCURRENT, 0);
    SendSci(SCI_INDICATORCLEARRANGE, 0, docLen);

    if (selStart == selEnd) return;

    size_t selLen = selEnd - selStart;
    if (selLen < 2 || selLen > 100) return;

    std::string selText(selLen, '\0');
    SendSci(SCI_GETSELTEXT, 0, (LPARAM)selText.data());

    SendSci(SCI_SETSEARCHFLAGS, SCFIND_MATCHCASE | SCFIND_WHOLEWORD);
    SendSci(SCI_SETTARGETSTART, 0);
    SendSci(SCI_SETTARGETEND, docLen);

    while (SendSci(SCI_SEARCHINTARGET, selLen, (LPARAM)selText.c_str()) != -1) {
        LRESULT matchStart = SendSci(SCI_GETTARGETSTART);
        LRESULT matchEnd = SendSci(SCI_GETTARGETEND);
        SendSci(SCI_INDICATORFILLRANGE, matchStart, matchEnd - matchStart);

        SendSci(SCI_SETTARGETSTART, matchEnd);
        SendSci(SCI_SETTARGETEND, docLen);
    }
}

int EditorView::CountMatches(const std::string& findText, bool matchCase, bool wholeWord, bool useRegex) {
    if (findText.empty()) return 0;

    int flags = 0;
    if (matchCase) flags |= SCFIND_MATCHCASE;
    if (wholeWord) flags |= SCFIND_WHOLEWORD;
    if (useRegex) flags |= SCFIND_REGEXP | SCFIND_POSIX;

    SendSci(SCI_SETSEARCHFLAGS, flags);
    LRESULT docLen = SendSci(SCI_GETTEXTLENGTH);
    SendSci(SCI_SETTARGETSTART, 0);
    SendSci(SCI_SETTARGETEND, docLen);

    int count = 0;
    while (SendSci(SCI_SEARCHINTARGET, findText.length(), (LPARAM)findText.c_str()) != -1) {
        count++;
        LRESULT targetEnd = SendSci(SCI_GETTARGETEND);
        SendSci(SCI_SETTARGETSTART, targetEnd);
        SendSci(SCI_SETTARGETEND, docLen);
    }
    return count;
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
