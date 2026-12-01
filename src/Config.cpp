#include "Config.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdlib>
#include <fstream>
#include <string>

namespace
{
    std::string WideToUtf8(const std::wstring &wide)
    {
        if (wide.empty())
            return {};
        int bytes = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
        if (bytes <= 0)
            return {};
        std::string utf8(bytes, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), utf8.data(), bytes, nullptr, nullptr);
        return utf8;
    }

    std::wstring Utf8ToWide(const std::string &utf8)
    {
        if (utf8.empty())
            return {};
        int chars = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
        if (chars <= 0)
            return {};
        std::wstring wide(chars, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), chars);
        return wide;
    }
}

std::filesystem::path AppConfig::GetConfigPath()
{
    wchar_t *appData = nullptr;
    size_t len = 0;
    std::filesystem::path dir;

    if (_wdupenv_s(&appData, &len, L"APPDATA") == 0 && appData != nullptr)
    {
        dir = std::filesystem::path(appData) / L"Resonance";
        free(appData);
    }
    else
    {
        wchar_t exePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        dir = std::filesystem::path(exePath).parent_path();
    }
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir / L"resonance.cfg";
}
AppConfig AppConfig::Load()
{
    AppConfig cfg;
    std::ifstream file(GetConfigPath());
    if (!file.is_open())
    {
        return cfg;
    }

    std::string line;
    while (std::getline(file, line))
    {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;

        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);

        try
        {
            if (key == "mode")
            {
                int m = std::stoi(val);
                if (m >= 0 && m <= 3)
                    cfg.mode = static_cast<VisualMode>(m);
            }
            else if (key == "overlay")
            {
                cfg.isOverlay = (std::stoi(val) != 0);
            }
            else if (key == "clickThrough")
            {
                cfg.isClickThrough = (std::stoi(val) != 0);
            }
            else if (key == "left")
            {
                cfg.left = std::stoi(val);
            }
            else if (key == "top")
            {
                cfg.top = std::stoi(val);
            }
            else if (key == "width")
            {
                cfg.width = std::max(200, std::stoi(val));
            }
            else if (key == "height")
            {
                cfg.height = std::max(120, std::stoi(val));
            }
            else if (key == "deviceId")
            {
                cfg.deviceId = Utf8ToWide(val);
            }
            else if (key == "ncsTheme")
            {
                int t = std::stoi(val);
                if (t >= 0 && t <= 3)
                    cfg.ncsTheme = static_cast<NCSTheme>(t);
            }
        }
        catch (...)
        {
            // Ignore malformed lines and keep defaults
        }
    }

    // Click-through requires overlay mode
    if (cfg.isClickThrough)
    {
        cfg.isOverlay = true;
    }

    // Ensure saved coordinates are still visible on a connected monitor
    RECT rc{cfg.left, cfg.top, cfg.left + cfg.width, cfg.top + cfg.height};
    if (MonitorFromRect(&rc, MONITOR_DEFAULTTONULL) == nullptr)
    {
        cfg.left = 160;
        cfg.top = 120;
    }

    return cfg;
}

void AppConfig::Save() const
{
    std::ofstream file(GetConfigPath(), std::ios::trunc);
    if (!file.is_open())
        return;

    file << "mode=" << static_cast<int>(mode) << "\n"
         << "ncsTheme=" << static_cast<int>(ncsTheme) << "\n"
         << "overlay=" << (isOverlay ? 1 : 0) << "\n"
         << "clickThrough=" << (isClickThrough ? 1 : 0) << "\n"
         << "left=" << left << "\n"
         << "top=" << top << "\n"
         << "width=" << width << "\n"
         << "height=" << height << "\n"
         << "deviceId=" << WideToUtf8(deviceId) << "\n";
}