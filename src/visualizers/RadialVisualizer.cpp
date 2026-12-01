#include "visualizers/RadialVisualizer.hpp"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float PI = 3.14159265358979323846f;
}

bool RadialVisualizer::CreateResources(ID2D1DeviceContext *target)
{
    if (!target)
        return false;

    ID2D1Factory *factory = nullptr;
    target->GetFactory(&factory);
    if (factory)
    {
        D2D1_STROKE_STYLE_PROPERTIES strokeProps = D2D1::StrokeStyleProperties(
            D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND);
        factory->CreateStrokeStyle(strokeProps, nullptr, 0, &m_roundStroke);
        factory->Release();
    }
    if (!m_roundStroke)
        return false;

    D2D1_GRADIENT_STOP stops[3]{};
    stops[0] = {0.00f, D2D1::ColorF(0.00f, 0.90f, 0.80f, 1.0f)};
    stops[1] = {0.55f, D2D1::ColorF(0.45f, 0.35f, 0.98f, 1.0f)};
    stops[2] = {1.00f, D2D1::ColorF(1.00f, 0.25f, 0.55f, 1.0f)};

    ID2D1GradientStopCollection *stopCollection = nullptr;
    if (FAILED(target->CreateGradientStopCollection(stops, 3, &stopCollection)))
        return false;

    HRESULT hr = target->CreateRadialGradientBrush(
        D2D1::RadialGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 0), 100.0f, 100.0f),
        stopCollection,
        &m_radialBrush);
    stopCollection->Release();
    if (FAILED(hr))
        return false;

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.97f, 1.0f, 0.95f), &m_peakBrush)))
        return false;

    return true;
}

void RadialVisualizer::ReleaseResources()
{
    if (m_roundStroke)
    {
        m_roundStroke->Release();
        m_roundStroke = nullptr;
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
}

void RadialVisualizer::OnResize(D2D1_RECT_F contentBounds)
{
    if (!m_radialBrush)
        return;

    const float width = contentBounds.right - contentBounds.left;
    const float height = contentBounds.bottom - contentBounds.top;
    const float cx = contentBounds.left + (width * 0.5f);
    const float cy = contentBounds.top + (height * 0.5f);
    const float maxR = std::min(width, height) * 0.45f;

    m_radialBrush->SetCenter(D2D1::Point2F(cx, cy));
    m_radialBrush->SetRadiusX(maxR);
    m_radialBrush->SetRadiusY(maxR);
}

void RadialVisualizer::Render(ID2D1DeviceContext *target, D2D1_RECT_F contentBounds, const AudioFrameData &audio)
{
    if (!target || !m_radialBrush || !m_peakBrush || !m_roundStroke)
        return;

    const float width = contentBounds.right - contentBounds.left;
    const float height = contentBounds.bottom - contentBounds.top;
    const float cx = contentBounds.left + (width * 0.5f);
    const float cy = contentBounds.top + (height * 0.5f);
    const float minDim = std::min(width, height);

    const auto &bars = audio.spectrum;
    float bassEnergy = (bars[0] + bars[1] + bars[2] + bars[3]) * 0.25f;
    const float baseRadius = (minDim * 0.18f) + (bassEnergy * minDim * 0.05f);
    const float maxRayLength = minDim * 0.24f;

    D2D1_ELLIPSE innerRing = D2D1::Ellipse(D2D1::Point2F(cx, cy), baseRadius - 4.0f, baseRadius - 4.0f);
    target->DrawEllipse(innerRing, m_radialBrush, 2.5f);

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

        target->DrawLine(pStart, pEnd, m_radialBrush, strokeThickness, m_roundStroke);

        float peakR = baseRadius + std::max(4.0f, m_peaks[i] * maxRayLength) + 7.0f;
        D2D1_ELLIPSE peakDot = D2D1::Ellipse(
            D2D1::Point2F(cx + peakR * cosA, cy + peakR * sinA),
            strokeThickness * 0.35f,
            strokeThickness * 0.35f);
        target->FillEllipse(peakDot, m_peakBrush);
    }
}