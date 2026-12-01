#include "graphics/TopBar.hpp"

TopBar::~TopBar()
{
    if (m_borderBrush)
    {
        m_borderBrush->Release();
        m_borderBrush = nullptr;
    }
    if (m_textBrush)
    {
        m_textBrush->Release();
        m_textBrush = nullptr;
    }
    if (m_hoverBrush)
    {
        m_hoverBrush->Release();
        m_hoverBrush = nullptr;
    }
    if (m_bgBrush)
    {
        m_bgBrush->Release();
        m_bgBrush = nullptr;
    }
    if (m_textFormat)
    {
        m_textFormat->Release();
        m_textFormat = nullptr;
    }
    if (m_dwriteFactory)
    {
        m_dwriteFactory->Release();
        m_dwriteFactory = nullptr;
    }
}

bool TopBar::Initialize(ID2D1DeviceContext *target)
{
    if (!target)
        return false;

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0.08f, 0.09f, 0.12f, 1.0f), &m_bgBrush)))
        return false;

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.10f), &m_hoverBrush)))
        return false;

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.97f, 1.0f, 0.95f), &m_textBrush)))
        return false;

    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.14f), &m_borderBrush)))
        return false;

    HRESULT hr = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown **>(&m_dwriteFactory));
    if (FAILED(hr))
        return false;

    hr = m_dwriteFactory->CreateTextFormat(
        L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
        12.5f, L"en-us", &m_textFormat);
    if (FAILED(hr))
        return false;

    m_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    m_textFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    return true;
}

TopBarTab TopBar::HitTest(int x, int y)
{
    m_hovered = TopBarTab::None;
    if (y >= 0 && y < static_cast<int>(HEIGHT))
    {
        if (x >= 8 && x <= 118)
            m_hovered = TopBarTab::AudioDevice;
        else if (x >= 124 && x <= 228)
            m_hovered = TopBarTab::VisualMode;
    }
    return m_hovered;
}

void TopBar::Draw(ID2D1DeviceContext *target, float windowWidth)
{
    if (!target || !m_bgBrush || !m_textBrush || !m_textFormat)
        return;

    target->FillRectangle(D2D1::RectF(0.0f, 0.0f, windowWidth, HEIGHT), m_bgBrush);

    if (m_borderBrush)
    {
        target->DrawLine(
            D2D1::Point2F(0.0f, HEIGHT),
            D2D1::Point2F(windowWidth, HEIGHT),
            m_borderBrush, 1.0f);
    }

    D2D1_RECT_F audioRect = D2D1::RectF(8.0f, 4.0f, 118.0f, HEIGHT - 4.0f);
    D2D1_RECT_F modeRect = D2D1::RectF(124.0f, 4.0f, 228.0f, HEIGHT - 4.0f);

    if (m_hovered == TopBarTab::AudioDevice && m_hoverBrush)
        target->FillRoundedRectangle(D2D1::RoundedRect(audioRect, 4.0f, 4.0f), m_hoverBrush);
    else if (m_hovered == TopBarTab::VisualMode && m_hoverBrush)
        target->FillRoundedRectangle(D2D1::RoundedRect(modeRect, 4.0f, 4.0f), m_hoverBrush);

    (target->DrawText)(L"Audio Device \u25BE", 14, m_textFormat, audioRect, m_textBrush);
    (target->DrawText)(L"Visual Mode \u25BE", 13, m_textFormat, modeRect, m_textBrush);
}