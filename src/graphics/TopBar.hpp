#pragma once

#include <d2d1_1.h>
#include <dwrite.h>

enum class TopBarTab
{
    None = 0,
    AudioDevice = 1,
    VisualMode = 2
};

class TopBar
{
public:
    static constexpr float HEIGHT = 32.0f;

    TopBar() = default;
    ~TopBar();

    bool Initialize(ID2D1DeviceContext *target);
    void Draw(ID2D1DeviceContext *target, float windowWidth);

    TopBarTab HitTest(int x, int y);
    void ClearHover() { m_hovered = TopBarTab::None; }
    LONG AnchorX(TopBarTab tab) const { return (tab == TopBarTab::AudioDevice) ? 8 : 124; }

private:
    TopBarTab m_hovered = TopBarTab::None;

    IDWriteFactory *m_dwriteFactory = nullptr;
    IDWriteTextFormat *m_textFormat = nullptr;
    ID2D1SolidColorBrush *m_bgBrush = nullptr;
    ID2D1SolidColorBrush *m_hoverBrush = nullptr;
    ID2D1SolidColorBrush *m_textBrush = nullptr;
    ID2D1SolidColorBrush *m_borderBrush = nullptr;
};