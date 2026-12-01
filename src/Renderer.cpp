#include "Renderer.hpp"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float PI = 3.14159265358979323846f;
}

Renderer::~Renderer()
{
    if (m_target)
    {
        m_target->SetTarget(nullptr);
    }
    if (m_targetBitmap)
    {
        m_targetBitmap->Release();
        m_targetBitmap = nullptr;
    }
    if (m_ncsDotBrush)
    {
        m_ncsDotBrush->Release();
        m_ncsDotBrush = nullptr;
    }
    if (m_ncsGlowBrush)
    {
        m_ncsGlowBrush->Release();
        m_ncsGlowBrush = nullptr;
    }
    if (m_centerLineBrush)
    {
        m_centerLineBrush->Release();
        m_centerLineBrush = nullptr;
    }
    if (m_peakBrush)
    {
        m_peakBrush->Release();
        m_peakBrush = nullptr;
    }
    if (m_radialBrush)
    {
        m_radialBrush->Release();
        m_radialBrush = nullptr;
    }
    if (m_gradientBrush)
    {
        m_gradientBrush->Release();
        m_gradientBrush = nullptr;
    }
    if (m_roundStroke)
    {
        m_roundStroke->Release();
        m_roundStroke = nullptr;
    }
    if (m_dcompVisual)
    {
        m_dcompVisual->Release();
        m_dcompVisual = nullptr;
    }
    if (m_dcompTarget)
    {
        m_dcompTarget->Release();
        m_dcompTarget = nullptr;
    }
    if (m_dcompDevice)
    {
        m_dcompDevice->Release();
        m_dcompDevice = nullptr;
    }
    if (m_swapChain)
    {
        m_swapChain->Release();
        m_swapChain = nullptr;
    }
    if (m_target)
    {
        m_target->Release();
        m_target = nullptr;
    }
    if (m_d2dDevice)
    {
        m_d2dDevice->Release();
        m_d2dDevice = nullptr;
    }
    if (m_factory)
    {
        m_factory->Release();
        m_factory = nullptr;
    }
    if (m_dxgiDevice)
    {
        m_dxgiDevice->Release();
        m_dxgiDevice = nullptr;
    }
    if (m_d3dDevice)
    {
        m_d3dDevice->Release();
        m_d3dDevice = nullptr;
    }
    if (m_barHoverBrush)
    {
        m_barHoverBrush->Release();
        m_barHoverBrush = nullptr;
    }
    if (m_barBgBrush)
    {
        m_barBgBrush->Release();
        m_barBgBrush = nullptr;
    }
    if (m_menuTextFormat)
    {
        m_menuTextFormat->Release();
        m_menuTextFormat = nullptr;
    }
    if (m_dwriteFactory)
    {
        m_dwriteFactory->Release();
        m_dwriteFactory = nullptr;
    }
}

bool Renderer::CreateSwapChainBitmap()
{
    if (!m_swapChain || !m_target)
        return false;

    IDXGISurface *surface = nullptr;
    HRESULT hr = m_swapChain->GetBuffer(0, __uuidof(IDXGISurface), reinterpret_cast<void **>(&surface));
    if (FAILED(hr))
        return false;

    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        96.0f, 96.0f);

    hr = m_target->CreateBitmapFromDxgiSurface(surface, &props, &m_targetBitmap);
    surface->Release();
    if (FAILED(hr))
        return false;

    m_target->SetTarget(m_targetBitmap);
    return true;
}

