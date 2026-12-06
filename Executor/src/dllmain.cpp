#include <windows.h>
#include <cstdio>
#include <cstdint>
#include "memory.hpp"
#include "offsets.hpp"
#include "overlay.hpp"
#include "esp.hpp"
#include "script_engine.hpp"

static Overlay g_overlay;
static ESP g_esp;
static ScriptEngine g_script;
static uintptr_t g_base = 0;
static HMODULE g_module = nullptr;

static void DrawStatus(Overlay& ov, const EspConfig& cfg, int playerCount) {
    ov.drawFilledRect(10.f, 10.f, 260.f, 72.f, 0.f, 0.f, 0.f, 0.45f);
    ov.drawText(18.f, 16.f, "RBX Bench | absolute olliE", 1.f, 0.85f, 0.2f, 1.f);
    char line1[128];
    snprintf(line1, sizeof(line1), "ESP: %s  [F1 toggle]  [END unload]", cfg.enabled ? "ON" : "OFF");
    ov.drawText(18.f, 34.f, line1, 0.9f, 0.9f, 0.9f, 1.f);
    char line2[128];
    snprintf(line2, sizeof(line2), "Players: %d  Base: 0x%llX", playerCount, (unsigned long long)g_base);
    ov.drawText(18.f, 52.f, line2, 0.7f, 0.9f, 0.7f, 1.f);
}

static DWORD WINAPI MainThread(LPVOID) {
    AllocConsole();
    FILE* f = nullptr;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONIN$", "r", stdin);
    SetConsoleTitleA("RBX Bench");

    g_base = mem::base();
    std::printf("[bench] base: 0x%llX\n", (unsigned long long)g_base);
    std::printf("[bench] commands: help | players | speed <n> | jump <n> | exec <text>\n");
    std::printf("[bench] F1 toggles ESP, END unloads.\n");

    if (!g_overlay.init(g_module)) {
        std::printf("[bench] overlay init failed.\n");
    } else {
        std::printf("[bench] overlay up.\n");
    }

    g_script.start(g_base);

    bool lastF1 = false;
    EspConfig& cfg = g_esp.config();
    auto lastUpdate = GetTickCount64();

    while (true) {
        if (GetAsyncKeyState(VK_END) & 1) break;
        if (!g_overlay.pumpMessages()) break;

        bool f1 = (GetAsyncKeyState(VK_F1) & 0x8000) != 0;
        if (f1 && !lastF1) cfg.enabled = !cfg.enabled;
        lastF1 = f1;

        ULONGLONG now = GetTickCount64();
        if (now - lastUpdate > 100) {
            g_esp.update(g_base);
            lastUpdate = now;
        }

        g_overlay.begin();
        DrawStatus(g_overlay, cfg, (int)g_esp.players().size());
        g_esp.render(g_overlay, g_overlay.width(), g_overlay.height());
        g_overlay.end();

        Sleep(16); // ~60fps
    }

    g_script.stop();
    g_overlay.shutdown();
    std::printf("[bench] unloaded.\n");
    Sleep(300);
    FreeConsole();
    FreeLibraryAndExitThread(g_module, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = hModule;
        DisableThreadLibraryCalls(hModule);
        HANDLE t = CreateThread(nullptr, 0, MainThread, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
