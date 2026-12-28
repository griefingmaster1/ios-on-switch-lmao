// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2018 naehrwert
// Copyright (c) 2018-2025 CTCaer
// The Switch v1's half of TegraDisplayPower.cpp: its LCD's supply and backlight pins and the panel's LP init, hekate's
// (bdk/display/di.c display_init, display_backlight_pwm_init and _display_panel_and_hw_end, tables in di.inl) for every
// panel it knows but the OLED. Packets are data here, sent by the caller's DSI writer, so the host test reads them.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace tegra_display_lcd {

// hekate di.h PANEL_*, decoded.
constexpr uint32_t kPanelJdi = 0x10, kPanelInnolux62 = 0x0F20, kPanelAuo62 = 0x0F30;

// APB_MISC pinmux registers (bytes).
constexpr uint32_t kPinmuxNfcEn = 0x3000 + 0x1D0, kPinmuxNfcInt = 0x3000 + 0x1D4;
constexpr uint32_t kPinmuxBacklightPwm = 0x3000 + 0x1FC, kPinmuxBacklightEnable = 0x3000 + 0x200;
constexpr uint32_t kLcdPads[] = {kPinmuxNfcEn, kPinmuxNfcInt, kPinmuxBacklightPwm, kPinmuxBacklightEnable};
constexpr uint32_t kPullDown = 1u << 2, kTristate = 1u << 4, kFunctionPwm0 = 1;

// One LP packet: its words, then the panel's settle time.
struct Packet {
    const uint32_t *words;
    unsigned count;
    unsigned ms;
};

struct Init {
    const Packet *packets;
    size_t count;
};

constexpr uint32_t kSleepOut[] = {0x1105}, kSleepIn[] = {0x1005};
constexpr uint32_t kUnlock[] = {0x439, 0x9483FFB9}, kLock[] = {0x439, 0x000000B9};
constexpr uint32_t kAuoPower[] = {0x739, 0x711148B1, 0x143209}, kInnoluxPower[] = {0x739, 0x751548B1, 0x143209};
constexpr uint32_t kJdiBank0[] = {0xBD15}, kJdiBank1[] = {0x01BD15}, kJdiBank2[] = {0x02BD15}, kJdiD9[] = {0x06D915};
constexpr uint32_t kJdiGate0[] = {0x1939, 0xAAAAAAD8, 0xAAAAAAEB, 0xAAEBAAAA, 0xAAAAAAAA, 0xAAAAAAEB, 0xAAEBAAAA, 0xAA};
constexpr uint32_t kJdiGate1[] = {0x2739,     0xFFFFFFD8, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
                                  0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFF};
constexpr uint32_t kJdiGate2[] = {0xF39, 0xFFFFFFD8, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFF};

template <unsigned N> constexpr Packet packet(const uint32_t (&words)[N], unsigned ms = 0)
{
    return {words, N, ms};
}

// Each ends asleep, as TegraPanel's power-off leaves the panel, so its power-on wakes it.
constexpr Packet kAuoInit[] = {packet(kSleepOut, 180), packet(kUnlock, 5), packet(kAuoPower, 5), packet(kSleepIn, 50)};
constexpr Packet kInnoluxInit[] = {packet(kSleepOut, 180), packet(kUnlock, 5), packet(kInnoluxPower, 5),
                                   packet(kSleepIn, 50)};
constexpr Packet kJdiInit[] = {packet(kUnlock),   packet(kJdiBank0), packet(kJdiGate0),      packet(kJdiBank1),
                               packet(kJdiGate1), packet(kJdiBank2), packet(kJdiGate2),      packet(kJdiBank0),
                               packet(kJdiD9),    packet(kLock),     packet(kSleepOut, 180), packet(kSleepIn, 50)};
constexpr Packet kOtherInit[] = {packet(kSleepOut, 120), packet(kSleepIn, 50)};

// hekate's own default runs a panel it does not know (a spare part) with a plain sleep out.
constexpr Init init(uint32_t panel)
{
    switch (panel) {
    case kPanelAuo62:
        return {kAuoInit, sizeof(kAuoInit) / sizeof(kAuoInit[0])};
    case kPanelInnolux62:
        return {kInnoluxInit, sizeof(kInnoluxInit) / sizeof(kInnoluxInit[0])};
    case kPanelJdi:
        return {kJdiInit, sizeof(kJdiInit) / sizeof(kJdiInit[0])};
    default:
        return {kOtherInit, sizeof(kOtherInit) / sizeof(kOtherInit[0])};
    }
}

}  // namespace tegra_display_lcd
