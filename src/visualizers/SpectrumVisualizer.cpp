#include "visualizers/SpectrumVisualizer.hpp"
#include <algorithm>

bool SpectrumVisualizer::CreateResources(ID2D1DeviceContext *target)
{
    if (!target)
        return false;

    D2D1_GRADIENT_STOP stops[3]{};
    stops[0] = {0.00f, D2D1::ColorF(0.00f, 0.90f, 0.80f, 1.0f)};
    stops[1] = {0.55f, D2D1::ColorF(0.45f, 0.35f, 0.98f, 1.0f)};
    stops[2] = {1.00f, D2D1::ColorF(1.00f, 0.25f, 0.55f, 1.0f)};

    ID2D1GradientStopCollection *stopCollection = nullptr;
    if (FAILED(target->CreateGradientStopCollection(stops, 3, &stopCollection)))
        return false;

    HRESULT hr = target->CreateLinearGradientBrush(
        D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 100)),
        stopCollection,
        &m_gradientBrush);
    stopCollection->Release();
    if (FAILED(hr))
        return false;

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.97f, 1.0f, 0.95f), &m_peakBrush)))
        return false;

    return true;
}

void SpectrumVisualizer::ReleaseResources()
{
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
}

void SpectrumVisualizer::OnResize(D2D1_RECT_F contentBounds)
{
    if (!m_gradientBrush)
        return;

    const float padding = 24.0f;
    m_gradientBrush->SetStartPoint(D2D1::Point2F(0.0f, contentBounds.bottom - padding));
    m_gradientBrush->SetEndPoint(D2D1::Point2F(0.0f, contentBounds.top + padding));
}

void SpectrumVisualizer::Render(ID2D1DeviceContext *target, D2D1_RECT_F contentBounds, const AudioFrameData &audio)
{
    if (!target || !m_gradientBrush || !m_peakBrush)
        return;

    const float padding = 24.0f;
    const float width = contentBounds.right - contentBounds.left;
    const float height = contentBounds.bottom - contentBounds.top;

    const float usableWidth = std::max(10.0f, width - padding * 2.0f);
    const float maxBarHeight = std::max(10.0f, height - padding * 2.0f);
    const float bottomY = contentBounds.bottom - padding;

    const auto &bars = audio.spectrum;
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

        float leftX = contentBounds.left + padding + (i * slotWidth) + (gap * 0.5f);
        float barHeight = std::max(4.0f, bars[i] * maxBarHeight);
        float topY = bottomY - barHeight;

        target->FillRectangle(D2D1::RectF(leftX, topY, leftX + barWidth, bottomY), m_gradientBrush);

        float peakOffset = std::max(4.0f, m_peaks[i] * maxBarHeight);
        float capBottomY = bottomY - peakOffset - 2.0f;
        target->FillRectangle(D2D1::RectF(leftX, capBottomY - 3.0f, leftX + barWidth, capBottomY), m_peakBrush);
    }
}