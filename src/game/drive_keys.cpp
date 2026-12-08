// The Tumbler's pedals on the keyboard, called by the [[hook]]s in config/game.toml. The game reads the accelerator and the
// brake as two buttons, each with an analog amount, only in the Tumbler's driving code: so the forward and back keys work
// them there and nowhere else, and the hero on foot gets the same report as before. docs/TECHNICAL.md, "Keyboard driving".
#include <bit>
#include <cstdint>
#include <cstdlib>

#include "common/keyboard_pad.h"
#include "core/log.h"
#include "cpu/x86_context.h"
#include "kernel/kernel.h"

namespace {

constexpr uint32_t kPhysics = 0x4F4;  // the Tumbler handler's physics; the accelerator amount at +0x18C, the brake's at +0x190
constexpr uint32_t kAccelerateAmount = 0x18C;
constexpr float kFullPedal = 1.0f;

// the button's answer, in al, before the game keeps it
void PressButton(X86Context& ctx, bool pressed) {
    if (pressed) ctx.eax = (ctx.eax & ~0xFFu) | 1u;
}

// BB_DEV_DRIVE=1 logs, every 30 frames of driving, what the Tumbler got: the pedals and the accelerator amount it kept
// the frame before. For measuring; off, it costs one test.
void Probe(uint32_t handler) {
    static const bool on = std::getenv("BB_DEV_DRIVE") != nullptr;
    static uint32_t frames = 0;
    if (!on || ++frames % 30) return;
    const Pedals pedals = WindowPedals();
    const uint32_t physics = kernel::R32(handler + kPhysics);
    LOGR("drive keys accelerate %d brake %d amount %.2f", pedals.accelerate, pedals.brake,
         std::bit_cast<float>(kernel::R32(physics + kAccelerateAmount)));
}

}  // namespace

// before 0x1682D3 in the Tumbler's driving code (XItemHandler_Batmobile::DoDriving in the GameCube's names), al holding
// whether the accelerate button (0x400000) is down; it goes to [esi+0x490]
void TumblerAccelerateButton(X86Context& ctx, uint8_t*) {
    Probe(ctx.esi);
    PressButton(ctx, WindowPedals().accelerate);
}

// before 0x1682FD, the same for the brake button (0x100000), kept at [esi+0x491]
void TumblerBrakeButton(X86Context& ctx, uint8_t*) { PressButton(ctx, WindowPedals().brake); }

// before 0x168500, reached only with the accelerate button down: xmm0 holds how far the trigger is pressed, which the
// game clamps to 0..1 and keeps as the accelerator
void TumblerAccelerateAmount(X86Context& ctx, uint8_t*) {
    if (WindowPedals().accelerate) ctx.xmm[0].f[0] = kFullPedal;
}

// before 0x168591, the same for the brake
void TumblerBrakeAmount(X86Context& ctx, uint8_t*) {
    if (WindowPedals().brake) ctx.xmm[0].f[0] = kFullPedal;
}
