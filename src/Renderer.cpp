#include "Renderer.hpp"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float PI = 3.14159265358979323846f;
}

Renderer::~Renderer()
{
    if (m_roundStroke)
    {
        m_roundStroke->Release();
        m_roundStroke = nullptr;
    }
    if (m_radialBrush)
    {
        m_radialBrush->Release();
        m_radialBrush = nullptr;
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
    if (m_gradientBrush)
    {
        m_gradientBrush->Release();
        m_gradientBrush = nullptr;
    }
    if (m_target)
    {
        m_target->Release();
        m_target = nullptr;
    }
    if (m_factory)
    {
        m_factory->Release();
        m_factory = nullptr;
    }
}

bool Renderer::Initialize(HWND hwnd)
{
    // 1. Create the Direct2D factory
    HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &m_factory);
    if (FAILED(hr))
        return false;

    hr = m_factory->CreateStrokeStyle(
        D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND),
        nullptr, 0, &m_roundStroke);
    if (FAILED(hr))
        return false;

    // 2. Measure the inner drawable area (client rect) of the window
    RECT rc{};
    GetClientRect(hwnd, &rc);
    D2D1_SIZE_U size = D2D1::SizeU(
        std::max<UINT>(1, rc.right - rc.left),
        std::max<UINT>(1, rc.bottom - rc.top));

    // 3. Bind a hardware-acclerated render target to the window handle
    hr = m_factory->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_PREMULTIPLIED)),
        D2D1::HwndRenderTargetProperties(hwnd, size),
        &m_target);

    if (FAILED(hr))
        return false;

    // 1. Define color checkpoints from bottom (0.0) to top (1.0)
    D2D1_GRADIENT_STOP stops[3]{};
    stops[0].position = 0.0f;
    stops[0].color = D2D1::ColorF(0.0f, 0.90f, 0.80f, 1.0f); // Electric Cyan (low)
    stops[1].position = 0.55f;
    stops[1].color = D2D1::ColorF(0.45f, 0.35f, 0.98f, 1.0f); // Vivid Violet (mid)
    stops[2].position = 1.0f;
    stops[2].color = D2D1::ColorF(1.0f, 0.25f, 0.55f, 1.0f); // Hot Coral-Pink (peak)

    ID2D1GradientStopCollection *stopCollection = nullptr;
    hr = m_target->CreateGradientStopCollection(stops, 3, &stopCollection);
    if (FAILED(hr))
        return false;

    hr = m_target->CreateLinearGradientBrush(
        D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 100)),
        stopCollection,
        &m_gradientBrush);

    if (SUCCEEDED(hr))
    {
        hr = m_target->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 0), 100.0f, 100.0f),
            stopCollection,
            &m_radialBrush);
    }
    stopCollection->Release(); // Brush keeps its own internal reference
    if (FAILED(hr))
        return false;

    // 2. Create bright brush for floating peak-hold caps
    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.97f, 1.0f, 0.95f), &m_peakBrush);
    if (FAILED(hr))
        return false;

    // 3. Create subtle center line brush for Oscilloscope mode
    hr = m_target->CreateSolidColorBrush(D2D1::ColorF(0.18f, 0.22f, 0.28f, 1.0f), &m_centerLineBrush);
    if (FAILED(hr))
        return false;

    UpdateGradientBounds();
    return true;
}

void Renderer::UpdateGradientBounds()
{
    if (!m_target || !m_gradientBrush)
        return;

    D2D1_SIZE_F screen = m_target->GetSize();
    const float padding = 24.0f;
    const float bottomY = screen.height - padding;

    if (m_gradientBrush)
    {
        m_gradientBrush->SetStartPoint(D2D1::Point2F(0.0f, bottomY));
        m_gradientBrush->SetEndPoint(D2D1::Point2F(0.0f, padding));
    }

    if (m_radialBrush)
    {
        float cx = screen.width * 0.5f;
        float cy = screen.height * 0.5f;
        float maxR = std::min(screen.width, screen.height) * 0.45f;
        m_radialBrush->SetCenter(D2D1::Point2F(cx, cy));
        m_radialBrush->SetRadiusX(maxR);
        m_radialBrush->SetRadiusY(maxR);
    }
}

void Renderer::Resize(UINT width, UINT height)
{
    if (m_target && width > 0 && height > 0)
    {
        m_target->Resize(D2D1::SizeU(width, height));
        UpdateGradientBounds();
    }
}

