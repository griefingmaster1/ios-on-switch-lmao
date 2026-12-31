// SPDX-License-Identifier: BSD-2-Clause-Patent
// The top CPU rate boot-arg switch-cpu-khz=<kHz> picks on the Switch v1: L4T's CPU_CVB_TABLE_ODN row for that rate or
// the one below. 1887 MHz runs at 1785's 1225 mV, 1989 at 1227.5 and 2091 at 1256.25. Rows above 1785 MHz are
// overclocks, so none runs unless the argument names it.
#pragma once
#include <stdint.h>

constexpr uint32_t kSwitchCpuStockKhz = 1785000u;

constexpr uint32_t switchCpuTopKhz(uint32_t asked)
{
    constexpr uint32_t kOverclocks[] = {1887000u, 1989000u, 2091000u};
    uint32_t top = kSwitchCpuStockKhz;
    for (const uint32_t row : kOverclocks) {
        if (asked >= row)
            top = row;
    }
    return top;
}