bool Renderer::Initialize(HWND hwnd)
{
    m_hwnd = hwnd;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    m_width = std::max<UINT>(1, rc.right - rc.left);
    m_height = std::max<UINT>(1, rc.bottom - rc.top);

    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        nullptr, 0, D3D11_SDK_VERSION, &m_d3dDevice, nullptr, nullptr);
    if (FAILED(hr))
        return false;

    hr = m_d3dDevice->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void **>(&m_dxgiDevice));
    if (FAILED(hr))
        return false;

    hr = D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED,
        __uuidof(ID2D1Factory1),
        nullptr,
        reinterpret_cast<void **>(&m_factory));
    if (FAILED(hr))
        return false;

    hr = m_factory->CreateDevice(m_dxgiDevice, &m_d2dDevice);
    if (FAILED(hr))
        return false;

    hr = m_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &m_target);
    if (FAILED(hr))
        return false;

    IDXGIAdapter *adapter = nullptr;
    hr = m_dxgiDevice->GetAdapter(&adapter);
    if (FAILED(hr))
        return false;

    IDXGIFactory2 *dxgiFactory = nullptr;
    hr = adapter->GetParent(__uuidof(IDXGIFactory2), reinterpret_cast<void **>(&dxgiFactory));
    adapter->Release();
    if (FAILED(hr))
        return false;

    DXGI_SWAP_CHAIN_DESC1 scDesc{};
    scDesc.Width = m_width;
    scDesc.Height = m_height;
    scDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    scDesc.SampleDesc.Count = 1;
    scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scDesc.BufferCount = 2;
    scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    scDesc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;

    hr = dxgiFactory->CreateSwapChainForComposition(m_dxgiDevice, &scDesc, nullptr, &m_swapChain);
    dxgiFactory->Release();
    if (FAILED(hr))
        return false;

    if (!CreateSwapChainBitmap())
        return false;

    hr = DCompositionCreateDevice(m_dxgiDevice, __uuidof(IDCompositionDevice), reinterpret_cast<void **>(&m_dcompDevice));
    if (FAILED(hr))
        return false;

    hr = m_dcompDevice->CreateTargetForHwnd(hwnd, TRUE, &m_dcompTarget);
    if (FAILED(hr))
        return false;

    hr = m_dcompDevice->CreateVisual(&m_dcompVisual);
    if (FAILED(hr))
        return false;

    m_dcompVisual->SetContent(m_swapChain);
    m_dcompTarget->SetRoot(m_dcompVisual);
    m_dcompDevice->Commit();

    D2D1_STROKE_STYLE_PROPERTIES strokeProps = D2D1::StrokeStyleProperties(
        D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND);
    m_factory->CreateStrokeStyle(strokeProps, nullptr, 0, &m_roundStroke);

    D2D1_GRADIENT_STOP stops[3]{};
    stops[0] = {0.00f, D2D1::ColorF(0.00f, 0.90f, 0.80f, 1.0f)};
    stops[1] = {0.55f, D2D1::ColorF(0.45f, 0.35f, 0.98f, 1.0f)};
    stops[2] = {1.00f, D2D1::ColorF(1.00f, 0.25f, 0.55f, 1.0f)};

    ID2D1GradientStopCollection *stopCollection = nullptr;
    hr = m_target->CreateGradientStopCollection(stops, 3, &stopCollection);
    if (FAILED(hr))
        return false;

    hr = m_target->CreateLinearGradientBrush(
        D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 100)),
        stopCollection,
        &m_gradientBrush);
    if (FAILED(hr))
    {
        stopCollection->Release();
        return false;
    }

    hr = m_target->CreateRadialGradientBrush(
        D2D1::RadialGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 0), 100.0f, 100.0f),
        stopCollection,
        &m_radialBrush);
    stopCollection->Release();
    if (FAILED(hr))
        return false;

    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.97f, 1.0f, 0.95f), &m_peakBrush);
    if (FAILED(hr))
        return false;

    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.14f), &m_centerLineBrush);
    if (FAILED(hr))
        return false;

    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(0.88f, 0.98f, 0.22f, 0.22f), &m_ncsGlowBrush);
    if (FAILED(hr))
        return false;

    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(0.92f, 1.0f, 0.28f, 1.0f), &m_ncsDotBrush);
    if (FAILED(hr))
        return false;

    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(0.08f, 0.09f, 0.12f, 1.0f), &m_barBgBrush);
    if (FAILED(hr))
        return false;

    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.10f), &m_barHoverBrush);
    if (FAILED(hr))
        return false;

    hr = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown **>(&m_dwriteFactory));
    if (FAILED(hr))
        return false;

    hr = m_dwriteFactory->CreateTextFormat(
        L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
        12.5f, L"en-us", &m_menuTextFormat);
    if (FAILED(hr))
        return false;

    m_menuTextFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    m_menuTextFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    SetNCSTheme(m_ncsTheme);
    UpdateGradientBounds();
    return true;
}


