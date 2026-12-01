#pragma once

#include <windows.h>
#include <string>
#include "core/Audio.hpp"
#include "core/Config.hpp"
#include "graphics/Renderer.hpp"
#include "ui/TrayAndMenu.hpp"

class AppWindow
{
public:
    AppWindow(AudioCapture &audio, Renderer &renderer, const AppConfig &initialCfg);
    bool Create(HINSTANCE hInstance, int nCmdShow);
    int RunMessageLoop();

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void HandleCommand(UINT cmdId);
    void ToggleOverlayMode();
    void ToggleClickThrough();
    void RenderFrame();
    void SaveConfig();

    HWND m_hwnd = nullptr;
    AudioCapture &m_audio;
    Renderer &m_renderer;
    AppConfig m_initialCfg;
    TrayAndMenu m_trayAndMenu;

    VisualMode m_mode = VisualMode::CircularRadial;
    NCSTheme m_ncsTheme = NCSTheme::YellowGreen;
    bool m_isOverlay = false;
    bool m_isClickThrough = false;
    RECT m_savedWindowRect{};
    std::wstring m_selectedDeviceId;
};