#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <d2d1.h>
#include <dwrite.h>
#include <cstdint>
#include <string>
#include <vector>

class Overlay;

struct EspPlayer {
    std::string name;
    float headX = 0.f;
    float headY = 0.f;
    float footX = 0.f;
    float footY = 0.f;
    float distance = 0.f;
    bool onScreen = false;
    uintptr_t address = 0;
};

struct EspConfig {
    bool enabled = true;
    bool showNames = true;
    bool showDistance = true;
    bool showBoxes = true;
    bool showSkeleton = false; // needs bone map per rig; off by default
    float maxDistance = 1000.0f;
    float colorR = 1.0f;
    float colorG = 0.45f;
    float colorB = 0.1f;
};

class ESP {
public:
    void update(uintptr_t base);
    void render(Overlay& overlay, int screenW, int screenH);
    EspConfig& config() { return config_; }
    const std::vector<EspPlayer>& players() const { return players_; }

private:
    std::vector<EspPlayer> players_;
    EspConfig config_;
};
