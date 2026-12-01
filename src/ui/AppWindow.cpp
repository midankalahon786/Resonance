#include "ui/AppWindow.hpp"
#include "resource.h"

AppWindow::AppWindow(AudioCapture &audio, Renderer &renderer, const AppConfig &initialCfg)
    : m_audio(audio), m_renderer(renderer), m_initialCfg(initialCfg)
{
}

bool AppWindow::Create(HINSTANCE hInstance, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"Resonance";

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = StaticWndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_RESONANCE_ICON));
    wc.hIconSm = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(IDI_RESONANCE_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = CLASS_NAME;
    RegisterClassExW(&wc);

    m_hwnd = CreateWindowExW(
        WS_EX_NOREDIRECTIONBITMAP,
        CLASS_NAME,
        L"Resonance - Default Device",
        WS_OVERLAPPEDWINDOW,
        m_initialCfg.left, m_initialCfg.top, m_initialCfg.width, m_initialCfg.height,
        nullptr, nullptr, hInstance,
        this);

    if (!m_hwnd || !m_renderer.Initialize(m_hwnd))
        return false;

    m_renderer.SetNCSTheme(m_ncsTheme);

    std::wstring initialTitle = L"Resonance - Default Device";
    if (!m_selectedDeviceId.empty())
    {
        bool found = false;
        for (const auto &dev : AudioCapture::GetPlaybackDevices())
        {
            if (dev.id == m_selectedDeviceId)
            {
                found = true;
                initialTitle = L"Resonance - " + dev.name;
                break;
            }
        }
        if (!found)
        {
            m_selectedDeviceId.clear();
            m_trayAndMenu.RefreshDevices(m_selectedDeviceId);
        }
    }

    SetWindowTextW(m_hwnd, initialTitle.c_str());
    m_audio.Start(m_selectedDeviceId);
    ShowWindow(m_hwnd, nCmdShow);

    if (m_initialCfg.isOverlay)
        ToggleOverlayMode();
    if (m_initialCfg.isClickThrough)
        ToggleClickThrough();

    return true;
}

