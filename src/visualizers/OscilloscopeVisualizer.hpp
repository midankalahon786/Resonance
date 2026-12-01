#pragma once

#include "visualizers/IVisualizer.hpp"

class OscilloscopeVisualizer : public IVisualizer
{
public:
    bool CreateResources(ID2D1DeviceContext *target) override;
    void ReleaseResources() override;
    void OnResize(D2D1_RECT_F contentBounds) override;
    void Render(ID2D1DeviceContext *target, D2D1_RECT_F contentBounds, const AudioFrameData &audio) override;

private:
    ID2D1LinearGradientBrush *m_gradientBrush = nullptr;
    ID2D1SolidColorBrush *m_centerLineBrush = nullptr;
};