void Renderer::UpdateGradientBounds()
{
    if (!m_target || !m_gradientBrush)
        return;

    D2D1_SIZE_F screen = m_target->GetSize();
    const float topOffset = TopBarOffset();
    const float padding = 24.0f;
    const float bottomY = screen.height - padding;
    m_gradientBrush->SetStartPoint(D2D1::Point2F(0.0f, bottomY));
    m_gradientBrush->SetEndPoint(D2D1::Point2F(0.0f, topOffset + padding));

    if (m_radialBrush)
    {
        float usableH = screen.height - topOffset;
        float cx = screen.width * 0.5f;
        float cy = topOffset + (usableH * 0.5f);
        float maxR = std::min(screen.width, usableH) * 0.45f;
        m_radialBrush->SetCenter(D2D1::Point2F(cx, cy));
        m_radialBrush->SetRadiusX(maxR);
        m_radialBrush->SetRadiusY(maxR);
    }
}

void Renderer::Resize(UINT width, UINT height)
{
    if (!m_swapChain || !m_target)
        return;

    m_width = std::max<UINT>(1, width);
    m_height = std::max<UINT>(1, height);

    m_target->SetTarget(nullptr);
    if (m_targetBitmap)
    {
        m_targetBitmap->Release();
        m_targetBitmap = nullptr;
    }

    if (SUCCEEDED(m_swapChain->ResizeBuffers(0, m_width, m_height, DXGI_FORMAT_UNKNOWN, 0)))
    {
        CreateSwapChainBitmap();
        UpdateGradientBounds();
    }
}

bool Renderer::BeginFrame()
{
    if (!m_target || !m_targetBitmap)
        return false;

    m_target->BeginDraw();
    if (m_transparent)
    {
        m_target->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
    }
    else
    {
        m_target->Clear(D2D1::ColorF(0.05f, 0.06f, 0.08f, 1.0f));
    }
    return true;
}

void Renderer::DrawTopBar()
{
    if (m_transparent || !m_target || !m_barBgBrush || !m_peakBrush || !m_menuTextFormat)
        return;

    D2D1_SIZE_F screen = m_target->GetSize();
    m_target->FillRectangle(D2D1::RectF(0.0f, 0.0f, screen.width, TOP_BAR_HEIGHT), m_barBgBrush);

    if (m_centerLineBrush)
    {
        m_target->DrawLine(
            D2D1::Point2F(0.0f, TOP_BAR_HEIGHT),
            D2D1::Point2F(screen.width, TOP_BAR_HEIGHT),
            m_centerLineBrush, 1.0f);
    }

    D2D1_RECT_F audioRect = D2D1::RectF(8.0f, 4.0f, 118.0f, TOP_BAR_HEIGHT - 4.0f);
    D2D1_RECT_F modeRect = D2D1::RectF(124.0f, 4.0f, 228.0f, TOP_BAR_HEIGHT - 4.0f);

    if (m_hoveredTab == 1 && m_barHoverBrush)
        m_target->FillRoundedRectangle(D2D1::RoundedRect(audioRect, 4.0f, 4.0f), m_barHoverBrush);
    else if (m_hoveredTab == 2 && m_barHoverBrush)
        m_target->FillRoundedRectangle(D2D1::RoundedRect(modeRect, 4.0f, 4.0f), m_barHoverBrush);

    m_target->DrawTextW(L"Audio Device \u25BE", 14, m_menuTextFormat, audioRect, m_peakBrush);
    m_target->DrawTextW(L"Visual Mode \u25BE", 13, m_menuTextFormat, modeRect, m_peakBrush);
}

void Renderer::EndFrame()
{
    if (!m_target || !m_swapChain)
        return;

    DrawTopBar();
    m_target->EndDraw();
    m_swapChain->Present(1, 0);
}

