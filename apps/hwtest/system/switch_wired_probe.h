/* system.memory (switch_wired_probe.c): what the kernel's wired pages are allocated for, from mach_memory_info's
 * redacted form, which com.apple.private.memoryinfo admits without root or a daily limit. */
#ifndef SWITCH_WIRED_PROBE_H
#define SWITCH_WIRED_PROBE_H

#include <stdint.h>

#define SWITCH_WIRED_PROBE_SITES 24

struct switch_wired_site {
    uint64_t bytes;
    char name[81]; /* the tag's own name, kmod<load id>, or the unslid address of the kernel's allocation site */
};

struct switch_wired_probe {
    int32_t error; /* kern_return_t */
    uint32_t count;
    uint64_t total_bytes;                                     /* every site's, the ones past the table's end included */
    struct switch_wired_site sites[SWITCH_WIRED_PROBE_SITES]; /* largest first */
};

void switch_wired_probe(struct switch_wired_probe *out);

#endif
