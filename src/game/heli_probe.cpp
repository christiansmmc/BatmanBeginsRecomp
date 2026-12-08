// Test aid, called by the [[hook]]s in config/game.toml: with BB_DEV_HELI=1 the helicopter's two update functions
// (0x1718C0 and 0x171D70) log one line per frame, to compare its flight at 30 and 60 FPS. Without it they do nothing.
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdlib>

#include "core/log.h"
#include "cpu/x86_context.h"
#include "kernel/kernel.h"

namespace {

constexpr uint32_t kFrameLength = 0x30FF74;  // EXBaseApp::m_FrameLength
constexpr uint32_t kState = 0x3C8, kPath = 0x3CC, kSpeed = 0x3D4, kTurn = 0x3D8, kFrames = 0x3DC;

bool Enabled() {
    static const bool on = [] {
        const char* value = std::getenv("BB_DEV_HELI");
        return value && *value == '1';
    }();
    return on;
}

float F32(uint32_t address) { return std::bit_cast<float>(kernel::R32(address)); }

double Seconds() {
    static const auto start = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

void Log(const X86Context& ctx, int function) {
    const uint32_t self = ctx.esi, path = kernel::R32(self + kPath);
    LOGR("heli %d t=%.3f dt=%.4f self=%08X state=%u speed=%.4f turn=%.4f frames=%u pos=%.3f,%.3f,%.3f", function,
         Seconds(), F32(kFrameLength), self, kernel::R32(self + kState), F32(self + kSpeed), F32(self + kTurn),
         kernel::R32(self + kFrames), path ? F32(path + 0x08) : 0.0f, path ? F32(path + 0x0C) : 0.0f,
         path ? F32(path + 0x10) : 0.0f);
}

}  // namespace

// at 0x1718E6 in 0x1718C0, right after its path advance
void HeliProbeA(X86Context& ctx, uint8_t*) {
    if (Enabled()) Log(ctx, 1);
}

// at 0x171D9E in 0x171D70, right after its path advance
void HeliProbeB(X86Context& ctx, uint8_t*) {
    if (Enabled()) Log(ctx, 2);
}
