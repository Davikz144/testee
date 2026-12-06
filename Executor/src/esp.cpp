#include "esp.hpp"
#include "memory.hpp"
#include "offsets.hpp"
#include <windows.h>
#include <algorithm>

namespace {

std::string readName(uintptr_t inst) {
    // Roblox instance name: [inst + kInstanceName] points to string structure
    uintptr_t namePtr = inst + offsets::kInstanceName;
    // try Roblox string layout
    std::string n = mem::readRobloxString(namePtr, limits::kMaxName);
    if (!n.empty()) return n;
    // fallback: pointer to cstr
    auto p = mem::readPtr(namePtr);
    if (p && *p) n = mem::readCString(*p, limits::kMaxName);
    return n;
}

std::string readClassName(uintptr_t inst) {
    auto desc = mem::readPtr(inst + offsets::kInstanceClassDesc);
    if (!desc || !*desc) return {};
    auto namePtr = mem::readPtr(*desc + offsets::kClassDescName);
    if (!namePtr || !*namePtr) return {};
    return mem::readCString(*namePtr, limits::kMaxName);
}

std::vector<uintptr_t> getChildren(uintptr_t inst) {
    std::vector<uintptr_t> out;
    auto start = mem::readPtr(inst + offsets::kInstanceChildren);
    auto end = mem::readPtr(inst + offsets::kInstanceChildrenEnd);
    if (!start || !end || *end < *start) return out;
    size_t bytes = *end - *start;
    size_t count = bytes / sizeof(uintptr_t);
    if (count > limits::kMaxChildren) count = limits::kMaxChildren;
    out.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        auto child = mem::readPtr(*start + i * sizeof(uintptr_t));
        if (child && *child) out.push_back(*child);
    }
    return out;
}

uintptr_t findChildByClass(uintptr_t inst, const char* className) {
    auto kids = getChildren(inst);
    for (uintptr_t k : kids) {
        if (readClassName(k) == className) return k;
    }
    return 0;
}

uintptr_t findChildByName(uintptr_t inst, const char* name) {
    auto kids = getChildren(inst);
    for (uintptr_t k : kids) {
        if (readName(k) == name) return k;
    }
    return 0;
}

std::optional<math::Vec3> readPartPosition(uintptr_t part) {
    auto prim = mem::readPtr(part + offsets::kPrimitive);
    if (!prim || !*prim) return std::nullopt;
    auto x = mem::read<float>(*prim + offsets::kPrimitivePos + 0);
    auto y = mem::read<float>(*prim + offsets::kPrimitivePos + 4);
    auto z = mem::read<float>(*prim + offsets::kPrimitivePos + 8);
    if (!x || !y || !z) return std::nullopt;
    return math::Vec3{*x, *y, *z};
}

std::optional<math::Mat4> readViewMatrix() {
    if (offsets::kVisualEnginePtr == 0) return std::nullopt;
    auto ve = mem::readPtr(mem::base() + offsets::kVisualEnginePtr);
    if (!ve || !*ve) return std::nullopt;
    auto m = mem::read<math::Mat4>(*ve + offsets::kViewMatrix);
    if (!m) return std::nullopt;
    return m;
}

} // namespace

void ESP::update() {
    players.clear();
    if (!config.enabled) return;
    if (offsets::kDataModelPtr == 0 || offsets::kVisualEnginePtr == 0) return;

    auto dm = mem::readPtr(mem::base() + offsets::kDataModelPtr);
    if (!dm || !*dm) return;

    uintptr_t playersService = 0;
    // Players is a child of DataModel
    for (uintptr_t c : getChildren(*dm)) {
        if (readClassName(c) == "Players") { playersService = c; break; }
    }
    if (!playersService) return;

    auto lp = mem::readPtr(playersService + offsets::kLocalPlayer);
    uintptr_t local = lp ? *lp : 0;

    auto kids = getChildren(playersService);
    players.reserve(std::min(kids.size(), limits::kMaxPlayers));
    for (uintptr_t pl : kids) {
        if (players.size() >= limits::kMaxPlayers) break;
        if (readClassName(pl) != "Player") continue;
        if (pl == local) continue;

        auto charPtr = mem::readPtr(pl + offsets::kPlayerCharacter);
        if (!charPtr || !*charPtr) continue;
        uintptr_t character = *charPtr;

        uintptr_t hrp = findChildByName(character, "HumanoidRootPart");
        if (!hrp) hrp = findChildByName(character, "Head");
        if (!hrp) continue;

        auto pos = readPartPosition(hrp);
        if (!pos) continue;

        EspPlayer ep{};
        ep.name = readName(pl);
        ep.world = *pos;
        ep.distance = 0.0f;

        uintptr_t hum = findChildByClass(character, "Humanoid");
        if (hum) {
            auto h = mem::read<float>(hum + offsets::kHumanoidHealth);
            auto mh = mem::read<float>(hum + offsets::kHumanoidMaxHealth);
            if (h) ep.health = *h;
            if (mh) ep.maxHealth = *mh;
        }

        // distance from local
        if (local) {
            auto lchar = mem::readPtr(local + offsets::kPlayerCharacter);
            if (lchar && *lchar) {
                uintptr_t lhrp = findChildByName(*lchar, "HumanoidRootPart");
                if (lhrp) {
                    auto lpos = readPartPosition(lhrp);
                    if (lpos) {
                        float dx = pos->x - lpos->x;
                        float dy = pos->y - lpos->y;
                        float dz = pos->z - lpos->z;
                        ep.distance = std::sqrt(dx*dx + dy*dy + dz*dz);
                    }
                }
            }
        }

        players.push_back(std::move(ep));
    }
}

void ESP::render(Overlay& ov, int screenW, int screenH) {
    if (!config.enabled) return;
    auto vmOpt = readViewMatrix();
    if (!vmOpt) return;
    const math::Mat4& vm = *vmOpt;

    for (const auto& p : players) {
        if (config.maxDistance > 0.0f && p.distance > config.maxDistance) continue;

        math::Vec3 head = p.world; head.y += 3.0f;
        math::Vec3 feet = p.world; feet.y -= 3.0f;

        math::Vec2 headS{}, feetS{};
        if (!math::worldToScreen(head, vm, screenW, screenH, headS)) continue;
        if (!math::worldToScreen(feet, vm, screenW, screenH, feetS)) continue;

        float height = feetS.y - headS.y;
        if (height < 2.f || height > (float)screenH * 2.f) continue;
        float width = height * 0.5f;
        float x = headS.x - width * 0.5f;
        float y = headS.y;

        ov.drawBox(x, y, width, height, 1.0f, 0.2f, 1.0f, 0.8f);
        if (config.showNames && !p.name.empty()) {
            ov.drawText(x, y - 14.f, p.name.c_str(), 1.f, 1.f, 1.f, 1.f);
        }
        if (config.showHealth && p.maxHealth > 0.f) {
            float ratio = std::clamp(p.health / p.maxHealth, 0.f, 1.f);
            float barH = height * ratio;
            ov.drawFilledRect(x - 4.f, y + (height - barH), 2.f, barH, 0.2f, 1.f, 0.2f, 0.9f);
        }
        if (config.showDistance) {
            char buf[64];
            wsprintfA(buf, "%.0fm", p.distance);
            ov.drawText(x, feetS.y + 2.f, buf, 1.f, 1.f, 0.6f, 1.f);
        }
    }
}
