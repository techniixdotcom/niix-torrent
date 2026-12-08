#include "environment.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>

#include <wx/stdpaths.h>
#include <wx/uilocale.h>
#include <wx/utils.h>

#ifdef _WIN32
#include <Windows.h>
#endif

#include "../buildinfo.hpp"
#include "log.hpp"
#include "utils.hpp"

namespace fs = std::filesystem;
using pt::Core::Environment;

#ifdef _WIN32
namespace
{
    bool IsInstalledIn(HKEY root, fs::path const& executable)
    {
        wchar_t installDirectory[MAX_PATH] = {};
        DWORD bufSize = sizeof(installDirectory);

        if (RegGetValueW(root, L"Software\\NiiXTorrent", L"InstallDirectory", RRF_RT_REG_SZ, nullptr, installDirectory, &bufSize) != ERROR_SUCCESS)
        {
            return false;
        }

        std::error_code ec;
        return fs::equivalent(fs::path(installDirectory) / "NiiXTorrent.exe", executable, ec) && !ec;
    }
}
#endif

std::shared_ptr<Environment> Environment::Create()
{
    auto env = std::shared_ptr<Environment>(new Environment());

    Log::Open(env->GetLogFilePath());
    LOG(info) << "NiiX Torrent " << pt::BuildInfo::version() << " (" << pt::BuildInfo::commitish() << ") starting up...";

    return env;
}

fs::path Environment::GetApplicationDataPath()
{
#ifdef _WIN32
    fs::path executable = Utils::executablePath();

    if (!IsInstalledIn(HKEY_LOCAL_MACHINE, executable) && !IsInstalledIn(HKEY_CURRENT_USER, executable))
    {
        return executable.parent_path();
    }

    return fs::path(wxStandardPaths::Get().GetUserDir(wxStandardPaths::Dir_Cache).ToStdWstring()) / "NiiX Torrent";
#else
    fs::path base;

    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg != nullptr && xdg[0] == '/')
    {
        base = Utils::fromUtf8(xdg);
    }
    else
    {
        base = Utils::fromUtf8(wxGetHomeDir().utf8_string()) / ".local" / "share";
    }

    fs::path dataDir = base / "niixtorrent";

    std::error_code ec;
    fs::create_directories(dataDir, ec);

    return dataDir;
#endif
}

std::string Environment::GetCurrentLocale()
{
    wxString tag = wxUILocale::GetSystemLocaleId().GetTag(wxLOCALE_TAGTYPE_BCP47);

    if (tag.empty())
    {
        LOG(error) << "Failed to get current locale - defaulting to 'en'";
        return "en";
    }

    return tag.utf8_string();
}

fs::path Environment::GetDatabaseFilePath()
{
    return GetApplicationDataPath() / "NiiXTorrent.sqlite";
}

fs::path Environment::GetLogFilePath()
{
    std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm t = {};

#ifdef _WIN32
    localtime_s(&t, &now);
#else
    localtime_r(&now, &t);
#endif

    char name[64];
    std::strftime(name, sizeof(name), "NiiXTorrent.%Y%m%d%H%M%S.log", &t);

    return GetApplicationDataPath() / "logs" / name;
}