void Renderer::SetNCSTheme(NCSTheme theme)
{
    m_ncsTheme = theme;
    if (!m_ncsGlowBrush || !m_ncsDotBrush)
        return;

    switch (m_ncsTheme)
    {
    case NCSTheme::YellowGreen:
        m_ncsGlowBrush->SetColor(D2D1::ColorF(0.88f, 0.98f, 0.22f, 0.22f));
        m_ncsDotBrush->SetColor(D2D1::ColorF(0.92f, 1.00f, 0.28f, 1.0f));
        break;
    case NCSTheme::ElectricCyan:
        m_ncsGlowBrush->SetColor(D2D1::ColorF(0.05f, 0.85f, 1.00f, 0.24f));
        m_ncsDotBrush->SetColor(D2D1::ColorF(0.15f, 0.94f, 1.00f, 1.0f));
        break;
    case NCSTheme::CrimsonRed:
        m_ncsGlowBrush->SetColor(D2D1::ColorF(1.00f, 0.15f, 0.25f, 0.25f));
        m_ncsDotBrush->SetColor(D2D1::ColorF(1.00f, 0.24f, 0.34f, 1.0f));
        break;
    case NCSTheme::RoyalPurple:
        m_ncsGlowBrush->SetColor(D2D1::ColorF(0.68f, 0.25f, 1.00f, 0.25f));
        m_ncsDotBrush->SetColor(D2D1::ColorF(0.78f, 0.40f, 1.00f, 1.0f));
        break;
    }
}

void Renderer::RenderSpectrum(const std::array<float, 32> &bars)
{
    if (!m_target || !m_gradientBrush || !m_peakBrush)
        return;

    if (!BeginFrame())
        return;

    D2D1_SIZE_F screen = m_target->GetSize();

    const float topOffset = TopBarOffset();
    const float padding = 24.0f;
    const float usableWidth = std::max(10.0f, screen.width - padding * 2.0f);
    const float maxBarHeight = std::max(10.0f, (screen.height - topOffset) - padding * 2.0f);
    const float bottomY = screen.height - padding;

    const float slotWidth = usableWidth / static_cast<float>(bars.size());
    const float gap = slotWidth * 0.25f;
    const float barWidth = std::max(2.0f, slotWidth - gap);

    for (size_t i = 0; i < bars.size(); ++i)
    {
        if (bars[i] >= m_peaks[i])
        {
            m_peaks[i] = bars[i];
            m_peakVelocities[i] = 0.0f;
        }
        else
        {
            m_peakVelocities[i] += 0.0008f;
            m_peaks[i] = std::max(0.0f, m_peaks[i] - m_peakVelocities[i]);
        }

        float leftX = padding + (i * slotWidth) + (gap * 0.5f);
        float barHeight = std::max(4.0f, bars[i] * maxBarHeight);
        float topY = bottomY - barHeight;

        D2D1_RECT_F rect = D2D1::RectF(leftX, topY, leftX + barWidth, bottomY);
        m_target->FillRectangle(rect, m_gradientBrush);

        float peakOffset = std::max(4.0f, m_peaks[i] * maxBarHeight);
        float capBottomY = bottomY - peakOffset - 2.0f;
        D2D1_RECT_F capRect = D2D1::RectF(leftX, capBottomY - 3.0f, leftX + barWidth, capBottomY);
        m_target->FillRectangle(capRect, m_peakBrush);
    }

    EndFrame();
}

