#pragma once

#include "visualizers/IVisualizer.hpp"

class NcsSphereVisualizer : public IVisualizer
{
public:
    bool CreateResources(ID2D1DeviceContext *target) override;
    void ReleaseResources() override;
    void OnThemeChanged(NCSTheme theme) override;
    void Render(ID2D1DeviceContext *target, D2D1_RECT_F contentBounds, const AudioFrameData &audio) override;

private:
    void ApplyThemeColors();

    float m_phase = 0.0f;
    NCSTheme m_theme = NCSTheme::YellowGreen;

    ID2D1SolidColorBrush *m_glowBrush = nullptr;
    ID2D1SolidColorBrush *m_dotBrush = nullptr;
};