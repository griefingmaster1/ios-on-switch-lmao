// SPDX-License-Identifier: BSD-2-Clause-Patent
// SDMMC1's electrical settings for each SoC (hekate bdk/storage/sdmmc_driver.c: tap_values_t210, trim_values_t210,
// _sdmmc_autocal_config_offset, _sdmmc_pad_config_fallback, _sdmmc_config_sdmmc1, sdmmc_init). The pull-up and
// pull-down offsets are 7-bit two's complement.
#ifndef SWITCH_SD_PADS_H
#define SWITCH_SD_PADS_H

#include <stdint.h>

struct SwitchSdDrive {
    uint8_t pullUpOffset, pullDownOffset;  // AUTO_CAL_CONFIG 6:0 and 14:8
    uint16_t fallback;                     // SDMMC1_PAD_CFGPADCTRL 23:12 when calibration does not finish
};

// SD 6.00 DDR200 at 199.68 MHz, on cards that list it. OnRequest: only with `switch-sd-ddr200`.
enum class SwitchSdDdr200 : uint8_t {
    OnRequest,
    Default
};

struct SwitchSdPads {
    uint8_t tap, trim;
    SwitchSdDrive at1V8, at3V3;
    // The T210's comparator reference, pad slew and CLK pinmux (2x drive, input, pull-down); the T210B01 keeps what the
    // boot chain set.
    bool setsPins;
    uint8_t reference;
    uint32_t slew, clockPin;
    // The TRM's 100 ms (Linux sdhci-tegra.c tegra_sdhci_request); 0 where one calibration lasts.
    uint64_t recalibrateNs;
    // Clocks above hekate's 199.68 MHz: 207.36 MHz.
    bool over200MHz;
    SwitchSdDdr200 ddr200;
};

constexpr SwitchSdPads kSwitchSdPadsT210B01 = {
    11, 14, {6, 6, 0x808}, {6, 6, 0x808}, false, 0, 0, 0, 0, true, SwitchSdDdr200::Default,
};
constexpr SwitchSdPads kSwitchSdPadsT210 = {
    4,
    2,
    {0x7b, 0x7b, 0xb0f},
    {0, 0x7d, 0xc0c},
    true,
    7,
    0x50000000u,
    1u << 13 | 1u << 6 | 1u << 2,
    100000000ULL,
    false,
    SwitchSdDdr200::OnRequest,
};

constexpr bool switchSdDdr200Allowed(const SwitchSdPads &pads, bool requested, bool refused)
{
    return !refused && (requested || pads.ddr200 == SwitchSdDdr200::Default);
}

constexpr bool switchSdCalibrationDue(const SwitchSdPads &pads, uint64_t lastNs, uint64_t nowNs)
{
    return pads.recalibrateNs && nowNs - lastNs >= pads.recalibrateNs;
}

#endif