void Renderer::RenderWaveform(const std::array<float, 512> &samples)
{
    if (!m_target || !m_gradientBrush || !m_centerLineBrush)
        return;

    if (!BeginFrame())
        return;

    D2D1_SIZE_F screen = m_target->GetSize();
    const float topOffset = TopBarOffset();
    const float padding = 24.0f;
    const float usableWidth = std::max(10.0f, screen.width - padding * 2.0f);
    const float usableH = screen.height - topOffset;
    const float centerY = topOffset + (usableH * 0.5f);
    const float maxAmplitudeY = std::max(10.0f, (usableH * 0.5f) - padding);

    m_target->DrawLine(
        D2D1::Point2F(padding, centerY),
        D2D1::Point2F(screen.width - padding, centerY),
        m_centerLineBrush,
        1.0f);

    const float stepX = usableWidth / static_cast<float>(samples.size() - 1);
    const float gain = 1.6f;

    for (size_t i = 0; i < samples.size() - 1; ++i)
    {
        float s0 = std::clamp(samples[i] * gain, -1.0f, 1.0f);
        float s1 = std::clamp(samples[i + 1] * gain, -1.0f, 1.0f);

        float x0 = padding + (i * stepX);
        float y0 = centerY - (s0 * maxAmplitudeY);

        float x1 = padding + ((i + 1) * stepX);
        float y1 = centerY - (s1 * maxAmplitudeY);

        m_target->DrawLine(
            D2D1::Point2F(x0, y0),
            D2D1::Point2F(x1, y1),
            m_gradientBrush,
            2.5f);
    }

    EndFrame();
}

void Renderer::RenderRadial(const std::array<float, 32> &bars)
{
    if (!m_target || !m_radialBrush || !m_peakBrush || !m_roundStroke)
        return;

    if (!BeginFrame())
        return;

    D2D1_SIZE_F screen = m_target->GetSize();
    const float topOffset = TopBarOffset();
    const float usableH = screen.height - topOffset;
    const float cx = screen.width * 0.5f;
    const float cy = topOffset + (usableH * 0.5f);
    const float minDim = std::min(screen.width, usableH);

    float bassEnergy = (bars[0] + bars[1] + bars[2] + bars[3]) * 0.25f;
    const float baseRadius = (minDim * 0.18f) + (bassEnergy * minDim * 0.05f);
    const float maxRayLength = minDim * 0.24f;

    D2D1_ELLIPSE innerRing = D2D1::Ellipse(D2D1::Point2F(cx, cy), baseRadius - 4.0f, baseRadius - 4.0f);
    m_target->DrawEllipse(innerRing, m_radialBrush, 2.5f);

    const float angleStep = (2.0f * PI) / static_cast<float>(bars.size());
    const float strokeThickness = std::max(3.0f, (2.0f * PI * baseRadius) / static_cast<float>(bars.size()) * 0.55f);

    for (size_t i = 0; i < bars.size(); ++i)
    {
        if (bars[i] >= m_peaks[i])
        {
            m_peaks[i] = bars[i];
            m_peakVelocities[i] = 0.0f;
        }
        else
        {
            m_peakVelocities[i] += 0.0008f;
            m_peaks[i] = std::max(0.0f, m_peaks[i] - m_peakVelocities[i]);
        }

        float angle = -0.5f * PI + (i * angleStep);
        float cosA = std::cos(angle);
        float sinA = std::sin(angle);

        float rayLength = std::max(4.0f, bars[i] * maxRayLength);
        D2D1_POINT_2F pStart = D2D1::Point2F(cx + baseRadius * cosA, cy + baseRadius * sinA);
        D2D1_POINT_2F pEnd = D2D1::Point2F(cx + (baseRadius + rayLength) * cosA, cy + (baseRadius + rayLength) * sinA);

        m_target->DrawLine(pStart, pEnd, m_radialBrush, strokeThickness, m_roundStroke);

        float peakR = baseRadius + std::max(4.0f, m_peaks[i] * maxRayLength) + 7.0f;
        D2D1_ELLIPSE peakDot = D2D1::Ellipse(
            D2D1::Point2F(cx + peakR * cosA, cy + peakR * sinA),
            strokeThickness * 0.35f,
            strokeThickness * 0.35f);
        m_target->FillEllipse(peakDot, m_peakBrush);
    }

    EndFrame();
}

