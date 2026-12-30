// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include <stdint.h>

enum class SwitchSdWaitMode : uint8_t {
    kHardwareOnly,
    kAnyPending,
    kTier0Read,
};

inline bool switchSdShouldWakePipeline(SwitchSdWaitMode mode, bool hasPendingWork, uint32_t tier0ReadGen,
                                       uint32_t seenTier0ReadGen)
{
    switch (mode) {
    case SwitchSdWaitMode::kHardwareOnly:
        return false;
    case SwitchSdWaitMode::kAnyPending:
        return hasPendingWork;
    case SwitchSdWaitMode::kTier0Read:
        return tier0ReadGen != seenTier0ReadGen;
    }
    return false;
}

constexpr uint64_t kSwitchSdFlushReadLimitNs = 50000000ULL;

inline bool switchSdHasFlushWork(bool hasSyncs, bool hasFuaPending, uint32_t queuedTier0Reads, unsigned chainsSinceSync,
                                 unsigned syncDeferChains)
{
    return (hasSyncs || hasFuaPending) && (queuedTier0Reads == 0u || chainsSinceSync >= syncDeferChains);
}

// The host cache's writeback is not in the request queue, so the pick's aging does not see it: these two rules are what
// keeps a drain of the whole cache (27 MiB, two seconds on a slow card) from holding every read below tier 0.
constexpr uint64_t kSwitchSdCacheFlushHoldNs = 50000000ULL;

// True when the queue goes before a cache writeback that is due. `heldNs` is the card time writeback has taken since
// the queue last had a chain.
inline bool switchSdCacheFlushYields(bool urgent, uint32_t queuedTier0Reads, uint32_t queuedLowerReads,
                                     unsigned chainsSinceFlush, unsigned deferChains, uint64_t heldNs)
{
    if (queuedTier0Reads != 0u)
        return !urgent || chainsSinceFlush < deferChains;
    return queuedLowerReads != 0u && heldNs >= kSwitchSdCacheFlushHoldNs;
}

// True when the rest of a writeback batch goes back to the cache unwritten.
inline bool switchSdCacheFlushBatchEnds(bool newTier0Read, uint64_t batchNs)
{
    return newTier0Read || batchNs >= kSwitchSdCacheFlushHoldNs;
}

inline bool switchSdAllowFlushReads(uint64_t nowNs, uint64_t flushBeganNs, uint64_t limitNs = kSwitchSdFlushReadLimitNs)
{
    return nowNs < flushBeganNs || nowNs - flushBeganNs < limitNs;
}
