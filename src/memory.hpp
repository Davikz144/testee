#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <optional>
#include <cstring>
#include <type_traits>
#include <vector>

namespace mem {
    inline uintptr_t base() {
        static uintptr_t b = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        return b;
    }

    inline bool readable(uintptr_t addr, size_t bytes) {
        if (addr < 0x10000 || bytes == 0) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT) return false;
        const DWORD guard = PAGE_GUARD | PAGE_NOACCESS;
        if (mbi.Protect & guard) return false;
        const uintptr_t start = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        const uintptr_t end = start + mbi.RegionSize;
        return addr + bytes <= end;
    }

    template <typename T>
    inline std::optional<T> read(uintptr_t addr) {
        static_assert(std::is_trivially_copyable_v<T>);
        if (!readable(addr, sizeof(T))) return std::nullopt;
        T out{};
        __try {
            std::memcpy(&out, reinterpret_cast<const void*>(addr), sizeof(T));
            return out;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return std::nullopt;
        }
    }

    template <typename T>
    inline bool write(uintptr_t addr, const T& value) {
        static_assert(std::is_trivially_copyable_v<T>);
        if (!readable(addr, sizeof(T))) return false;
        DWORD old = 0;
        void* p = reinterpret_cast<void*>(addr);
        if (!VirtualProtect(p, sizeof(T), PAGE_EXECUTE_READWRITE, &old)) return false;
        __try {
            std::memcpy(p, &value, sizeof(T));
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            VirtualProtect(p, sizeof(T), old, &old);
            return false;
        }
        VirtualProtect(p, sizeof(T), old, &old);
        return true;
    }

    inline std::optional<uintptr_t> readPtr(uintptr_t addr) {
        return read<uintptr_t>(addr);
    }

    // Roblox string: [data ptr or inline][len][cap]; len>=16 => data ptr.
    inline std::string readRobloxString(uintptr_t addr, size_t maxLen = 128) {
        if (addr < 0x10000) return {};
        auto lenOpt = read<size_t>(addr + 0x10);
        if (!lenOpt) return {};
        size_t len = *lenOpt;
        if (len == 0 || len > maxLen) return {};
        uintptr_t dataAddr = addr;
        if (len >= 16) {
            auto ptr = readPtr(addr);
            if (!ptr || *ptr < 0x10000) return {};
            dataAddr = *ptr;
        }
        if (!readable(dataAddr, len)) return {};
        std::string out;
        out.resize(len);
        __try {
            std::memcpy(out.data(), reinterpret_cast<const void*>(dataAddr), len);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return {};
        }
        // sanitize non-printable
        for (char& c : out) {
            if (static_cast<unsigned char>(c) < 32 || static_cast<unsigned char>(c) > 126) c = '?';
        }
        return out;
    }

    inline std::string readCString(uintptr_t addr, size_t maxLen = 128) {
        if (!readable(addr, 1)) return {};
        std::string out;
        out.reserve(32);
        for (size_t i = 0; i < maxLen; ++i) {
            auto c = read<char>(addr + i);
            if (!c || *c == '\0') break;
            unsigned char uc = static_cast<unsigned char>(*c);
            if (uc < 32 || uc > 126) break;
            out.push_back(*c);
        }
        return out;
    }
}
