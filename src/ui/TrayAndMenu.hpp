#pragma once

#include <windows.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include "core/Audio.hpp"
#include "core/Types.hpp"

namespace MenuIds
{
    constexpr UINT WM_TRAYICON = WM_APP + 1;
    constexpr UINT TRAY_ICON_ID = 1;

    constexpr UINT DEVICE_DEFAULT = 1000;
    constexpr UINT DEVICE_BASE = 1001;
    constexpr UINT DEVICE_REFRESH = 1999;

    constexpr UINT MODE_SPECTRUM = 2001;
    constexpr UINT MODE_OSCILLOSCOPE = 2002;
    constexpr UINT MODE_RADIAL = 2003;
    constexpr UINT MODE_OVERLAY = 2004;
    constexpr UINT MODE_CLICKTHROUGH = 2005;
    constexpr UINT MODE_NCS = 2006;

    constexpr UINT THEME_YELLOWGREEN = 2010;
    constexpr UINT THEME_ELECTRICCYAN = 2011;
    constexpr UINT THEME_CRIMSONRED = 2012;
    constexpr UINT THEME_ROYALPURPLE = 2013;

    constexpr UINT APP_EXIT = 2099;
}

class TrayAndMenu
{
public:
    TrayAndMenu() = default;
    ~TrayAndMenu();

    void Initialize(HWND hwnd);
    void RefreshDevices(const std::wstring &selectedDeviceId);
    void UpdateChecks(VisualMode mode, NCSTheme theme, bool isOverlay, bool isClickThrough);

    void ShowDevicePopup(HWND hwnd, int screenX, int screenY);
    void ShowModePopup(HWND hwnd, int screenX, int screenY);
    void ShowTrayPopup(HWND hwnd);

    const std::vector<AudioDeviceInfo> &Devices() const { return m_devices; }

private:
    HMENU m_deviceMenu = nullptr;
    HMENU m_modeMenu = nullptr;
    HMENU m_themeMenu = nullptr;
    NOTIFYICONDATAW m_trayData{};
    bool m_trayRegistered = false;
    std::vector<AudioDeviceInfo> m_devices;
};