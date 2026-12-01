#include "visualizers/OscilloscopeVisualizer.hpp"
#include <algorithm>

bool OscilloscopeVisualizer::CreateResources(ID2D1DeviceContext *target)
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

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.14f), &m_centerLineBrush)))
        return false;

    return true;
}

void OscilloscopeVisualizer::ReleaseResources()
{
    if (m_centerLineBrush)
    {
        m_centerLineBrush->Release();
        m_centerLineBrush = nullptr;
    }
    if (m_gradientBrush)
    {
        m_gradientBrush->Release();
        m_gradientBrush = nullptr;
    }
}

void OscilloscopeVisualizer::OnResize(D2D1_RECT_F contentBounds)
{
    if (!m_gradientBrush)
        return;

    const float padding = 24.0f;
    m_gradientBrush->SetStartPoint(D2D1::Point2F(0.0f, contentBounds.bottom - padding));
    m_gradientBrush->SetEndPoint(D2D1::Point2F(0.0f, contentBounds.top + padding));
}

void OscilloscopeVisualizer::Render(ID2D1DeviceContext *target, D2D1_RECT_F contentBounds, const AudioFrameData &audio)
{
    if (!target || !m_gradientBrush || !m_centerLineBrush)
        return;

    const float padding = 24.0f;
    const float width = contentBounds.right - contentBounds.left;
    const float height = contentBounds.bottom - contentBounds.top;

    const float usableWidth = std::max(10.0f, width - padding * 2.0f);
    const float centerY = contentBounds.top + (height * 0.5f);
    const float maxAmplitudeY = std::max(10.0f, (height * 0.5f) - padding);

    target->DrawLine(
        D2D1::Point2F(contentBounds.left + padding, centerY),
        D2D1::Point2F(contentBounds.right - padding, centerY),
        m_centerLineBrush,
        1.0f);

    const auto &samples = audio.waveform;
    const float stepX = usableWidth / static_cast<float>(samples.size() - 1);
    const float gain = 1.6f;

    for (size_t i = 0; i < samples.size() - 1; ++i)
    {
        float s0 = std::clamp(samples[i] * gain, -1.0f, 1.0f);
        float s1 = std::clamp(samples[i + 1] * gain, -1.0f, 1.0f);

        float x0 = contentBounds.left + padding + (i * stepX);
        float y0 = centerY - (s0 * maxAmplitudeY);

        float x1 = contentBounds.left + padding + ((i + 1) * stepX);
        float y1 = centerY - (s1 * maxAmplitudeY);

        target->DrawLine(D2D1::Point2F(x0, y0), D2D1::Point2F(x1, y1), m_gradientBrush, 2.5f);
    }
}