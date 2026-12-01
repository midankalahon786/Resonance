#include "graphics/GraphicsDevice.hpp"
#include <algorithm>

GraphicsDevice::~GraphicsDevice()
{
    if (m_target)
    {
        m_target->SetTarget(nullptr);
    }
    if (m_targetBitmap)
    {
        m_targetBitmap->Release();
        m_targetBitmap = nullptr;
    }
    if (m_dcompVisual)
    {
        m_dcompVisual->Release();
        m_dcompVisual = nullptr;
    }
    if (m_dcompTarget)
    {
        m_dcompTarget->Release();
        m_dcompTarget = nullptr;
    }
    if (m_dcompDevice)
    {
        m_dcompDevice->Release();
        m_dcompDevice = nullptr;
    }
    if (m_swapChain)
    {
        m_swapChain->Release();
        m_swapChain = nullptr;
    }
    if (m_target)
    {
        m_target->Release();
        m_target = nullptr;
    }
    if (m_d2dDevice)
    {
        m_d2dDevice->Release();
        m_d2dDevice = nullptr;
    }
    if (m_factory)
    {
        m_factory->Release();
        m_factory = nullptr;
    }
    if (m_dxgiDevice)
    {
        m_dxgiDevice->Release();
        m_dxgiDevice = nullptr;
    }
    if (m_d3dDevice)
    {
        m_d3dDevice->Release();
        m_d3dDevice = nullptr;
    }
}

bool GraphicsDevice::CreateSwapChainBitmap()
{
    if (!m_swapChain || !m_target)
        return false;

    IDXGISurface *surface = nullptr;
    HRESULT hr = m_swapChain->GetBuffer(0, __uuidof(IDXGISurface), reinterpret_cast<void **>(&surface));
    if (FAILED(hr))
        return false;

    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        96.0f, 96.0f);

    hr = m_target->CreateBitmapFromDxgiSurface(surface, &props, &m_targetBitmap);
    surface->Release();
    if (FAILED(hr))
        return false;

    m_target->SetTarget(m_targetBitmap);
    return true;
}

bool GraphicsDevice::Initialize(HWND hwnd)
{
    RECT rc{};
    GetClientRect(hwnd, &rc);
    m_width = std::max<UINT>(1, rc.right - rc.left);
    m_height = std::max<UINT>(1, rc.bottom - rc.top);

    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        nullptr, 0, D3D11_SDK_VERSION, &m_d3dDevice, nullptr, nullptr);
    if (FAILED(hr))
        return false;

    hr = m_d3dDevice->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void **>(&m_dxgiDevice));
    if (FAILED(hr))
        return false;

    hr = D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED,
        __uuidof(ID2D1Factory1),
        nullptr,
        reinterpret_cast<void **>(&m_factory));
    if (FAILED(hr))
        return false;

    hr = m_factory->CreateDevice(m_dxgiDevice, &m_d2dDevice);
    if (FAILED(hr))
        return false;

    hr = m_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &m_target);
    if (FAILED(hr))
        return false;

    IDXGIAdapter *adapter = nullptr;
    hr = m_dxgiDevice->GetAdapter(&adapter);
    if (FAILED(hr))
        return false;

    IDXGIFactory2 *dxgiFactory = nullptr;
    hr = adapter->GetParent(__uuidof(IDXGIFactory2), reinterpret_cast<void **>(&dxgiFactory));
    adapter->Release();
    if (FAILED(hr))
        return false;

    DXGI_SWAP_CHAIN_DESC1 scDesc{};
    scDesc.Width = m_width;
    scDesc.Height = m_height;
    scDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    scDesc.SampleDesc.Count = 1;
    scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scDesc.BufferCount = 2;
    scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    scDesc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;

    hr = dxgiFactory->CreateSwapChainForComposition(m_dxgiDevice, &scDesc, nullptr, &m_swapChain);
    dxgiFactory->Release();
    if (FAILED(hr))
        return false;

    if (!CreateSwapChainBitmap())
        return false;

    hr = DCompositionCreateDevice(m_dxgiDevice, __uuidof(IDCompositionDevice), reinterpret_cast<void **>(&m_dcompDevice));
    if (FAILED(hr))
        return false;

    hr = m_dcompDevice->CreateTargetForHwnd(hwnd, TRUE, &m_dcompTarget);
    if (FAILED(hr))
        return false;

    hr = m_dcompDevice->CreateVisual(&m_dcompVisual);
    if (FAILED(hr))
        return false;

    m_dcompVisual->SetContent(m_swapChain);
    m_dcompTarget->SetRoot(m_dcompVisual);
    m_dcompDevice->Commit();
    return true;
}

void GraphicsDevice::Resize(UINT width, UINT height)
{
    if (!m_swapChain || !m_target)
        return;

    m_width = std::max<UINT>(1, width);
    m_height = std::max<UINT>(1, height);

    m_target->SetTarget(nullptr);
    if (m_targetBitmap)
    {
        m_targetBitmap->Release();
        m_targetBitmap = nullptr;
    }

    if (SUCCEEDED(m_swapChain->ResizeBuffers(0, m_width, m_height, DXGI_FORMAT_UNKNOWN, 0)))
    {
        CreateSwapChainBitmap();
    }
}

D2D1_SIZE_F GraphicsDevice::Size() const
{
    return m_target ? m_target->GetSize() : D2D1::SizeF(static_cast<float>(m_width), static_cast<float>(m_height));
}

void GraphicsDevice::Present()
{
    if (m_swapChain)
    {
        m_swapChain->Present(1, 0);
    }
}