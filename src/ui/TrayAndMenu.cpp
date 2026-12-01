#include "ui/TrayAndMenu.hpp"
#include "resource.h"

TrayAndMenu::~TrayAndMenu()
{
    if (m_trayRegistered)
    {
        Shell_NotifyIconW(NIM_DELETE, &m_trayData);
        m_trayRegistered = false;
    }
    if (m_deviceMenu)
    {
        DestroyMenu(m_deviceMenu);
        m_deviceMenu = nullptr;
    }
    if (m_modeMenu)
    {
        DestroyMenu(m_modeMenu);
        m_modeMenu = nullptr;
    }
}

void TrayAndMenu::Initialize(HWND hwnd)
{
    m_deviceMenu = CreatePopupMenu();
    m_modeMenu = CreatePopupMenu();

    AppendMenuW(m_modeMenu, MF_STRING, MenuIds::MODE_SPECTRUM, L"Spectrum Bars\tSpace");
    AppendMenuW(m_modeMenu, MF_STRING, MenuIds::MODE_OSCILLOSCOPE, L"Oscilloscope Waveform\tSpace");
    AppendMenuW(m_modeMenu, MF_STRING, MenuIds::MODE_RADIAL, L"Circular Radial Ring\tSpace");
    AppendMenuW(m_modeMenu, MF_STRING, MenuIds::MODE_NCS, L"NCS Circle\tSpace");

    m_themeMenu = CreatePopupMenu();
    AppendMenuW(m_themeMenu, MF_STRING, MenuIds::THEME_YELLOWGREEN, L"Yellow-Green (House)\tG");
    AppendMenuW(m_themeMenu, MF_STRING, MenuIds::THEME_ELECTRICCYAN, L"Electric Cyan (Melodic)\tG");
    AppendMenuW(m_themeMenu, MF_STRING, MenuIds::THEME_CRIMSONRED, L"Crimson Red (DnB)\tG");
    AppendMenuW(m_themeMenu, MF_STRING, MenuIds::THEME_ROYALPURPLE, L"Royal Purple (Dubstep)\tG");
    AppendMenuW(m_modeMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(m_themeMenu), L"NCS Sphere Theme");

    AppendMenuW(m_modeMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m_modeMenu, MF_STRING, MenuIds::MODE_OVERLAY, L"Transparent Desktop Overlay\tT");
    AppendMenuW(m_modeMenu, MF_STRING, MenuIds::MODE_CLICKTHROUGH, L"Click-Through Mode\tC");

    m_trayData.cbSize = sizeof(NOTIFYICONDATAW);
    m_trayData.hWnd = hwnd;
    m_trayData.uID = MenuIds::TRAY_ICON_ID;
    m_trayData.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_trayData.uCallbackMessage = MenuIds::WM_TRAYICON;

    HINSTANCE hInst = GetModuleHandleW(nullptr);
    int smW = GetSystemMetrics(SM_CXSMICON);
    int smH = GetSystemMetrics(SM_CYSMICON);
    m_trayData.hIcon = static_cast<HICON>(LoadImageW(
        hInst, MAKEINTRESOURCEW(IDI_RESONANCE_ICON), IMAGE_ICON, smW, smH, LR_DEFAULTCOLOR));
    if (!m_trayData.hIcon)
    {
        m_trayData.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    }

    wcscpy_s(m_trayData.szTip, L"Resonance");
    Shell_NotifyIconW(NIM_ADD, &m_trayData);
    m_trayRegistered = true;
}

