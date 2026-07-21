#include "session_manager.hpp"
#include "tab_manager.hpp"
#include <shlobj.h>
#include <fstream>
#include <sstream>

SessionManager& SessionManager::Instance() {
    static SessionManager instance;
    return instance;
}

void SessionManager::Initialize() {
    wchar_t appData[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appData))) {
        m_appDataPath = std::wstring(appData) + L"\\NotepadUltra";
        m_draftsPath = m_appDataPath + L"\\drafts";
        m_sessionFilePath = m_appDataPath + L"\\session.txt";
    }
    EnsureDirectories();
}

void SessionManager::EnsureDirectories() {
    ::CreateDirectoryW(m_appDataPath.c_str(), NULL);
    ::CreateDirectoryW(m_draftsPath.c_str(), NULL);
}

void SessionManager::ClearDraftsDirectory() {
    std::wstring searchPattern = m_draftsPath + L"\\*.*";
    WIN32_FIND_DATAW ffd;
    HANDLE hFind = ::FindFirstFileW(searchPattern.c_str(), &ffd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                std::wstring fullPath = m_draftsPath + L"\\" + ffd.cFileName;
                ::DeleteFileW(fullPath.c_str());
            }
        } while (::FindNextFileW(hFind, &ffd));
        ::FindClose(hFind);
    }
}

void SessionManager::SaveSession(TabManager* tabMgr) {
    if (!tabMgr || m_sessionFilePath.empty()) return;

    EnsureDirectories();
    ClearDraftsDirectory();

    std::wofstream sessionFile(m_sessionFilePath, std::ios::trunc);
    if (!sessionFile.is_open()) return;

    sessionFile << L"ActiveIndex=" << tabMgr->GetActiveIndex() << L"\n";

    for (int i = 0; i < tabMgr->GetTabCount(); ++i) {
        TabItem* item = tabMgr->GetTabItem(i);
        EditorView* editor = tabMgr->GetEditor(i);
        if (!item || !editor) continue;

        std::wstring draftFileName = L"";
        if (editor->IsModified() || item->isUntitled) {
            draftFileName = L"draft_" + std::to_wstring(i) + L".txt";
            std::wstring draftFullPath = m_draftsPath + L"\\" + draftFileName;
            
            std::string text = editor->GetText();
            std::ofstream draftFile(draftFullPath, std::ios::binary);
            if (draftFile.is_open()) {
                draftFile.write(text.data(), text.size());
            }
        }

        std::string lang = editor->GetLanguage();
        std::wstring wLang(lang.begin(), lang.end());

        sessionFile << (item->isUntitled ? L"1" : L"0") << L"|"
                    << item->title << L"|"
                    << item->filePath << L"|"
                    << draftFileName << L"|"
                    << wLang << L"\n";
    }
}

bool SessionManager::RestoreSession(TabManager* tabMgr) {
    if (!tabMgr || m_sessionFilePath.empty()) return false;

    std::wifstream sessionFile(m_sessionFilePath);
    if (!sessionFile.is_open()) return false;

    std::wstring line;
    int savedActiveIndex = 0;

    if (std::getline(sessionFile, line)) {
        if (line.rfind(L"ActiveIndex=", 0) == 0) {
            savedActiveIndex = std::stoi(line.substr(12));
        }
    }

    int restoredTabsCount = 0;

    while (std::getline(sessionFile, line)) {
        if (line.empty()) continue;

        std::wstringstream ss(line);
        std::wstring isUntitledStr, title, filePath, draftFileName, lang;

        std::getline(ss, isUntitledStr, L'|');
        std::getline(ss, title, L'|');
        std::getline(ss, filePath, L'|');
        std::getline(ss, draftFileName, L'|');
        std::getline(ss, lang, L'|');

        int tabIdx = tabMgr->AddTab(title, filePath);
        if (tabIdx >= 0) {
            EditorView* editor = tabMgr->GetEditor(tabIdx);
            if (editor) {
                std::string langA;
                for (wchar_t wc : lang) langA += static_cast<char>(wc);
                editor->SetLanguage(langA);

                if (!draftFileName.empty()) {
                    std::wstring draftFullPath = m_draftsPath + L"\\" + draftFileName;
                    std::ifstream draftFile(draftFullPath, std::ios::binary);
                    if (draftFile.is_open()) {
                        std::stringstream buffer;
                        buffer << draftFile.rdbuf();
                        editor->SetText(buffer.str());
                        editor->SetModified(true);
                    }
                }
            }
            restoredTabsCount++;
        }
    }

    if (restoredTabsCount > 0) {
        tabMgr->SelectTab(savedActiveIndex);
        return true;
    }

    return false;
}
