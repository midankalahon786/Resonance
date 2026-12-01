#pragma once

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d2d1.h>
#include <array>

enum class VisualMode
{
    SpectrumBars,
    Oscilloscope,
    CircularRadial
};

class Renderer
{
public:
    Renderer() = default;
    ~Renderer();

    // Creates the Direct2D factory and attaches a GPU canvas to our window (HWND)
    bool Initialize(HWND hwnd);

    void RenderSpectrum(const std::array<float, 32> &bars);
    void RenderWaveform(const std::array<float, 512> &samples);
    void RenderRadial(const std::array<float, 32>& bars);

    // Resizes the Direct2D canvas when the user drags the window borders
    void Resize(UINT width, UINT height);
    void SetTransparentMode(bool transparent) { m_transparent = transparent; }

private:
    void UpdateGradientBounds();

    bool m_transparent = false;

    ID2D1Factory *m_factory = nullptr;          // Main Direct2D entry point
    ID2D1HwndRenderTarget *m_target = nullptr;  // The drawable GPU surface inside the window

    ID2D1LinearGradientBrush* m_gradientBrush = nullptr; // Vertical cyan -> violet -> coral gradient
    ID2D1RadialGradientBrush* m_radialBrush = nullptr;      
    ID2D1SolidColorBrush* m_peakBrush = nullptr;         // Crisp white-gold brush for peak caps
    ID2D1SolidColorBrush* m_centerLineBrush = nullptr;   // Subtle reference axis for oscilloscope
    ID2D1StrokeStyle* m_roundStroke = nullptr;

    std::array<float, 32> m_peaks{};
    std::array<float, 32> m_peakVelocities{};
};