#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <string>
#include <vector>
#include "Renderer.hpp"
#include "Audio.hpp"
#include "Config.hpp"
#include "resource.h"

constexpr UINT WM_TRAYICON = WM_APP + 1;
constexpr UINT TRAY_ICON_ID = 1;

constexpr UINT ID_DEVICE_DEFAULT = 1000;
constexpr UINT ID_DEVICE_BASE = 1001;
constexpr UINT ID_DEVICE_REFRESH = 1999;

constexpr UINT ID_MODE_SPECTRUM = 2001;
constexpr UINT ID_MODE_OSCILLOSCOPE = 2002;
constexpr UINT ID_MODE_RADIAL = 2003;
constexpr UINT ID_MODE_OVERLAY = 2004;
constexpr UINT ID_MODE_CLICKTHROUGH = 2005;
constexpr UINT ID_MODE_NCS = 2006;

constexpr UINT ID_THEME_YELLOWGREEN = 2010;
constexpr UINT ID_THEME_ELECTRICCYAN = 2011;
constexpr UINT ID_THEME_CRIMSONRED = 2012;
constexpr UINT ID_THEME_ROYALPURPLE = 2013;

constexpr UINT ID_APP_EXIT = 2099;

struct AppContext
{
    Renderer *renderer = nullptr;
    AudioCapture *audio = nullptr;
    HMENU deviceMenu = nullptr;
    HMENU modeMenu = nullptr;
    HMENU themeMenu = nullptr;
    NCSTheme ncsTheme = NCSTheme::YellowGreen;
    std::vector<AudioDeviceInfo> devices;
    std::wstring selectedDeviceId;
    VisualMode mode = VisualMode::CircularRadial;
    bool isOverlay = false;
    bool isClickThrough = false;
    RECT savedWindowRect{};
    NOTIFYICONDATAW trayData{};
    AppConfig initialConfig{};
};

