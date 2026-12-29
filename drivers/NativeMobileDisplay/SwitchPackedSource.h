// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include "NativePlanes.h"
#include "../TegraGM20B/TegraGM20BLayout.h"
#include "../TegraVIC/SwitchNativeScanout.h"
#include "../TegraVIC/TegraVICRequest.h"

namespace switch_display {
// A packed RGB overlay as VIC reads it: its rows where the surface keeps them, or the GPU's blocks read in place
// (TegraVIC's blockLinearRgbIn). A surface's own description never says which, so every VIC job that reads a packed
// overlay gets its image here: blocks read as rows are bands across the whole plane.
inline const char *packedSourceImage(const native_planes::Layer &layer, const SwitchNativeScanout &source,
                                     TegraVICImage *image)
{
    const auto &surface = layer.surface;
    TegraVICSurfaceDesc desc = {};
    // By kind: '&BGA' holds plain BGRA here (native_planes::kindOf).
    desc.fourcc = layer.kind == native_planes::kKindRgba ? TEGRA_VIC_FOURCC('R', 'G', 'B', 'A')
                                                         : TEGRA_VIC_FOURCC('B', 'G', 'R', 'A');
    desc.width = surface.width;
    desc.height = surface.height;
    desc.planes = 1;
    desc.length = surface.descriptorBytes;
    desc.planeBytesPerRow[0] = surface.stride[0];
    desc.planeHeight[0] = surface.height;
    if (const char *why = tegra_vic_image_from(&desc, source.pitchOffset, image))
        return why;
    const auto &allocation = source.allocation;
    const uint64_t page = source.pitchOffset >> 12;
    if (!allocation.pages || page >= allocation.page_count)
        return nullptr;
    tgm_layout block = {};
    if (tegra_gm20b_surface_layout(allocation.pages[page] & ~0xfffULL, &block) != 1 &&
        (!page || tegra_gm20b_surface_layout(allocation.pages[0] & ~0xfffULL, &block) != 1))
        return nullptr;
    // switch_vic_tiled_layout refuses an offset too.
    if (source.pitchOffset)
        return "a tiled packed source at an offset";
    if (block.bpp != 4 || block.width < surface.width || block.height < surface.height || block.y_log2 > 5)
        return "packed source block layout";
    image->blockLinear = 1;
    image->blockHeightLog2 = block.y_log2;
    image->pitch[0] = block.row_bytes;
    image->rows[0] = block.rows;
    image->span[0] = block.bytes;
    return nullptr;
}
}  // namespace switch_display