void TrayAndMenu::RefreshDevices(const std::wstring &selectedDeviceId)
{
    if (!m_deviceMenu)
        return;

    while (GetMenuItemCount(m_deviceMenu) > 0)
    {
        DeleteMenu(m_deviceMenu, 0, MF_BYPOSITION);
    }

    m_devices = AudioCapture::GetPlaybackDevices();

    UINT defaultFlags = MF_STRING | (selectedDeviceId.empty() ? MF_CHECKED : MF_UNCHECKED);
    AppendMenuW(m_deviceMenu, defaultFlags, MenuIds::DEVICE_DEFAULT, L"Default Playback Device");
    AppendMenuW(m_deviceMenu, MF_SEPARATOR, 0, nullptr);

    for (size_t i = 0; i < m_devices.size(); ++i)
    {
        bool isSelected = (m_devices[i].id == selectedDeviceId);
        UINT flags = MF_STRING | (isSelected ? MF_CHECKED : MF_UNCHECKED);
        AppendMenuW(m_deviceMenu, flags, MenuIds::DEVICE_BASE + static_cast<UINT>(i), m_devices[i].name.c_str());
    }

    AppendMenuW(m_deviceMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m_deviceMenu, MF_STRING, MenuIds::DEVICE_REFRESH, L"Refresh Device List");
}

void TrayAndMenu::UpdateChecks(VisualMode mode, NCSTheme theme, bool isOverlay, bool isClickThrough)
{
    if (!m_modeMenu)
        return;

    CheckMenuItem(m_modeMenu, MenuIds::MODE_SPECTRUM,
                  MF_BYCOMMAND | (mode == VisualMode::SpectrumBars ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(m_modeMenu, MenuIds::MODE_OSCILLOSCOPE,
                  MF_BYCOMMAND | (mode == VisualMode::Oscilloscope ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(m_modeMenu, MenuIds::MODE_RADIAL,
                  MF_BYCOMMAND | (mode == VisualMode::CircularRadial ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(m_modeMenu, MenuIds::MODE_NCS,
                  MF_BYCOMMAND | (mode == VisualMode::NCSCircle ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(m_modeMenu, MenuIds::MODE_OVERLAY,
                  MF_BYCOMMAND | (isOverlay ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(m_modeMenu, MenuIds::MODE_CLICKTHROUGH,
                  MF_BYCOMMAND | (isClickThrough ? MF_CHECKED : MF_UNCHECKED));

    if (m_themeMenu)
    {
        CheckMenuItem(m_themeMenu, MenuIds::THEME_YELLOWGREEN,
                      MF_BYCOMMAND | (theme == NCSTheme::YellowGreen ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(m_themeMenu, MenuIds::THEME_ELECTRICCYAN,
                      MF_BYCOMMAND | (theme == NCSTheme::ElectricCyan ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(m_themeMenu, MenuIds::THEME_CRIMSONRED,
                      MF_BYCOMMAND | (theme == NCSTheme::CrimsonRed ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(m_themeMenu, MenuIds::THEME_ROYALPURPLE,
                      MF_BYCOMMAND | (theme == NCSTheme::RoyalPurple ? MF_CHECKED : MF_UNCHECKED));
    }
}

void TrayAndMenu::ShowDevicePopup(HWND hwnd, int screenX, int screenY)
{
    if (m_deviceMenu)
        TrackPopupMenu(m_deviceMenu, TPM_TOPALIGN | TPM_LEFTALIGN, screenX, screenY, 0, hwnd, nullptr);
}

void TrayAndMenu::ShowModePopup(HWND hwnd, int screenX, int screenY)
{
    if (m_modeMenu)
        TrackPopupMenu(m_modeMenu, TPM_TOPALIGN | TPM_LEFTALIGN, screenX, screenY, 0, hwnd, nullptr);
}

void TrayAndMenu::ShowTrayPopup(HWND hwnd)
{
    POINT cursor{};
    GetCursorPos(&cursor);

    HMENU trayMenu = CreatePopupMenu();
    AppendMenuW(trayMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(m_deviceMenu), L"Audio Device");
    AppendMenuW(trayMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(m_modeMenu), L"Visual Mode");
    AppendMenuW(trayMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(trayMenu, MF_STRING, MenuIds::APP_EXIT, L"Exit Visualizer");

    SetForegroundWindow(hwnd);
    TrackPopupMenu(trayMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, cursor.x, cursor.y, 0, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);

    RemoveMenu(trayMenu, 0, MF_BYPOSITION);
    RemoveMenu(trayMenu, 0, MF_BYPOSITION);
    DestroyMenu(trayMenu);
}