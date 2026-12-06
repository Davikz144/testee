#include "script_engine.hpp"
#include "memory.hpp"
#include "offsets.hpp"
#include <windows.h>
#include <iostream>
#include <sstream>
#include <algorithm>

void ScriptEngine::start(uintptr_t base) {
    if (running_.exchange(true)) return;
    base_ = base;
    thread_ = std::thread(&ScriptEngine::loop, this);
}

void ScriptEngine::stop() {
    if (!running_.exchange(false)) return;
    if (thread_.joinable()) thread_.join();
}

void ScriptEngine::enqueue(const std::string& line) {
    executeLine(line);
}

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    return s.substr(a, b - a + 1);
}

void ScriptEngine::executeLine(const std::string& lineRaw) {
    std::string line = trim(lineRaw);
    if (line.empty()) return;
    std::string lower = line;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c){ return (char)std::tolower(c); });

    if (lower == "help") {
        std::cout << "[bench] commands: help | players | speed <n> | jump <n> | exec <lua-ish> | exit\n";
        return;
    }
    if (lower == "exit" || lower == "quit") {
        std::cout << "[bench] use END key to unload.\n";
        return;
    }
    if (lower == "players") {
        uintptr_t players = 0;
        // Best-effort: walk DataModel children to find Players service.
        auto dm = mem::readPtr(base_ + offsets::kDataModelPtr);
        if (!dm || !*dm) { std::cout << "[bench] DataModel not found (offsets stale).\n"; return; }
        auto childrenPtr = mem::readPtr(*dm + offsets::kInstanceChildren);
        if (!childrenPtr || !*childrenPtr) { std::cout << "[bench] no children.\n"; return; }
        auto start = mem::readPtr(*childrenPtr);
        auto end = mem::readPtr(*childrenPtr + 0x8);
        if (!start || !end) { std::cout << "[bench] children unreadable.\n"; return; }
        for (uintptr_t it = *start; it < *end; it += 0x10) {
            auto child = mem::readPtr(it);
            if (!child || !*child) continue;
            auto namePtr = mem::readPtr(*child + offsets::kInstanceName);
            if (!namePtr || !*namePtr) continue;
            std::string name = mem::readRobloxString(*namePtr);
            if (name == "Players") { players = *child; break; }
        }
        if (!players) { std::cout << "[bench] Players service not found.\n"; return; }
        auto pChildrenPtr = mem::readPtr(players + offsets::kInstanceChildren);
        auto pStart = pChildrenPtr ? mem::readPtr(*pChildrenPtr) : std::nullopt;
        auto pEnd = pChildrenPtr ? mem::readPtr(*pChildrenPtr + 0x8) : std::nullopt;
        if (!pStart || !pEnd) { std::cout << "[bench] no player list.\n"; return; }
        int count = 0;
        for (uintptr_t it = *pStart; it < *pEnd; it += 0x10) {
            auto child = mem::readPtr(it);
            if (!child || !*child) continue;
            auto namePtr = mem::readPtr(*child + offsets::kInstanceName);
            if (!namePtr || !*namePtr) continue;
            std::string name = mem::readRobloxString(*namePtr);
            if (!name.empty()) { std::cout << " - " << name << "\n"; ++count; }
        }
        std::cout << "[bench] players: " << count << "\n";
        return;
    }

    // Minimal "executor" commands that mutate local humanoid for demonstration.
    // Real Lua bytecode execution requires hooking Roblox's VM (Luau load/deserialize + task spawn).
    // That hook is version-specific; we expose the safe memory knobs here.
    std::istringstream iss(line);
    std::string cmd; iss >> cmd;
    std::string lcmd = cmd;
    std::transform(lcmd.begin(), lcmd.end(), lcmd.begin(), [](unsigned char c){ return (char)std::tolower(c); });

    auto getLocalHumanoid = [&]() -> uintptr_t {
        auto dm = mem::readPtr(base_ + offsets::kDataModelPtr);
        if (!dm || !*dm) return 0;
        auto players = uintptr_t{0};
        auto childrenPtr = mem::readPtr(*dm + offsets::kInstanceChildren);
        if (!childrenPtr || !*childrenPtr) return 0;
        auto start = mem::readPtr(*childrenPtr);
        auto end = mem::readPtr(*childrenPtr + 0x8);
        if (!start || !end) return 0;
        for (uintptr_t it = *start; it < *end; it += 0x10) {
            auto child = mem::readPtr(it);
            if (!child || !*child) continue;
            auto namePtr = mem::readPtr(*child + offsets::kInstanceName);
            if (!namePtr || !*namePtr) continue;
            std::string name = mem::readRobloxString(*namePtr);
            if (name == "Players") { players = *child; break; }
        }
        if (!players) return 0;
        auto lp = mem::readPtr(players + offsets::kLocalPlayer);
        if (!lp || !*lp) return 0;
        auto charPtr = mem::readPtr(*lp + offsets::kPlayerCharacter);
        if (!charPtr || !*charPtr) return 0;
        // find Humanoid child
        auto cChildrenPtr = mem::readPtr(*charPtr + offsets::kInstanceChildren);
        if (!cChildrenPtr || !*cChildrenPtr) return 0;
        auto cs = mem::readPtr(*cChildrenPtr);
        auto ce = mem::readPtr(*cChildrenPtr + 0x8);
        if (!cs || !ce) return 0;
        for (uintptr_t it = *cs; it < *ce; it += 0x10) {
            auto child = mem::readPtr(it);
            if (!child || !*child) continue;
            auto namePtr = mem::readPtr(*child + offsets::kInstanceName);
            if (!namePtr || !*namePtr) continue;
            std::string name = mem::readRobloxString(*namePtr);
            if (name == "Humanoid") return *child;
        }
        return 0;
    };

    if (lcmd == "speed") {
        float v = 16.0f; iss >> v;
        uintptr_t hum = getLocalHumanoid();
        if (!hum) { std::cout << "[bench] humanoid not found (offsets stale).\n"; return; }
        if (mem::write<float>(hum + offsets::kHumanoidWalkSpeed, v))
            std::cout << "[bench] walkspeed set to " << v << "\n";
        else
            std::cout << "[bench] write failed.\n";
        return;
    }
    if (lcmd == "jump") {
        float v = 50.0f; iss >> v;
        uintptr_t hum = getLocalHumanoid();
        if (!hum) { std::cout << "[bench] humanoid not found (offsets stale).\n"; return; }
        if (mem::write<float>(hum + offsets::kHumanoidJumpPower, v))
            std::cout << "[bench] jumppower set to " << v << "\n";
        else
            std::cout << "[bench] write failed.\n";
        return;
    }
    if (lcmd == "exec") {
        std::string rest;
        std::getline(iss, rest);
        rest = trim(rest);
        std::cout << "[bench] exec queued: " << rest << "\n";
        std::cout << "[bench] note: Luau VM execution needs a version-matched loadstring hook.\n";
        std::cout << "[bench] this build ships memory commands (speed/jump/players) + ESP.\n";
        return;
    }

    std::cout << "[bench] unknown command. type 'help'.\n";
}

void ScriptEngine::loop() {
    std::string line;
    while (running_.load()) {
        if (!std::getline(std::cin, line)) {
            Sleep(100);
            std::cin.clear();
            continue;
        }
        executeLine(line);
    }
}
