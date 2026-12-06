#include "overlay.hpp"
#include <dwmapi.h>
#include <cstdio>

#pragma comment(lib, "dwmapi.lib")

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool Overlay::createWindow(HINSTANCE hInst) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"RBXBenchOverlay";
    RegisterClassExW(&wc);

    width_ = GetSystemMetrics(SM_CXSCREEN);
    height_ = GetSystemMetrics(SM_CYSCREEN);

    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        wc.lpszClassName, L"RBXBench",
        WS_POPUP, 0, 0, width_, height_,
        nullptr, nullptr, hInst, nullptr);
    if (!hwnd_) return false;

    SetLayeredWindowAttributes(hwnd_, RGB(0, 0, 0), 0, LWA_COLORKEY);
    MARGINS margins = { -1 };
    DwmExtendFrameIntoClientArea(hwnd_, &margins);
    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    return true;
}

bool Overlay::createD3D() {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = width_;
    sd.BufferDesc.Height = height_;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd_;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    D3D_FEATURE_LEVEL level{};
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &swap_, &device_, &level, &ctx_);
    if (FAILED(hr)) return false;

    ID3D11Texture2D* back = nullptr;
    hr = swap_->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back);
    if (FAILED(hr) || !back) return false;
    hr = device_->CreateRenderTargetView(back, nullptr, &rtv_);
    back->Release();
    return SUCCEEDED(hr);
}

bool Overlay::createD2D() {
    HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2dFactory_);
    if (FAILED(hr)) return false;

    ID3D11Texture2D* back = nullptr;
    hr = swap_->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back);
    if (FAILED(hr) || !back) return false;

    IDXGISurface* surface = nullptr;
    hr = back->QueryInterface(__uuidof(IDXGISurface), (void**)&surface);
    back->Release();
    if (FAILED(hr)) return false;

    D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_R8G8B8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));

    hr = d2dFactory_->CreateDxgiSurfaceRenderTarget(surface, &props, &d2dTarget_);
    surface->Release();
    if (FAILED(hr)) return false;

    hr = d2dTarget_->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), &brush_);
    if (FAILED(hr)) return false;

    hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                             reinterpret_cast<IUnknown**>(&dwFactory_));
    if (FAILED(hr)) return false;

    hr = dwFactory_->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                      DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                      14.0f, L"en-us", &textFormat_);
    if (FAILED(hr)) return false;
    textFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    textFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    return true;
}

bool Overlay::init(HINSTANCE hInst) {
    if (!createWindow(hInst)) return false;
    if (!createD3D()) return false;
    if (!createD2D()) return false;
    return true;
}

void Overlay::cleanupD2D() {
    if (textFormat_) { textFormat_->Release(); textFormat_ = nullptr; }
    if (dwFactory_) { dwFactory_->Release(); dwFactory_ = nullptr; }
    if (brush_) { brush_->Release(); brush_ = nullptr; }
    if (d2dTarget_) { d2dTarget_->Release(); d2dTarget_ = nullptr; }
    if (d2dFactory_) { d2dFactory_->Release(); d2dFactory_ = nullptr; }
}

void Overlay::cleanupD3D() {
    if (rtv_) { rtv_->Release(); rtv_ = nullptr; }
    if (swap_) { swap_->Release(); swap_ = nullptr; }
    if (ctx_) { ctx_->Release(); ctx_ = nullptr; }
    if (device_) { device_->Release(); device_ = nullptr; }
}

void Overlay::shutdown() {
    cleanupD2D();
    cleanupD3D();
    if (hwnd_) { DestroyWindow(hwnd_); hwnd_ = nullptr; }
}

void Overlay::begin() {
    if (!ctx_ || !rtv_ || !d2dTarget_) return;
    const float clear[4] = { 0.f, 0.f, 0.f, 0.f };
    ctx_->ClearRenderTargetView(rtv_, clear);
    d2dTarget_->BeginDraw();
}

void Overlay::end() {
    if (!d2dTarget_ || !swap_) return;
    d2dTarget_->EndDraw();
    swap_->Present(1, 0);
}

void Overlay::drawLine(float x1, float y1, float x2, float y2, float r, float g, float b, float a, float thickness) {
    if (!d2dTarget_ || !brush_) return;
    brush_->SetColor(D2D1::ColorF(r, g, b, a));
    d2dTarget_->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), brush_, thickness);
}

void Overlay::drawBox(float x, float y, float w, float h, float r, float g, float b, float a, float thickness) {
    if (!d2dTarget_ || !brush_) return;
    brush_->SetColor(D2D1::ColorF(r, g, b, a));
    d2dTarget_->DrawRectangle(D2D1::RectF(x, y, x + w, y + h), brush_, thickness);
}

void Overlay::drawFilledRect(float x, float y, float w, float h, float r, float g, float b, float a) {
    if (!d2dTarget_ || !brush_) return;
    brush_->SetColor(D2D1::ColorF(r, g, b, a));
    d2dTarget_->FillRectangle(D2D1::RectF(x, y, x + w, y + h), brush_);
}

void Overlay::drawText(float x, float y, const char* text, float r, float g, float b, float a) {
    if (!d2dTarget_ || !brush_ || !textFormat_ || !text) return;
    // Convert UTF-8/ASCII to wide
    wchar_t buf[256]{};
    int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, buf, 255);
    if (n <= 0) return;
    brush_->SetColor(D2D1::ColorF(r, g, b, a));
    D2D1_RECT_F rect = D2D1::RectF(x, y, x + 600.0f, y + 40.0f);
    d2dTarget_->DrawTextW(buf, static_cast<UINT32>(wcslen(buf)), textFormat_, rect, brush_);
}

bool Overlay::pumpMessages() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}
