#include "graphics/Renderer.hpp"
#include "visualizers/SpectrumVisualizer.hpp"
#include "visualizers/OscilloscopeVisualizer.hpp"
#include "visualizers/RadialVisualizer.hpp"
#include "visualizers/NcsSphereVisualizer.hpp"

Renderer::~Renderer()
{
    for (auto &[mode, viz] : m_visualizers)
    {
        if (viz)
            viz->ReleaseResources();
    }
    m_visualizers.clear();
}

bool Renderer::Initialize(HWND hwnd)
{
    if (!m_device.Initialize(hwnd))
        return false;

    ID2D1DeviceContext *ctx = m_device.Context();
    if (!m_topBar.Initialize(ctx))
        return false;

    m_visualizers[VisualMode::SpectrumBars] = std::make_unique<SpectrumVisualizer>();
    m_visualizers[VisualMode::Oscilloscope] = std::make_unique<OscilloscopeVisualizer>();
    m_visualizers[VisualMode::CircularRadial] = std::make_unique<RadialVisualizer>();
    m_visualizers[VisualMode::NCSCircle] = std::make_unique<NcsSphereVisualizer>();

    D2D1_RECT_F bounds = ContentBounds();
    for (auto &[mode, viz] : m_visualizers)
    {
        if (!viz->CreateResources(ctx))
            return false;
        viz->OnResize(bounds);
        viz->OnThemeChanged(m_ncsTheme);
    }

    return true;
}

D2D1_RECT_F Renderer::ContentBounds() const
{
    D2D1_SIZE_F size = m_device.Size();
    float top = m_transparent ? 0.0f : TopBar::HEIGHT;
    return D2D1::RectF(0.0f, top, size.width, size.height);
}

void Renderer::Resize(UINT width, UINT height)
{
    m_device.Resize(width, height);
    D2D1_RECT_F bounds = ContentBounds();
    for (auto &[mode, viz] : m_visualizers)
    {
        viz->OnResize(bounds);
    }
}

void Renderer::SetTransparentMode(bool transparent)
{
    m_transparent = transparent;
    m_topBar.ClearHover();
    D2D1_RECT_F bounds = ContentBounds();
    for (auto &[mode, viz] : m_visualizers)
    {
        viz->OnResize(bounds);
    }
}

void Renderer::SetNCSTheme(NCSTheme theme)
{
    m_ncsTheme = theme;
    for (auto &[mode, viz] : m_visualizers)
    {
        viz->OnThemeChanged(theme);
    }
}

void Renderer::Render(VisualMode mode, const AudioFrameData &audio)
{
    ID2D1DeviceContext *ctx = m_device.Context();
    if (!ctx)
        return;

    ctx->BeginDraw();
    if (m_transparent)
    {
        ctx->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
    }
    else
    {
        ctx->Clear(D2D1::ColorF(0.05f, 0.06f, 0.08f, 1.0f));
    }

    auto it = m_visualizers.find(mode);
    if (it != m_visualizers.end() && it->second)
    {
        it->second->Render(ctx, ContentBounds(), audio);
    }

    if (!m_transparent)
    {
        m_topBar.Draw(ctx, m_device.Size().width);
    }

    ctx->EndDraw();
    m_device.Present();
}