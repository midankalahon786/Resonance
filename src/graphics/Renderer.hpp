#pragma once

#include <memory>
#include <unordered_map>
#include "core/Types.hpp"
#include "graphics/GraphicsDevice.hpp"
#include "graphics/TopBar.hpp"
#include "visualizers/IVisualizer.hpp"

class Renderer
{
public:
    Renderer() = default;
    ~Renderer();

    bool Initialize(HWND hwnd);
    void Resize(UINT width, UINT height);

    void Render(VisualMode mode, const AudioFrameData &audio);

    void SetTransparentMode(bool transparent);
    void SetNCSTheme(NCSTheme theme);
    TopBar &GetTopBar() { return m_topBar; }

private:
    D2D1_RECT_F ContentBounds() const;

    GraphicsDevice m_device;
    TopBar m_topBar;
    bool m_transparent = false;
    NCSTheme m_ncsTheme = NCSTheme::YellowGreen;

    std::unordered_map<VisualMode, std::unique_ptr<IVisualizer>> m_visualizers;
};