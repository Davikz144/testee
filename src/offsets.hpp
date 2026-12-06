#pragma once
#include <cstdint>

// -----------------------------------------------------------------------------
// OFFSETS — bloco único. Roblox atualiza e esses RVAs mudam.
// Como obter: ReClass/CE no RobloxPlayerBeta.exe, ou dumper do DataModel.
// Fluxo: VisualEngine -> DataModel -> Workspace/Players/LocalPlayer/Character.
// FILL: confirme no build atual antes de injetar. RVAs são relativos ao base.
// -----------------------------------------------------------------------------
namespace offsets {
    // RVAs (module base + RVA = pointer-to-pointer or struct)
    constexpr uintptr_t kVisualEnginePtr   = 0x0;    // FILL: RVA do ponteiro VisualEngine
    constexpr uintptr_t kDataModelPtr      = 0x0;    // FILL: RVA do ponteiro DataModel

    // VisualEngine
    constexpr uintptr_t kViewMatrix        = 0x4B0;  // VisualEngine + off = float[4][4] (row-major)
    constexpr uintptr_t kClientDimensions  = 0x720;  // VisualEngine + off = int[2] {w,h}

    // Instance
    constexpr uintptr_t kInstanceName      = 0xB0;   // Name (Roblox string)
    constexpr uintptr_t kInstanceClassDesc = 0x18;   // ClassDescriptor*
    constexpr uintptr_t kClassDescName     = 0x8;    // ClassDescriptor::Name (const char*)
    constexpr uintptr_t kInstanceChildren  = 0x70;   // children vector start ptr
    constexpr uintptr_t kInstanceChildrenEnd = 0x78; // children vector end ptr
    constexpr uintptr_t kInstanceParent    = 0x50;

    // DataModel / Players
    constexpr uintptr_t kLocalPlayer       = 0x280;  // Players::LocalPlayer
    constexpr uintptr_t kPlayerCharacter   = 0x2E0;  // Player::Character (Model*)

    // Humanoid
    constexpr uintptr_t kHumanoidHealth    = 0x194;
    constexpr uintptr_t kHumanoidMaxHealth = 0x1B4;
    constexpr uintptr_t kHumanoidWalkSpeed = 0x1D4;
    constexpr uintptr_t kHumanoidJumpPower = 0x1B0;

    // BasePart / Primitive
    constexpr uintptr_t kPrimitive         = 0x160;  // BasePart::Primitive
    constexpr uintptr_t kPrimitivePos      = 0x140;  // Primitive::Position (Vector3)
    constexpr uintptr_t kPrimitiveSize     = 0x1B0;  // Primitive::Size (Vector3)
}

namespace limits {
    constexpr size_t kMaxPlayers = 64;
    constexpr size_t kMaxChildren = 4096;
    constexpr size_t kMaxName = 128;
    constexpr size_t kMaxInstances = 8192;
}