void UpdateModeMenu(HWND, AppContext *ctx)
{
    if (!ctx || !ctx->modeMenu)
        return;
    CheckMenuItem(ctx->modeMenu, ID_MODE_SPECTRUM,
                  MF_BYCOMMAND | (ctx->mode == VisualMode::SpectrumBars ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(ctx->modeMenu, ID_MODE_OSCILLOSCOPE,
                  MF_BYCOMMAND | (ctx->mode == VisualMode::Oscilloscope ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(ctx->modeMenu, ID_MODE_RADIAL,
                  MF_BYCOMMAND | (ctx->mode == VisualMode::CircularRadial ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(ctx->modeMenu, ID_MODE_NCS,
                  MF_BYCOMMAND | (ctx->mode == VisualMode::NCSCircle ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(ctx->modeMenu, ID_MODE_OVERLAY,
                  MF_BYCOMMAND | (ctx->isOverlay ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(ctx->modeMenu, ID_MODE_CLICKTHROUGH,
                  MF_BYCOMMAND | (ctx->isClickThrough ? MF_CHECKED : MF_UNCHECKED));

    if (ctx->themeMenu)
    {
        CheckMenuItem(ctx->themeMenu, ID_THEME_YELLOWGREEN,
                      MF_BYCOMMAND | (ctx->ncsTheme == NCSTheme::YellowGreen ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(ctx->themeMenu, ID_THEME_ELECTRICCYAN,
                      MF_BYCOMMAND | (ctx->ncsTheme == NCSTheme::ElectricCyan ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(ctx->themeMenu, ID_THEME_CRIMSONRED,
                      MF_BYCOMMAND | (ctx->ncsTheme == NCSTheme::CrimsonRed ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(ctx->themeMenu, ID_THEME_ROYALPURPLE,
                      MF_BYCOMMAND | (ctx->ncsTheme == NCSTheme::RoyalPurple ? MF_CHECKED : MF_UNCHECKED));
    }
}

void ToggleClickThrough(HWND hwnd, AppContext *ctx);
void RenderFrame(HWND hwnd, AppContext *ctx);

void ToggleOverlayMode(HWND hwnd, AppContext *ctx)
{
    if (!ctx || !ctx->renderer)
        return;

    ctx->isOverlay = !ctx->isOverlay;
    ctx->renderer->SetTransparentMode(ctx->isOverlay);
    ctx->renderer->SetHoveredTab(0);

    if (ctx->isOverlay)
    {
        GetWindowRect(hwnd, &ctx->savedWindowRect);
        SetWindowLongPtrW(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);

        SetWindowPos(hwnd, HWND_TOPMOST,
                     ctx->savedWindowRect.left, ctx->savedWindowRect.top,
                     ctx->savedWindowRect.right - ctx->savedWindowRect.left,
                     ctx->savedWindowRect.bottom - ctx->savedWindowRect.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
    else
    {
        if (ctx->isClickThrough)
        {
            ToggleClickThrough(hwnd, ctx);
        }

        SetWindowLongPtrW(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);

        SetWindowPos(hwnd, HWND_NOTOPMOST,
                     ctx->savedWindowRect.left, ctx->savedWindowRect.top,
                     ctx->savedWindowRect.right - ctx->savedWindowRect.left,
                     ctx->savedWindowRect.bottom - ctx->savedWindowRect.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }

    InvalidateRect(hwnd, nullptr, FALSE);
    UpdateModeMenu(hwnd, ctx);
}

void ToggleClickThrough(HWND hwnd, AppContext *ctx)
{
    if (!ctx)
        return;

    if (!ctx->isClickThrough && !ctx->isOverlay)
    {
        ToggleOverlayMode(hwnd, ctx);
    }

    ctx->isClickThrough = !ctx->isClickThrough;
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);

    if (ctx->isClickThrough)
    {
        exStyle |= WS_EX_TRANSPARENT;
    }
    else
    {
        exStyle &= ~WS_EX_TRANSPARENT;
    }

    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);
    UpdateModeMenu(hwnd, ctx);
}

void PopulateDeviceMenu(HWND, AppContext *ctx)
{
    if (!ctx || !ctx->deviceMenu)
        return;

    while (GetMenuItemCount(ctx->deviceMenu) > 0)
    {
        DeleteMenu(ctx->deviceMenu, 0, MF_BYPOSITION);
    }

    ctx->devices = AudioCapture::GetPlaybackDevices();

    UINT defaultFlags = MF_STRING | (ctx->selectedDeviceId.empty() ? MF_CHECKED : MF_UNCHECKED);
    AppendMenuW(ctx->deviceMenu, defaultFlags, ID_DEVICE_DEFAULT, L"Default Playback Device");
    AppendMenuW(ctx->deviceMenu, MF_SEPARATOR, 0, nullptr);

    for (size_t i = 0; i < ctx->devices.size(); ++i)
    {
        bool isSelected = (ctx->devices[i].id == ctx->selectedDeviceId);
        UINT flags = MF_STRING | (isSelected ? MF_CHECKED : MF_UNCHECKED);
        AppendMenuW(ctx->deviceMenu, flags, ID_DEVICE_BASE + static_cast<UINT>(i), ctx->devices[i].name.c_str());
    }

    AppendMenuW(ctx->deviceMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(ctx->deviceMenu, MF_STRING, ID_DEVICE_REFRESH, L"Refresh Device List");
}

void ShowTrayContextMenu(HWND hwnd, AppContext *ctx)
{
    if (!ctx)
        return;

    POINT cursor{};
    GetCursorPos(&cursor);

    HMENU trayMenu = CreatePopupMenu();
    AppendMenuW(trayMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(ctx->deviceMenu), L"Audio Device");
    AppendMenuW(trayMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(ctx->modeMenu), L"Visual Mode");
    AppendMenuW(trayMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(trayMenu, MF_STRING, ID_APP_EXIT, L"Exit Visualizer");

    SetForegroundWindow(hwnd);
    TrackPopupMenu(trayMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, cursor.x, cursor.y, 0, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);

    RemoveMenu(trayMenu, 0, MF_BYPOSITION);
    RemoveMenu(trayMenu, 0, MF_BYPOSITION);
    DestroyMenu(trayMenu);
}

void RenderFrame(HWND, AppContext *ctx)
{
    if (!ctx || !ctx->renderer || !ctx->audio)
        return;

    if (ctx->mode == VisualMode::SpectrumBars)
    {
        ctx->renderer->RenderSpectrum(ctx->audio->GetSpectrumBars());
    }
    else if (ctx->mode == VisualMode::Oscilloscope)
    {
        ctx->renderer->RenderWaveform(ctx->audio->GetWaveform());
    }
    else if (ctx->mode == VisualMode::CircularRadial)
    {
        ctx->renderer->RenderRadial(ctx->audio->GetSpectrumBars());
    }
    else
    {
        ctx->renderer->RenderNCS(ctx->audio->GetSpectrumBars());
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto *ctx = reinterpret_cast<AppContext *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg)
    {
    case WM_CREATE:
    {
        auto *createStruct = reinterpret_cast<CREATESTRUCTW *>(lParam);
        ctx = reinterpret_cast<AppContext *>(createStruct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));

        ctx->deviceMenu = CreatePopupMenu();
        ctx->modeMenu = CreatePopupMenu();

        AppendMenuW(ctx->modeMenu, MF_STRING, ID_MODE_SPECTRUM, L"Spectrum Bars\tSpace");
        AppendMenuW(ctx->modeMenu, MF_STRING, ID_MODE_OSCILLOSCOPE, L"Oscilloscope Waveform\tSpace");
        AppendMenuW(ctx->modeMenu, MF_STRING, ID_MODE_RADIAL, L"Circular Radial Ring\tSpace");
        AppendMenuW(ctx->modeMenu, MF_STRING, ID_MODE_NCS, L"NCS Circle\tSpace");

        ctx->themeMenu = CreatePopupMenu();
        AppendMenuW(ctx->themeMenu, MF_STRING, ID_THEME_YELLOWGREEN, L"Yellow-Green (House)\tG");
        AppendMenuW(ctx->themeMenu, MF_STRING, ID_THEME_ELECTRICCYAN, L"Electric Cyan (Melodic)\tG");
        AppendMenuW(ctx->themeMenu, MF_STRING, ID_THEME_CRIMSONRED, L"Crimson Red (DnB)\tG");
        AppendMenuW(ctx->themeMenu, MF_STRING, ID_THEME_ROYALPURPLE, L"Royal Purple (Dubstep)\tG");
        AppendMenuW(ctx->modeMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(ctx->themeMenu), L"NCS Sphere Theme");

        AppendMenuW(ctx->modeMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(ctx->modeMenu, MF_STRING, ID_MODE_OVERLAY, L"Transparent Desktop Overlay\tT");
        AppendMenuW(ctx->modeMenu, MF_STRING, ID_MODE_CLICKTHROUGH, L"Click-Through Mode\tC");

        ctx->trayData.cbSize = sizeof(NOTIFYICONDATAW);
        ctx->trayData.hWnd = hwnd;
        ctx->trayData.uID = TRAY_ICON_ID;
        ctx->trayData.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        ctx->trayData.uCallbackMessage = WM_TRAYICON;

        HINSTANCE hInst = GetModuleHandleW(nullptr);
        int smW = GetSystemMetrics(SM_CXSMICON);
        int smH = GetSystemMetrics(SM_CYSMICON);
        ctx->trayData.hIcon = static_cast<HICON>(LoadImageW(
            hInst, MAKEINTRESOURCEW(IDI_RESONANCE_ICON), IMAGE_ICON, smW, smH, LR_DEFAULTCOLOR));
        if (!ctx->trayData.hIcon)
        {
            ctx->trayData.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        }

        wcscpy_s(ctx->trayData.szTip, L"Resonance");
        Shell_NotifyIconW(NIM_ADD, &ctx->trayData);

        ctx->mode = ctx->initialConfig.mode;
        ctx->ncsTheme = ctx->initialConfig.ncsTheme;
        ctx->renderer->SetNCSTheme(ctx->ncsTheme);
        ctx->selectedDeviceId = ctx->initialConfig.deviceId;
        ctx->savedWindowRect = {
            ctx->initialConfig.left,
            ctx->initialConfig.top,
            ctx->initialConfig.left + ctx->initialConfig.width,
            ctx->initialConfig.top + ctx->initialConfig.height};

        PopulateDeviceMenu(hwnd, ctx);
        UpdateModeMenu(hwnd, ctx);

        SetTimer(hwnd, 1, 16, nullptr);
        return 0;
    }

    case WM_MOUSEMOVE:
    {
        if (ctx && ctx->renderer && !ctx->isOverlay)
        {
            int x = static_cast<short>(LOWORD(lParam));
            int y = static_cast<short>(HIWORD(lParam));
            int tab = 0;
            if (y >= 0 && y < static_cast<int>(Renderer::TOP_BAR_HEIGHT))
            {
                if (x >= 8 && x <= 118)
                    tab = 1;
                else if (x >= 124 && x <= 228)
                    tab = 2;
            }
            ctx->renderer->SetHoveredTab(tab);

            TRACKMOUSEEVENT tme{sizeof(TRACKMOUSEEVENT), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
        }
        break;
    }

    case WM_MOUSELEAVE:
        if (ctx && ctx->renderer)
            ctx->renderer->SetHoveredTab(0);
        break;

    case WM_LBUTTONDOWN:
    {
        if (ctx && !ctx->isOverlay)
        {
            int x = static_cast<short>(LOWORD(lParam));
            int y = static_cast<short>(HIWORD(lParam));
            if (y >= 0 && y < static_cast<int>(Renderer::TOP_BAR_HEIGHT))
            {
                HMENU targetMenu = nullptr;
                POINT anchor{0, static_cast<LONG>(Renderer::TOP_BAR_HEIGHT)};
                if (x >= 8 && x <= 118)
                {
                    targetMenu = ctx->deviceMenu;
                    anchor.x = 8;
                }
                else if (x >= 124 && x <= 228)
                {
                    targetMenu = ctx->modeMenu;
                    anchor.x = 124;
                }

                if (targetMenu)
                {
                    ClientToScreen(hwnd, &anchor);
                    TrackPopupMenu(targetMenu, TPM_TOPALIGN | TPM_LEFTALIGN, anchor.x, anchor.y, 0, hwnd, nullptr);
                    ctx->renderer->SetHoveredTab(0);
                    return 0;
                }
            }
        }
        break;
    }

    case WM_TRAYICON:
        if (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP)
        {
            ShowTrayContextMenu(hwnd, ctx);
            return 0;
        }
        break;

    case WM_NCHITTEST:
        if (ctx && ctx->isOverlay && !ctx->isClickThrough)
        {
            LRESULT hit = DefWindowProcW(hwnd, msg, wParam, lParam);
            return (hit == HTCLIENT) ? HTCAPTION : hit;
        }
        break;

    case WM_KEYDOWN:
        if (!ctx)
            break;
        if (wParam == VK_SPACE)
        {
            if (ctx->mode == VisualMode::CircularRadial)
                ctx->mode = VisualMode::NCSCircle;
            else if (ctx->mode == VisualMode::NCSCircle)
                ctx->mode = VisualMode::SpectrumBars;
            else if (ctx->mode == VisualMode::SpectrumBars)
                ctx->mode = VisualMode::Oscilloscope;
            else
                ctx->mode = VisualMode::CircularRadial;
            UpdateModeMenu(hwnd, ctx);
            return 0;
        }
        if (wParam == 'T')
        {
            ToggleOverlayMode(hwnd, ctx);
            return 0;
        }
        if (wParam == 'C')
        {
            ToggleClickThrough(hwnd, ctx);
            return 0;
        }
        if (wParam == VK_ESCAPE && ctx->isOverlay)
        {
            ToggleOverlayMode(hwnd, ctx);
            return 0;
        }
        if (wParam == 'G')
        {
            int next = (static_cast<int>(ctx->ncsTheme) + 1) % 4;
            ctx->ncsTheme = static_cast<NCSTheme>(next);
            ctx->renderer->SetNCSTheme(ctx->ncsTheme);
            UpdateModeMenu(hwnd, ctx);
            return 0;
        }
        break;

    case WM_COMMAND:
    {
        if (!ctx || !ctx->audio)
            break;
        UINT cmdId = LOWORD(wParam);

        if (cmdId == ID_APP_EXIT)
        {
            DestroyWindow(hwnd);
            return 0;
        }
        if (cmdId == ID_MODE_SPECTRUM)
        {
            ctx->mode = VisualMode::SpectrumBars;
            UpdateModeMenu(hwnd, ctx);
            return 0;
        }
        if (cmdId == ID_MODE_OSCILLOSCOPE)
        {
            ctx->mode = VisualMode::Oscilloscope;
            UpdateModeMenu(hwnd, ctx);
            return 0;
        }
        if (cmdId == ID_MODE_RADIAL)
        {
            ctx->mode = VisualMode::CircularRadial;
            UpdateModeMenu(hwnd, ctx);
            return 0;
        }
        if (cmdId == ID_MODE_NCS)
        {
            ctx->mode = VisualMode::NCSCircle;
            UpdateModeMenu(hwnd, ctx);
            return 0;
        }
        if (cmdId == ID_MODE_OVERLAY)
        {
            ToggleOverlayMode(hwnd, ctx);
            return 0;
        }
        if (cmdId == ID_MODE_CLICKTHROUGH)
        {
            ToggleClickThrough(hwnd, ctx);
            return 0;
        }
        if (cmdId == ID_DEVICE_REFRESH)
        {
            PopulateDeviceMenu(hwnd, ctx);
            return 0;
        }
        if (cmdId == ID_DEVICE_DEFAULT)
        {
            ctx->selectedDeviceId.clear();
            ctx->audio->Start(L"");
            SetWindowTextW(hwnd, L"Resonance - Default Device");
            PopulateDeviceMenu(hwnd, ctx);
            return 0;
        }
        if (cmdId >= ID_DEVICE_BASE && cmdId < ID_DEVICE_BASE + ctx->devices.size())
        {
            const auto &chosen = ctx->devices[cmdId - ID_DEVICE_BASE];
            ctx->selectedDeviceId = chosen.id;
            ctx->audio->Start(chosen.id);
            SetWindowTextW(hwnd, (L"Resonance - " + chosen.name).c_str());
            PopulateDeviceMenu(hwnd, ctx);
            return 0;
        }
        if (cmdId >= ID_THEME_YELLOWGREEN && cmdId <= ID_THEME_ROYALPURPLE)
        {
            ctx->ncsTheme = static_cast<NCSTheme>(cmdId - ID_THEME_YELLOWGREEN);
            ctx->renderer->SetNCSTheme(ctx->ncsTheme);
            UpdateModeMenu(hwnd, ctx);
            return 0;
        }
        break;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_TIMER:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd, &ps);
        RenderFrame(hwnd, ctx);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_SIZE:
        if (ctx && ctx->renderer)
        {
            ctx->renderer->Resize(LOWORD(lParam), HIWORD(lParam));
        }
        return 0;

    case WM_DESTROY:
        if (ctx)
        {
            RECT rc{};
            if (IsIconic(hwnd))
            {
                rc = ctx->savedWindowRect;
            }
            else
            {
                GetWindowRect(hwnd, &rc);
            }

            AppConfig cfg;
            cfg.mode = ctx->mode;
            cfg.isOverlay = ctx->isOverlay;
            cfg.isClickThrough = ctx->isClickThrough;
            cfg.left = rc.left;
            cfg.top = rc.top;
            cfg.width = rc.right - rc.left;
            cfg.height = rc.bottom - rc.top;
            cfg.deviceId = ctx->selectedDeviceId;
            cfg.ncsTheme = ctx->ncsTheme;
            cfg.Save();

            Shell_NotifyIconW(NIM_DELETE, &ctx->trayData);
            if (ctx->deviceMenu)
                DestroyMenu(ctx->deviceMenu);
            if (ctx->modeMenu)
                DestroyMenu(ctx->modeMenu);
        }
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"Resonance";

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_RESONANCE_ICON));
    wc.hIconSm = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(IDI_RESONANCE_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = CLASS_NAME;
    RegisterClassExW(&wc);

    AppConfig cfg = AppConfig::Load();

    Renderer renderer;
    AudioCapture audio;
    AppContext context{&renderer, &audio};
    context.initialConfig = cfg;

    HWND hwnd = CreateWindowExW(
        WS_EX_NOREDIRECTIONBITMAP,
        CLASS_NAME,
        L"Resonance - Default Device",
        WS_OVERLAPPEDWINDOW,
        cfg.left, cfg.top, cfg.width, cfg.height,
        nullptr, nullptr, hInstance,
        &context);

    if (!hwnd || !renderer.Initialize(hwnd))
    {
        return -1;
    }

    renderer.SetNCSTheme(cfg.ncsTheme);

    std::wstring initialTitle = L"Resonance - Default Device";
    if (!cfg.deviceId.empty())
    {
        bool found = false;
        for (const auto &dev : AudioCapture::GetPlaybackDevices())
        {
            if (dev.id == cfg.deviceId)
            {
                found = true;
                initialTitle = L"Resonance - " + dev.name;
                break;
            }
        }
        if (!found)
        {
            cfg.deviceId.clear();
            context.initialConfig.deviceId.clear();
            context.selectedDeviceId.clear();
        }
    }

    SetWindowTextW(hwnd, initialTitle.c_str());
    audio.Start(cfg.deviceId);
    ShowWindow(hwnd, nCmdShow);

    if (cfg.isOverlay)
    {
        ToggleOverlayMode(hwnd, &context);
    }
    if (cfg.isClickThrough)
    {
        ToggleClickThrough(hwnd, &context);
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    audio.Stop();
    return 0;
}