int AppWindow::RunMessageLoop()
{
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK AppWindow::StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    AppWindow *self = nullptr;
    if (msg == WM_CREATE)
    {
        auto *cs = reinterpret_cast<CREATESTRUCTW *>(lParam);
        self = reinterpret_cast<AppWindow *>(cs->lpCreateParams);
        self->m_hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    else
    {
        self = reinterpret_cast<AppWindow *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    return self ? self->HandleMessage(msg, wParam, lParam) : DefWindowProcW(hwnd, msg, wParam, lParam);
}

void AppWindow::ToggleOverlayMode()
{
    m_isOverlay = !m_isOverlay;
    m_renderer.SetTransparentMode(m_isOverlay);

    if (m_isOverlay)
    {
        GetWindowRect(m_hwnd, &m_savedWindowRect);
        SetWindowLongPtrW(m_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);

        SetWindowPos(m_hwnd, HWND_TOPMOST,
                     m_savedWindowRect.left, m_savedWindowRect.top,
                     m_savedWindowRect.right - m_savedWindowRect.left,
                     m_savedWindowRect.bottom - m_savedWindowRect.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
    else
    {
        if (m_isClickThrough)
            ToggleClickThrough();

        SetWindowLongPtrW(m_hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);

        SetWindowPos(m_hwnd, HWND_NOTOPMOST,
                     m_savedWindowRect.left, m_savedWindowRect.top,
                     m_savedWindowRect.right - m_savedWindowRect.left,
                     m_savedWindowRect.bottom - m_savedWindowRect.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }

    InvalidateRect(m_hwnd, nullptr, FALSE);
    m_trayAndMenu.UpdateChecks(m_mode, m_ncsTheme, m_isOverlay, m_isClickThrough);
}

void AppWindow::ToggleClickThrough()
{
    if (!m_isClickThrough && !m_isOverlay)
        ToggleOverlayMode();

    m_isClickThrough = !m_isClickThrough;
    LONG_PTR exStyle = GetWindowLongPtrW(m_hwnd, GWL_EXSTYLE);

    if (m_isClickThrough)
        exStyle |= WS_EX_TRANSPARENT;
    else
        exStyle &= ~WS_EX_TRANSPARENT;

    SetWindowLongPtrW(m_hwnd, GWL_EXSTYLE, exStyle);
    m_trayAndMenu.UpdateChecks(m_mode, m_ncsTheme, m_isOverlay, m_isClickThrough);
}

void AppWindow::RenderFrame()
{
    auto spectrum = m_audio.GetSpectrumBars();
    auto waveform = m_audio.GetWaveform();
    AudioFrameData frameData{spectrum, waveform};
    m_renderer.Render(m_mode, frameData);
}

void AppWindow::SaveConfig()
{
    RECT rc = IsIconic(m_hwnd) ? m_savedWindowRect : RECT{};
    if (!IsIconic(m_hwnd))
        GetWindowRect(m_hwnd, &rc);

    AppConfig cfg;
    cfg.mode = m_mode;
    cfg.isOverlay = m_isOverlay;
    cfg.isClickThrough = m_isClickThrough;
    cfg.left = rc.left;
    cfg.top = rc.top;
    cfg.width = rc.right - rc.left;
    cfg.height = rc.bottom - rc.top;
    cfg.deviceId = m_selectedDeviceId;
    cfg.ncsTheme = m_ncsTheme;
    cfg.Save();
}

void AppWindow::HandleCommand(UINT cmdId)
{
    if (cmdId == MenuIds::APP_EXIT)
    {
        DestroyWindow(m_hwnd);
        return;
    }
    if (cmdId == MenuIds::MODE_SPECTRUM)
    {
        m_mode = VisualMode::SpectrumBars;
    }
    else if (cmdId == MenuIds::MODE_OSCILLOSCOPE)
    {
        m_mode = VisualMode::Oscilloscope;
    }
    else if (cmdId == MenuIds::MODE_RADIAL)
    {
        m_mode = VisualMode::CircularRadial;
    }
    else if (cmdId == MenuIds::MODE_NCS)
    {
        m_mode = VisualMode::NCSCircle;
    }
    else if (cmdId == MenuIds::MODE_OVERLAY)
    {
        ToggleOverlayMode();
        return;
    }
    else if (cmdId == MenuIds::MODE_CLICKTHROUGH)
    {
        ToggleClickThrough();
        return;
    }
    else if (cmdId == MenuIds::DEVICE_REFRESH)
    {
        m_trayAndMenu.RefreshDevices(m_selectedDeviceId);
        return;
    }
    else if (cmdId == MenuIds::DEVICE_DEFAULT)
    {
        m_selectedDeviceId.clear();
        m_audio.Start(L"");
        SetWindowTextW(m_hwnd, L"Resonance - Default Device");
        m_trayAndMenu.RefreshDevices(m_selectedDeviceId);
        return;
    }
    else if (cmdId >= MenuIds::DEVICE_BASE && cmdId < MenuIds::DEVICE_BASE + m_trayAndMenu.Devices().size())
    {
        const auto &chosen = m_trayAndMenu.Devices()[cmdId - MenuIds::DEVICE_BASE];
        m_selectedDeviceId = chosen.id;
        m_audio.Start(chosen.id);
        SetWindowTextW(m_hwnd, (L"Resonance - " + chosen.name).c_str());
        m_trayAndMenu.RefreshDevices(m_selectedDeviceId);
        return;
    }
    else if (cmdId >= MenuIds::THEME_YELLOWGREEN && cmdId <= MenuIds::THEME_ROYALPURPLE)
    {
        m_ncsTheme = static_cast<NCSTheme>(cmdId - MenuIds::THEME_YELLOWGREEN);
        m_renderer.SetNCSTheme(m_ncsTheme);
    }

    m_trayAndMenu.UpdateChecks(m_mode, m_ncsTheme, m_isOverlay, m_isClickThrough);
}

LRESULT AppWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        m_trayAndMenu.Initialize(m_hwnd);

        m_mode = m_initialCfg.mode;
        m_ncsTheme = m_initialCfg.ncsTheme;
        m_selectedDeviceId = m_initialCfg.deviceId;
        m_savedWindowRect = {
            m_initialCfg.left,
            m_initialCfg.top,
            m_initialCfg.left + m_initialCfg.width,
            m_initialCfg.top + m_initialCfg.height};

        m_trayAndMenu.RefreshDevices(m_selectedDeviceId);
        m_trayAndMenu.UpdateChecks(m_mode, m_ncsTheme, m_isOverlay, m_isClickThrough);

        SetTimer(m_hwnd, 1, 16, nullptr);
        return 0;
    }

    case WM_MOUSEMOVE:
        if (!m_isOverlay)
        {
            m_renderer.GetTopBar().HitTest(static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)));
            TRACKMOUSEEVENT tme{sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hwnd, 0};
            TrackMouseEvent(&tme);
        }
        break;

    case WM_MOUSELEAVE:
        m_renderer.GetTopBar().ClearHover();
        break;

    case WM_LBUTTONDOWN:
        if (!m_isOverlay)
        {
            TopBarTab tab = m_renderer.GetTopBar().HitTest(
                static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)));
            if (tab != TopBarTab::None)
            {
                POINT anchor{m_renderer.GetTopBar().AnchorX(tab), static_cast<LONG>(TopBar::HEIGHT)};
                ClientToScreen(m_hwnd, &anchor);
                if (tab == TopBarTab::AudioDevice)
                    m_trayAndMenu.ShowDevicePopup(m_hwnd, anchor.x, anchor.y);
                else
                    m_trayAndMenu.ShowModePopup(m_hwnd, anchor.x, anchor.y);
                m_renderer.GetTopBar().ClearHover();
                return 0;
            }
        }
        break;

    case MenuIds::WM_TRAYICON:
        if (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP)
        {
            m_trayAndMenu.ShowTrayPopup(m_hwnd);
            return 0;
        }
        break;

    case WM_NCHITTEST:
        if (m_isOverlay && !m_isClickThrough)
        {
            LRESULT hit = DefWindowProcW(m_hwnd, msg, wParam, lParam);
            return (hit == HTCLIENT) ? HTCAPTION : hit;
        }
        break;

    case WM_KEYDOWN:
        if (wParam == VK_SPACE)
        {
            if (m_mode == VisualMode::CircularRadial)
                m_mode = VisualMode::NCSCircle;
            else if (m_mode == VisualMode::NCSCircle)
                m_mode = VisualMode::SpectrumBars;
            else if (m_mode == VisualMode::SpectrumBars)
                m_mode = VisualMode::Oscilloscope;
            else
                m_mode = VisualMode::CircularRadial;
            m_trayAndMenu.UpdateChecks(m_mode, m_ncsTheme, m_isOverlay, m_isClickThrough);
            return 0;
        }
        if (wParam == 'T')
        {
            ToggleOverlayMode();
            return 0;
        }
        if (wParam == 'C')
        {
            ToggleClickThrough();
            return 0;
        }
        if (wParam == VK_ESCAPE && m_isOverlay)
        {
            ToggleOverlayMode();
            return 0;
        }
        if (wParam == 'G')
        {
            int next = (static_cast<int>(m_ncsTheme) + 1) % 4;
            m_ncsTheme = static_cast<NCSTheme>(next);
            m_renderer.SetNCSTheme(m_ncsTheme);
            m_trayAndMenu.UpdateChecks(m_mode, m_ncsTheme, m_isOverlay, m_isClickThrough);
            return 0;
        }
        break;

    case WM_COMMAND:
        HandleCommand(LOWORD(wParam));
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_TIMER:
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        BeginPaint(m_hwnd, &ps);
        RenderFrame();
        EndPaint(m_hwnd, &ps);
        return 0;
    }

    case WM_SIZE:
        m_renderer.Resize(LOWORD(lParam), HIWORD(lParam));
        return 0;

    case WM_DESTROY:
        SaveConfig();
        KillTimer(m_hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(m_hwnd, msg, wParam, lParam);
}