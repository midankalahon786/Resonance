#include "visualizers/NcsSphereVisualizer.hpp"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float PI = 3.14159265358979323846f;
}

bool NcsSphereVisualizer::CreateResources(ID2D1DeviceContext *target)
{
    if (!target)
        return false;

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0.88f, 0.98f, 0.22f, 0.22f), &m_glowBrush)))
        return false;

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0.92f, 1.0f, 0.28f, 1.0f), &m_dotBrush)))
        return false;

    ApplyThemeColors();
    return true;
}

void NcsSphereVisualizer::ReleaseResources()
{
    if (m_dotBrush)
    {
        m_dotBrush->Release();
        m_dotBrush = nullptr;
    }
    if (m_glowBrush)
    {
        m_glowBrush->Release();
        m_glowBrush = nullptr;
    }
}

void NcsSphereVisualizer::OnThemeChanged(NCSTheme theme)
{
    m_theme = theme;
    ApplyThemeColors();
}

void NcsSphereVisualizer::ApplyThemeColors()
{
    if (!m_glowBrush || !m_dotBrush)
        return;

    switch (m_theme)
    {
    case NCSTheme::YellowGreen:
        m_glowBrush->SetColor(D2D1::ColorF(0.88f, 0.98f, 0.22f, 0.22f));
        m_dotBrush->SetColor(D2D1::ColorF(0.92f, 1.00f, 0.28f, 1.0f));
        break;
    case NCSTheme::ElectricCyan:
        m_glowBrush->SetColor(D2D1::ColorF(0.05f, 0.85f, 1.00f, 0.24f));
        m_dotBrush->SetColor(D2D1::ColorF(0.15f, 0.94f, 1.00f, 1.0f));
        break;
    case NCSTheme::CrimsonRed:
        m_glowBrush->SetColor(D2D1::ColorF(1.00f, 0.15f, 0.25f, 0.25f));
        m_dotBrush->SetColor(D2D1::ColorF(1.00f, 0.24f, 0.34f, 1.0f));
        break;
    case NCSTheme::RoyalPurple:
        m_glowBrush->SetColor(D2D1::ColorF(0.68f, 0.25f, 1.00f, 0.25f));
        m_dotBrush->SetColor(D2D1::ColorF(0.78f, 0.40f, 1.00f, 1.0f));
        break;
    }
}

void NcsSphereVisualizer::Render(ID2D1DeviceContext *target, D2D1_RECT_F contentBounds, const AudioFrameData &audio)
{
    if (!target || !m_glowBrush || !m_dotBrush)
        return;

    const float width = contentBounds.right - contentBounds.left;
    const float height = contentBounds.bottom - contentBounds.top;
    const float cx = contentBounds.left + (width * 0.5f);
    const float cy = contentBounds.top + (height * 0.5f);
    const float minDim = std::min(width, height);

    const auto &bars = audio.spectrum;
    float bassEnergy = (bars[0] + bars[1] + bars[2] + bars[3]) * 0.25f;
    float midEnergy = (bars[8] + bars[10] + bars[12] + bars[14]) * 0.25f;
    float highEnergy = (bars[20] + bars[22] + bars[24] + bars[26]) * 0.25f;

    m_phase += 0.015f + (bassEnergy * 0.025f);
    const float baseRadius = (minDim * 0.31f) + (bassEnergy * minDim * 0.035f);

    D2D1_ELLIPSE outerHalo = D2D1::Ellipse(D2D1::Point2F(cx, cy), baseRadius * 1.04f, baseRadius * 1.04f);
    target->DrawEllipse(outerHalo, m_glowBrush, 10.0f);

    constexpr int NUM_RINGS = 44;
    constexpr int NUM_COLS = 84;

    const float rotY = m_phase * 0.65f;
    const float rotX = 0.42f + std::sin(m_phase * 0.3f) * 0.15f;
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

            float wave1 = std::sin(theta * 3.0f + phi * 2.0f + m_phase * 1.4f) * (0.04f + bassEnergy * 0.22f);
            float wave2 = std::cos(theta * 5.0f - phi * 4.0f - m_phase * 1.9f) * (0.02f + midEnergy * 0.16f);
            float wave3 = std::sin(phi * 7.0f + m_phase * 2.2f) * (bandVal * 0.12f + highEnergy * 0.06f);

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

            m_dotBrush->SetOpacity(alpha);
            target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(px, py), dotRadius, dotRadius), m_dotBrush);
        }
    }

    m_dotBrush->SetOpacity(1.0f);
}