#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <d2d1.h>
#include <dwrite.h>
#include <string>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "dwmapi.lib")

class Overlay {
public:
    Overlay() = default;
    ~Overlay() { shutdown(); }

    bool init(HINSTANCE hInst);
    void shutdown();
    void begin();
    void end();
    void drawLine(float x1, float y1, float x2, float y2, float r, float g, float b, float a, float thickness = 1.0f);
    void drawBox(float x, float y, float w, float h, float r, float g, float b, float a, float thickness = 1.0f);
    void drawFilledRect(float x, float y, float w, float h, float r, float g, float b, float a);
    void drawText(float x, float y, const char* text, float r, float g, float b, float a);

    bool pumpMessages(); // returns false if should quit
    HWND hwnd() const { return hwnd_; }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    bool createWindow(HINSTANCE hInst);
    bool createD3D();
    bool createD2D();
    void cleanupD2D();
    void cleanupD3D();

    HWND hwnd_ = nullptr;
    int width_ = 0;
    int height_ = 0;

    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* ctx_ = nullptr;
    IDXGISwapChain* swap_ = nullptr;
    ID3D11RenderTargetView* rtv_ = nullptr;

    ID2D1Factory* d2dFactory_ = nullptr;
    ID2D1RenderTarget* d2dTarget_ = nullptr;
    ID2D1SolidColorBrush* brush_ = nullptr;
    IDWriteFactory* dwFactory_ = nullptr;
    IDWriteTextFormat* textFormat_ = nullptr;
};
