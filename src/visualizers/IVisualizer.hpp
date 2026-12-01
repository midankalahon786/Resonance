#pragma once

#include <d2d1_1.h>
#include "core/Types.hpp"

class IVisualizer
{
public:
    virtual ~IVisualizer() = default;

    virtual bool CreateResources(ID2D1DeviceContext *target) = 0;
    virtual void ReleaseResources() = 0;
    virtual void OnResize(D2D1_RECT_F) {}
    virtual void OnThemeChanged(NCSTheme) {}

    virtual void Render(ID2D1DeviceContext *target, D2D1_RECT_F contentBounds, const AudioFrameData &audio) = 0;
};