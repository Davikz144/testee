#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>

struct Vec2 { float x = 0.f, y = 0.f; };
struct Vec3 { float x = 0.f, y = 0.f, z = 0.f; };

struct Mat4 {
    float m[4][4]{};
};

inline float dot3(const Vec3& a, const Vec3& b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline Vec3 sub3(const Vec3& a, const Vec3& b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline float len3(const Vec3& a) { return std::sqrt(dot3(a, a)); }

inline bool worldToScreen(const Vec3& pos, const Mat4& view, float width, float height, Vec2& out) {
    // Row-major matrix as stored by Roblox VisualEngine.
    const float x = pos.x * view.m[0][0] + pos.y * view.m[1][0] + pos.z * view.m[2][0] + view.m[3][0];
    const float y = pos.x * view.m[0][1] + pos.y * view.m[1][1] + pos.z * view.m[2][1] + view.m[3][1];
    const float w = pos.x * view.m[0][3] + pos.y * view.m[1][3] + pos.z * view.m[2][3] + view.m[3][3];

    if (w < 0.1f) return false;
    const float invW = 1.0f / w;
    const float nx = x * invW;
    const float ny = y * invW;

    out.x = (width * 0.5f) * (1.0f + nx);
    out.y = (height * 0.5f) * (1.0f - ny);

    // Reject wildly off-screen projections to avoid garbage boxes.
    if (out.x < -width || out.x > width * 2.0f) return false;
    if (out.y < -height || out.y > height * 2.0f) return false;
    return true;
}
