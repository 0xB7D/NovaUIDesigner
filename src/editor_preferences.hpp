#pragma once
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <nova/nova.hpp>

namespace Designer
{
    inline constexpr const char* EditorThemeNames[] = {
        "Classic", "Eclipse Orbit", "Nebula", "Vanguard", "Mono", "Ember", "Slate"
    };
    inline constexpr const char* EditorThemeKeys[] = {
        "classic", "eclipse-orbit", "nebula", "vanguard", "mono", "ember", "slate"
    };
    inline constexpr int EditorThemeCount = 7;
    inline bool ValidEditorTheme(int value) { return value >= 0 && value < EditorThemeCount; }

    inline std::filesystem::path EditorPreferencesPath()
    {
        namespace fs = std::filesystem;
#ifdef _WIN32
        if (const auto* root = _wgetenv(L"LOCALAPPDATA"); root && *root)
            return fs::path(root) / "NovaUIDesigner" / "preferences.ini";
        if (const auto* root = _wgetenv(L"APPDATA"); root && *root)
            return fs::path(root) / "NovaUIDesigner" / "preferences.ini";
#else
        if (const auto* root = std::getenv("XDG_CONFIG_HOME"); root && *root && fs::path(root).is_absolute())
            return fs::path(root) / "NovaUIDesigner" / "preferences.ini";
        if (const auto* root = std::getenv("HOME"); root && *root)
            return fs::path(root) / ".config" / "NovaUIDesigner" / "preferences.ini";
#endif
        return {};
    }

    inline int ReadEditorTheme(const std::filesystem::path& path)
    {
        if (path.empty()) return -1;
        std::ifstream in(path);
        std::string key, value, extra;
        if (!(in >> key >> value) || key != "theme" || (in >> extra)) return -1;
        for (int i = 0; i < EditorThemeCount; ++i)
            if (value == EditorThemeKeys[i]) return i;
        return -1;
    }

    inline bool WriteEditorTheme(const std::filesystem::path& path, int value)
    {
        if (path.empty() || !ValidEditorTheme(value)) return false;
        std::error_code ec;
        if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) return false;
        std::ofstream out(path, std::ios::trunc);
        if (!out) return false;
        out << "theme " << EditorThemeKeys[value] << '\n';
        out.close();
        return bool(out);
    }
}
