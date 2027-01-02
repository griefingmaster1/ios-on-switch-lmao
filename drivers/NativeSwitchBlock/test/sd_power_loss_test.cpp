// SPDX-License-Identifier: BSD-2-Clause-Patent
// The host block cache over a card with a volatile write cache of its own, which keeps or loses each unflushed write as
// it likes when power goes. APFS is only whole after that if no write reaches the card before every write older than
// the barrier between them is in flash.
#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <deque>
#include <random>
#include <vector>

#include "../SwitchSdCacheHost.h"

bool switch_dma_alloc(switch_dma_buffer *out, size_t size, uint64_t, IOOptionBits)
{
    static uint64_t nextPa = 0x80000000ULL;
    out->va = static_cast<uint8_t *>(calloc(1, size));
    out->memory = reinterpret_cast<IOBufferMemoryDescriptor *>(out->va);
    out->pa = nextPa;
    out->size = size;
    nextPa += size;
    return out->va != nullptr;
}

void switch_dma_free(switch_dma_buffer *buffer)
{
    free(buffer->va);
    *buffer = {};
}

namespace {

constexpr uint64_t kBlocks = 64;
constexpr uint64_t kStepNs = 20000000ULL;

struct Write {
    uint64_t block;
    uint64_t seq;
};

class Model {
public:
    explicit Model(uint64_t seed, bool cardCache) : rng(seed), volatileCard(cardCache)
    {
        EXPECT_TRUE(host.init(
            16, true, SwitchSdFlushMode::kFlushCoalesced, ~0ULL,
            [](uint64_t, size_t) {
                return true;
            },
            0));
    }

    ~Model()
    {
        host.destroy();
    }

    void write(uint64_t block, bool bypass)
    {
        now += 1000;
        const uint64_t seq = ++lastSeq;
        latest[block] = seq;
        if (!bypass) {
            const auto stage = [&](uint32_t, uint8_t *buf, uint32_t len, bool) {
                memset(buf, 0, len);
                memcpy(buf, &seq, sizeof(seq));
                return true;
            };
            if (host.tryWriteAbsorb(block * 8, 8, now, false, nullptr, stage).result == SwitchSdCacheIoResult::kHit)
                return;
        }
        host.beginDirectWrite(block * 8, 8, now);
        direct.push_back({block, seq});
    }

    void barrier()
    {
        now += 1000;
        const SwitchSdCacheSyncArgs args = {true, true, false, false, false, !direct.empty(), cardDirty(), now};
        const SwitchSdCacheSyncOutcome sync = host.prepareSync(args);
        if (sync.action == SwitchSdSyncAction::kDrainSync) {
            for (int i = 0; i < 1000 && (host.hasAnyDirty() || !direct.empty()); ++i)
                work(false);
            EXPECT_TRUE(direct.empty());
            flushCard();
        }
        history.emplace_back(lastSeq, latest);
    }

    // One turn of NativeSwitchBlock::worker(): writeback when it is due, unless it yields to queued reads, else the
    // next write that bypasses the cache.
    void work(bool mayYield)
    {
        now += kStepNs;
        const bool yields = mayYield && rng() % 2 == 0;
        if (!yields && host.isFlushDue(now, false)) {
            writeback();
            return;
        }
        if (direct.empty() || host.needsDirectPreDrain())
            return;
        const Write w = direct.front();
        direct.pop_front();
        host.invalidateCleanRange(w.block * 8, 8);
        toCard(w);
        host.endDirectWrite(w.block * 8, 8, now);
    }

    void settle()
    {
        barrier();
        for (int i = 0; i < 1000; ++i)
            work(false);
        flushCard();
        EXPECT_EQ(flash, latest);
    }

    uint64_t violations = 0;
    std::mt19937_64 rng;

private:
    SwitchSdCacheHost host;
    const bool volatileCard;
    uint64_t now = 1000000000ULL;
    uint64_t lastSeq = 0;
    std::deque<Write> direct;
    std::vector<Write> unflushed;
    std::array<uint64_t, kBlocks> latest = {};  // the last write to each block
    std::array<uint64_t, kBlocks> flash = {};
    // For each barrier, the last write before it and what every block held then.
    std::deque<std::pair<uint64_t, std::array<uint64_t, kBlocks>>> history;

    bool cardDirty() const
    {
        return !unflushed.empty();
    }

    void toCard(const Write &w)
    {
        for (const auto &[before, want] : history) {
            if (w.seq <= before)
                break;
            for (uint64_t b = 0; b < kBlocks; ++b)
                violations += flash[b] < want[b] ? 1u : 0u;
        }
        unflushed.push_back(w);
        if (!volatileCard)
            flushCard();
    }

    void flushCard()
    {
        for (const Write &w : unflushed)
            flash[w.block] = w.seq;
        unflushed.clear();
    }

    void writeback()
    {
        const SwitchSdFlushDecision dec = host.evaluateFlush(now, false, cardDirty());
        if (!dec.flushCache) {
            if (dec.issueCardFlush)
                flushCard();
            if (dec.issueCardFlush || !host.hasAnyDirty())
                host.noteCardFlushedAndWake(true, now);
            return;
        }
        SwitchCacheFlushBatch batch = {};
        const uint32_t runs = host.extractFlushBatch(2048, 0, dec.urgent, &batch);
        for (uint32_t i = 0; i < runs; ++i) {
            const SwitchCacheFlushRun &run = batch.runs[i];
            for (uint32_t b = 0; b < run.blockCount; ++b) {
                Write w = {run.lba512 / 8 + b, 0};
                memcpy(&w.seq, host.slotVa(batch.slots[run.slotOffset + b]), sizeof(w.seq));
                toCard(w);
            }
            SwitchCacheFlushBatch sub = batch;
            sub.runs = &batch.runs[i];
            sub.runCount = 1;
            sub.slots = batch.slots + run.slotOffset;
            sub.slotCount = run.blockCount;
            if (host.completeFlushRun(sub, true, now).epochAdvanced) {
                flushCard();
                host.noteCardFlushedAndWake(true, now);
            }
        }
    }
};

void run(bool cardCache)
{
    for (uint64_t seed = 1; seed <= 300; ++seed) {
        Model model(seed, cardCache);
        for (int op = 0; op < 400; ++op) {
            const uint64_t dice = model.rng() % 100;
            if (dice < 45) {
                model.write(model.rng() % kBlocks, model.rng() % 6 == 0);
            } else if (dice < 65) {
                model.barrier();
            } else {
                model.work(true);
            }
        }
        ASSERT_EQ(model.violations, 0u) << "seed " << seed;
        model.settle();
        ASSERT_FALSE(testing::Test::HasFailure()) << "seed " << seed;
    }
}

TEST(SdPowerLoss, NoWriteOutlivesTheOlderSideOfABarrierInTheCardsCache)
{
    run(true);
}

TEST(SdPowerLoss, NoWritePassesTheOlderSideOfABarrierWithoutACardCache)
{
    run(false);
}

}  // namespace
