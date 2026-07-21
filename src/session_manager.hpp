#pragma once

#include <windows.h>
#include <string>

class TabManager;

class SessionManager {
public:
    static SessionManager& Instance();

    void Initialize();
    void SaveSession(TabManager* tabMgr);
    bool RestoreSession(TabManager* tabMgr);

    std::wstring GetAppDataPath() const { return m_appDataPath; }

private:
    SessionManager() = default;
    ~SessionManager() = default;

    std::wstring m_appDataPath;
    std::wstring m_draftsPath;
    std::wstring m_sessionFilePath;

    void EnsureDirectories();
    void ClearDraftsDirectory();
};
