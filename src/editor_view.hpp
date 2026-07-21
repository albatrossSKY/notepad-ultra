#pragma once

#include <windows.h>
#include <string>
#include <vector>

#include "ILexer.h"
#include "Scintilla.h"

class EditorView {
public:
    EditorView();
    ~EditorView();

    bool Create(HWND hParent, int id);
    void Destroy();
    HWND GetHWND() const { return m_hWnd; }

    void SetBounds(int x, int y, int width, int height);
    void Focus();

    std::string GetText() const;
    void SetText(const std::string& text);
    
    bool LoadFromFile(const std::wstring& filePath);
    bool SaveToFile(const std::wstring& filePath);

    std::wstring GetFilePath() const { return m_filePath; }
    void SetFilePath(const std::wstring& path) { m_filePath = path; }

    bool IsModified() const;
    void SetModified(bool modified);

    void Undo();
    void Redo();
    void Cut();
    void Copy();
    void Paste();
    void SelectAll();

    void DuplicateLine();
    void MoveLineUp();
    void MoveLineDown();

    void MakeUppercase();
    void MakeLowercase();
    void TrimTrailingWhitespace();
    void SortLines();
    void InsertDateTime();

    bool AutoDetectLanguage();
    void AutoFormatCode();

    void ZoomIn();
    void ZoomOut();
    void ResetZoom();
    int GetZoom() const;

    void SetLanguage(const std::string& language);
    std::string GetLanguage() const { return m_language; }

    void SetDarkMode(bool enable);
    bool IsDarkMode() const { return m_darkMode; }

    void ToggleWordWrap();
    bool IsWordWrap() const { return m_wordWrap; }

    void ToggleFolding();
    bool IsFoldingEnabled() const { return m_foldingEnabled; }

    int GetCaretLine() const;
    int GetCaretColumn() const;
    int GetLineCount() const;
    int GetTextLength() const;

    void HighlightOccurrences();
    bool FindNext(const std::string& findText, bool matchCase, bool wholeWord, bool useRegex, bool searchDown);
    bool ReplaceCurrent(const std::string& findText, const std::string& replaceText, bool matchCase, bool wholeWord, bool useRegex);
    int ReplaceAll(const std::string& findText, const std::string& replaceText, bool matchCase, bool wholeWord, bool useRegex);
    int CountMatches(const std::string& findText, bool matchCase, bool wholeWord, bool useRegex);

private:
    HWND m_hWnd = NULL;
    std::wstring m_filePath;
    std::string m_language = "plain";
    bool m_darkMode = true;
    bool m_wordWrap = false;
    bool m_foldingEnabled = true;

    LRESULT SendSci(UINT msg, WPARAM wParam = 0, LPARAM lParam = 0) const;
    void SetupBaseStyles();
    void ApplyThemeStyles();
    void ConfigureFolding();
};
