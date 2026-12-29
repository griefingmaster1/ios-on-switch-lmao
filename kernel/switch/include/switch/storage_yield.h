// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef SWITCH_STORAGE_YIELD_H
#define SWITCH_STORAGE_YIELD_H

#include <stdbool.h>
#include <switch/str.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The service nsurlsessiond unpacks downloads with (assets, app updates). It asks for the default QoS, so its disk I/O
 * is tier 0, equal to that of the app being opened. Apple's NVMe serves both; one microSD queue does not, and an app
 * that misses FrontBoard's scene-create limit is killed. A lower I/O tier costs it nothing while the card is
 * otherwise idle.
 */
static inline bool switch_storage_yields_exec_path(const char *path)
{
    const char *base = switch_path_basename(path);
    return base != 0 && switch_streq(base, "STExtractionService");
}

#ifdef __cplusplus
}
#endif

#endif /* SWITCH_STORAGE_YIELD_H */
