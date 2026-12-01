#pragma once

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d2d1_1.h>
#include <dcomp.h>
#include <dwrite.h>
#include <array>

enum class VisualMode
{
    SpectrumBars,
    Oscilloscope,
    CircularRadial,
    NCSCircle
};

enum class NCSTheme
{
    YellowGreen,  // House / Electro
    ElectricCyan, // Melodic / Future Bass
    CrimsonRed,   // Drumstep / DnB
    RoyalPurple   // Dubstep / Trap
};

class Renderer
{
public:
    Renderer() = default;
    ~Renderer();

    bool Initialize(HWND hwnd);

    void RenderSpectrum(const std::array<float, 32> &bars);
    void RenderWaveform(const std::array<float, 512> &samples);
    void RenderRadial(const std::array<float, 32> &bars);
    void RenderNCS(const std::array<float, 32> &bars);

    void Resize(UINT width, UINT height);
    void SetTransparentMode(bool transparent) { m_transparent = transparent; }
    void SetNCSTheme(NCSTheme theme);
    void SetHoveredTab(int tab) { m_hoveredTab = tab; } // 0 = none, 1 = Audio Device, 2 = Visual Mode

    static constexpr float TOP_BAR_HEIGHT = 32.0f;

private:
    bool CreateSwapChainBitmap();
    void UpdateGradientBounds();
    bool BeginFrame();
    void EndFrame();
    void DrawTopBar();
    float TopBarOffset() const { return m_transparent ? 0.0f : TOP_BAR_HEIGHT; }

    HWND m_hwnd = nullptr;
    bool m_transparent = false;
    float m_ncsPhase = 0.0f;
    int m_hoveredTab = 0;
    NCSTheme m_ncsTheme = NCSTheme::YellowGreen;

    UINT m_width = 800;
    UINT m_height = 450;

    ID3D11Device *m_d3dDevice = nullptr;
    IDXGIDevice *m_dxgiDevice = nullptr;
    IDXGISwapChain1 *m_swapChain = nullptr;

    ID2D1Factory1 *m_factory = nullptr;
    ID2D1Device *m_d2dDevice = nullptr;
    ID2D1DeviceContext *m_target = nullptr;
    ID2D1Bitmap1 *m_targetBitmap = nullptr;

    IDCompositionDevice *m_dcompDevice = nullptr;
    IDCompositionTarget *m_dcompTarget = nullptr;
    IDCompositionVisual *m_dcompVisual = nullptr;

    IDWriteFactory *m_dwriteFactory = nullptr;
    IDWriteTextFormat *m_menuTextFormat = nullptr;

    ID2D1LinearGradientBrush *m_gradientBrush = nullptr;
    ID2D1RadialGradientBrush *m_radialBrush = nullptr;
    ID2D1SolidColorBrush *m_peakBrush = nullptr;
    ID2D1SolidColorBrush *m_centerLineBrush = nullptr;
    ID2D1SolidColorBrush *m_barBgBrush = nullptr;
    ID2D1SolidColorBrush *m_barHoverBrush = nullptr;
    ID2D1StrokeStyle *m_roundStroke = nullptr;

    ID2D1SolidColorBrush *m_ncsGlowBrush = nullptr;
    ID2D1SolidColorBrush *m_ncsDotBrush = nullptr;

    std::array<float, 32> m_peaks{};
    std::array<float, 32> m_peakVelocities{};
};