void Renderer::RenderNCS(const std::array<float, 32> &bars)
{
    if (!m_target || !m_ncsGlowBrush || !m_ncsDotBrush)
        return;

    if (!BeginFrame())
        return;

    D2D1_SIZE_F screen = m_target->GetSize();
    const float topOffset = TopBarOffset();
    const float usableH = screen.height - topOffset;
    const float cx = screen.width * 0.5f;
    const float cy = topOffset + (usableH * 0.5f);
    const float minDim = std::min(screen.width, usableH);

    float bassEnergy = (bars[0] + bars[1] + bars[2] + bars[3]) * 0.25f;
    float midEnergy = (bars[8] + bars[10] + bars[12] + bars[14]) * 0.25f;
    float highEnergy = (bars[20] + bars[22] + bars[24] + bars[26]) * 0.25f;

    m_ncsPhase += 0.015f + (bassEnergy * 0.025f);

    const float baseRadius = (minDim * 0.31f) + (bassEnergy * minDim * 0.035f);

    D2D1_ELLIPSE outerHalo = D2D1::Ellipse(
        D2D1::Point2F(cx, cy),
        baseRadius * 1.04f,
        baseRadius * 1.04f);
    m_target->DrawEllipse(outerHalo, m_ncsGlowBrush, 10.0f);

    constexpr int NUM_RINGS = 44;
    constexpr int NUM_COLS = 84;

    const float rotY = m_ncsPhase * 0.65f;
    const float rotX = 0.42f + std::sin(m_ncsPhase * 0.3f) * 0.15f;
    const float cosY = std::cos(rotY), sinY = std::sin(rotY);
    const float cosX = std::cos(rotX), sinX = std::sin(rotX);

    for (int i = 1; i < NUM_RINGS; ++i)
    {
        float v = static_cast<float>(i) / static_cast<float>(NUM_RINGS);
        float phi = v * PI;
        float sinPhi = std::sin(phi);
        float cosPhi = std::cos(phi);

        size_t bandIdx = static_cast<size_t>(std::abs(cosPhi) * 31.0f);
        float bandVal = bars[bandIdx];

        for (int j = 0; j < NUM_COLS; ++j)
        {
            float u = static_cast<float>(j) / static_cast<float>(NUM_COLS);
            float theta = u * 2.0f * PI;

            float ux = sinPhi * std::cos(theta);
            float uy = cosPhi;
            float uz = sinPhi * std::sin(theta);

            float wave1 = std::sin(theta * 3.0f + phi * 2.0f + m_ncsPhase * 1.4f) * (0.04f + bassEnergy * 0.22f);
            float wave2 = std::cos(theta * 5.0f - phi * 4.0f - m_ncsPhase * 1.9f) * (0.02f + midEnergy * 0.16f);
            float wave3 = std::sin(phi * 7.0f + m_ncsPhase * 2.2f) * (bandVal * 0.12f + highEnergy * 0.06f);

            float r = baseRadius * (1.0f + wave1 + wave2 + wave3);

            float x = ux * r;
            float y = uy * r;
            float z = uz * r;

            float x1 = x * cosY - z * sinY;
            float z1 = x * sinY + z * cosY;
            float y2 = y * cosX - z1 * sinX;
            float z2 = y * sinX + z1 * cosX;

            float perspective = 1.0f / (1.0f - (z2 / (baseRadius * 4.5f)));
            float px = cx + x1 * perspective;
            float py = cy + y2 * perspective;

            float normZ = std::abs(z2) / std::max(1.0f, r);
            float rimFactor = std::pow(std::clamp(1.0f - normZ, 0.0f, 1.0f), 1.85f);
            float displacementBoost = std::clamp((r - baseRadius) / (baseRadius * 0.18f), 0.0f, 0.45f);

            float alpha = std::clamp(0.12f + rimFactor * 0.88f + displacementBoost, 0.10f, 1.0f);
            float dotRadius = 0.85f + (rimFactor * 0.95f) + (displacementBoost * 0.6f);

            m_ncsDotBrush->SetOpacity(alpha);
            m_target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(px, py), dotRadius, dotRadius), m_ncsDotBrush);
        }
    }

    m_ncsDotBrush->SetOpacity(1.0f);
    EndFrame();
}