void Renderer::RenderSpectrum(const std::array<float, 32> &bars)
{
    if (!m_target || !m_gradientBrush || !m_peakBrush)
        return;

    m_target->BeginDraw();
    if (m_transparent)
    {
        m_target->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
    }
    else
    {
        m_target->Clear(D2D1::ColorF(0.08f, 0.09f, 0.12f, 1.0f));
    }

    D2D1_SIZE_F screen = m_target->GetSize();

    const float padding = 24.0f;
    const float usableWidth = std::max(10.0f, screen.width - padding * 2.0f);
    const float maxBarHeight = std::max(10.0f, screen.height - padding * 2.0f);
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

    m_target->EndDraw();
}

void Renderer::RenderWaveform(const std::array<float, 512> &samples)
{
    if (!m_target || !m_gradientBrush || !m_centerLineBrush)
        return;

    m_target->BeginDraw();
    if (m_transparent)
    {
        m_target->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
    }
    else
    {
        m_target->Clear(D2D1::ColorF(0.08f, 0.09f, 0.12f, 1.0f));
    }

    D2D1_SIZE_F screen = m_target->GetSize();
    const float padding = 24.0f;
    const float usableWidth = std::max(10.0f, screen.width - padding * 2.0f);
    const float centerY = screen.height * 0.5f;
    const float maxAmplitudeY = std::max(10.0f, (screen.height * 0.5f) - padding);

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

    m_target->EndDraw();
}

void Renderer::RenderRadial(const std::array<float, 32> &bars)
{
    if (!m_target || !m_radialBrush || !m_peakBrush || !m_roundStroke)
        return;

    m_target->BeginDraw();
    if (m_transparent)
    {
        m_target->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
    }
    else
    {
        m_target->Clear(D2D1::ColorF(0.08f, 0.09f, 0.12f, 1.0f));
    }

    D2D1_SIZE_F screen = m_target->GetSize();
    const float cx = screen.width * 0.5f;
    const float cy = screen.height * 0.5f;
    const float minDim = std::min(screen.width, screen.height);

    // Average the lowest 4 bass bins to make the inner ring pulse on kick drums
    float bassEnergy = (bars[0] + bars[1] + bars[2] + bars[3]) * 0.25f;
    const float baseRadius = (minDim * 0.18f) + (bassEnergy * minDim * 0.05f);
    const float maxRayLength = minDim * 0.24f;

    // Draw the inner glowing base ring
    D2D1_ELLIPSE innerRing = D2D1::Ellipse(D2D1::Point2F(cx, cy), baseRadius - 4.0f, baseRadius - 4.0f);
    m_target->DrawEllipse(innerRing, m_radialBrush, 2.5f);

    const float angleStep = (2.0f * PI) / static_cast<float>(bars.size());
    const float strokeThickness = std::max(3.0f, (2.0f * PI * baseRadius) / static_cast<float>(bars.size()) * 0.55f);

    for (size_t i = 0; i < bars.size(); ++i)
    {
        // Update gravity peak caps just like Spectrum mode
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

        // Start at -PI/2 (12 o'clock) and sweep clockwise
        float angle = -0.5f * PI + (i * angleStep);
        float cosA = std::cos(angle);
        float sinA = std::sin(angle);

        float rayLength = std::max(4.0f, bars[i] * maxRayLength);
        D2D1_POINT_2F pStart = D2D1::Point2F(cx + baseRadius * cosA, cy + baseRadius * sinA);
        D2D1_POINT_2F pEnd = D2D1::Point2F(cx + (baseRadius + rayLength) * cosA, cy + (baseRadius + rayLength) * sinA);

        m_target->DrawLine(pStart, pEnd, m_radialBrush, strokeThickness, m_roundStroke);

        // Draw floating peak dot just past the peak tip
        float peakR = baseRadius + std::max(4.0f, m_peaks[i] * maxRayLength) + 7.0f;
        D2D1_ELLIPSE peakDot = D2D1::Ellipse(
            D2D1::Point2F(cx + peakR * cosA, cy + peakR * sinA),
            strokeThickness * 0.35f,
            strokeThickness * 0.35f);
        m_target->FillEllipse(peakDot, m_peakBrush);
    }

    m_target->EndDraw();
}