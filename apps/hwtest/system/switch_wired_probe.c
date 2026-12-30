#include "switch_wired_probe.h"

#include <inttypes.h>
#include <mach/mach.h>
#include <stdio.h>
#include <string.h>

/* xnu osfmk/mach/vm_statistics.h: not in the SDK, the same on xnu-10063 and xnu-12377. */
#define SWITCH_VM_KERN_SITE_TYPE   0x000000FFu
#define SWITCH_VM_KERN_SITE_KMOD   0x00000001u
#define SWITCH_VM_KERN_SITE_WIRED  0x00000100u
#define SWITCH_VM_KERN_MEMORY_ZONE 12u

static void name_site(const mach_memory_info_t *info, struct switch_wired_site *site)
{
    if (info->name[0]) {
        snprintf(site->name, sizeof(site->name), "%.*s", (int)sizeof(info->name), info->name);
    } else if ((info->flags & SWITCH_VM_KERN_SITE_TYPE) == SWITCH_VM_KERN_SITE_KMOD) {
        snprintf(site->name, sizeof(site->name), "kmod%" PRIu64, info->site);
    } else {
        snprintf(site->name, sizeof(site->name), "0x%" PRIx64, info->site);
    }
}

static void add_site(struct switch_wired_probe *out, const mach_memory_info_t *info)
{
    out->total_bytes += info->size;
    uint32_t at = out->count;
    while (at > 0 && out->sites[at - 1].bytes < info->size)
        --at;
    if (at == SWITCH_WIRED_PROBE_SITES)
        return;
    if (out->count < SWITCH_WIRED_PROBE_SITES)
        ++out->count;
    memmove(&out->sites[at + 1], &out->sites[at], (out->count - at - 1) * sizeof(out->sites[0]));
    out->sites[at].bytes = info->size;
    name_site(info, &out->sites[at]);
}

void switch_wired_probe(struct switch_wired_probe *out)
{
    memset(out, 0, sizeof(*out));
    mach_zone_name_array_t names = NULL;
    mach_zone_info_array_t zones = NULL;
    mach_memory_info_array_t infos = NULL;
    mach_msg_type_number_t name_count = 0, zone_count = 0, info_count = 0;
    const mach_port_t host = mach_host_self();
    out->error = mach_memory_info(host, &names, &name_count, &zones, &zone_count, &infos, &info_count);
    mach_port_deallocate(mach_task_self(), host);
    if (out->error != KERN_SUCCESS)
        return;
    for (mach_msg_type_number_t i = 0; i < info_count; ++i) {
        /* The zone map's own tag is left out of the kernel's wired sum, as named zone users count again in it. */
        const int zone_map = i == SWITCH_VM_KERN_MEMORY_ZONE;
        if (infos[i].size && ((infos[i].flags & SWITCH_VM_KERN_SITE_WIRED) || zone_map))
            add_site(out, &infos[i]);
    }
    vm_deallocate(mach_task_self(), (vm_address_t)names, name_count * sizeof(*names));
    vm_deallocate(mach_task_self(), (vm_address_t)zones, zone_count * sizeof(*zones));
    vm_deallocate(mach_task_self(), (vm_address_t)infos, info_count * sizeof(*infos));
}
