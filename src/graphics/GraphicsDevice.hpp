#pragma once

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d2d1_1.h>
#include <dcomp.h>

class GraphicsDevice
{
public:
    GraphicsDevice() = default;
    ~GraphicsDevice();

    bool Initialize(HWND hwnd);
    void Resize(UINT width, UINT height);
    void Present();

    ID2D1DeviceContext *Context() const { return m_target; }
    D2D1_SIZE_F Size() const;

private:
    bool CreateSwapChainBitmap();

    UINT m_width = 800;
    UINT m_height = 450;

    ID3D11Device *m_d3dDevice = nullptr;
    IDXGIDevice *m_dxgiDevice = nullptr;
    IDXGISwapChain1 *m_swapChain = nullptr;

    ID2D1Factory1 *m_factory = nullptr;
    ID2D1Device *m_d2dDevice = nullptr;
    ID2D1DeviceContext *m_target = nullptr;
    ID2D1Bitmap1 *m_targetBitmap = nullptr;

    IDCompositionDevice *m_dcompDevice = nullptr;
    IDCompositionTarget *m_dcompTarget = nullptr;
    IDCompositionVisual *m_dcompVisual = nullptr;
};