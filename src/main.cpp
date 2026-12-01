#include <windows.h>
#include "core/Audio.hpp"
#include "core/Config.hpp"
#include "graphics/Renderer.hpp"
#include "ui/AppWindow.hpp"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    AppConfig cfg = AppConfig::Load();

    AudioCapture audio;
    Renderer renderer;
    AppWindow window(audio, renderer, cfg);

    if (!window.Create(hInstance, nCmdShow))
        return -1;

    int exitCode = window.RunMessageLoop();
    audio.Stop();
    return exitCode;
}