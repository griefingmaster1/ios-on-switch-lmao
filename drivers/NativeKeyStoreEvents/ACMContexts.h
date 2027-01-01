// SPDX-License-Identifier: BSD-2-Clause-Patent
// AppleCredentialManager's contexts without a SEP, as 24B119's libACM asks for them (LibCall_ACMContextCreate
// 0x194f1bc24, _ACMContextCreateWithExternalForm 0x194f1bdf4, _ACMContextDelete 0x194f0af18, ACMContextGetExternalForm
// 0x194f0839c). IOConnectCallStructMethod selector 0 takes an 8-byte header, "DRCS", command, 0, argument, version 2,
// then the command's payload. A context holds no credential and every command that would judge one is refused, so a
// caller learns that nobody was authenticated.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace acm {

constexpr uint32_t kSuccess = 0, kBadArgument = 0xe00002c2, kUnsupported = 0xe00002c7, kNoSpace = 0xe00002db,
                   kNoResources = 0xe00002be, kNotFound = 0xe00002f0;

constexpr uint32_t kMagic = 0x53435244;
constexpr uint8_t kVersion = 2;
constexpr size_t kHeader = 8, kHandle = 16, kMaxReply = 21;

enum Command : uint8_t {
    kCreate = 0x01,
    kDelete = 0x02,
    kLookup = 0x12,
    kExternalForm = 0x13,
    kCreateTracked = 0x24,
    kLookupTracked = 0x25,
    kCreateTrackedFlagged = 0x34,
};

// The lowest level libACM logs at, which each create and lookup hands it: 70 is its errors, 10 every call.
constexpr uint8_t kLogErrors = 70;

struct Reply {
    uint8_t bytes[kMaxReply] = {};
    size_t size = 0;

    void put(const void *from, size_t n)
    {
        const uint8_t *const source = static_cast<const uint8_t *>(from);
        for (size_t i = 0; i < n; ++i)
            bytes[size++] = source[i];
    }
};

inline bool sameHandle(const uint8_t *a, const uint8_t *b)
{
    uint8_t difference = 0;
    for (size_t i = 0; i < kHandle; ++i)
        difference |= static_cast<uint8_t>(a[i] ^ b[i]);
    return difference == 0;
}

// The caller serializes every call. An owner is the connection that made the context; the handle works from any
// connection, which is how a context passes from coreauthd to its clients.
template <size_t Capacity> class Contexts {
public:
    // `fresh` is a random handle for a create.
    uint32_t perform(const void *owner, const uint8_t *in, size_t inSize, const uint8_t fresh[kHandle], size_t capacity,
                     Reply *reply)
    {
        uint32_t magic = 0;
        if (!owner || !in || inSize < kHeader)
            return kBadArgument;
        __builtin_memcpy(&magic, in, sizeof magic);
        if (magic != kMagic || in[7] != kVersion)
            return kBadArgument;
        const uint8_t *const payload = in + kHeader;
        const size_t payloadSize = inSize - kHeader;
        switch (in[4]) {
        case kCreate:
            return create(owner, payloadSize, fresh, capacity, false, reply);
        case kCreateTracked:
        case kCreateTrackedFlagged:
            return create(owner, payloadSize, fresh, capacity, true, reply);
        case kLookup:
            return lookup(payload, payloadSize, capacity, false, reply);
        case kLookupTracked:
            return lookup(payload, payloadSize, capacity, true, reply);
        case kExternalForm:
            return payloadSize != kHandle ? kBadArgument : find(payload) ? kSuccess : kNotFound;
        case kDelete: {
            if (payloadSize != kHandle)
                return kBadArgument;
            Context *const context = find(payload);
            if (!context)
                return kNotFound;
            *context = {};
            return kSuccess;
        }
        default:
            return kUnsupported;
        }
    }

    void close(const void *owner)
    {
        for (Context &context : contexts_) {
            if (owner && context.owner == owner)
                context = {};
        }
    }

private:
    struct Context {
        const void *owner = nullptr;
        uint32_t tracking = 0;
        uint8_t handle[kHandle] = {};
    };

    Context *find(const uint8_t *handle)
    {
        for (Context &context : contexts_) {
            if (context.owner && sameHandle(context.handle, handle))
                return &context;
        }
        return nullptr;
    }

    uint32_t create(const void *owner, size_t payloadSize, const uint8_t fresh[kHandle], size_t capacity, bool tracked,
                    Reply *reply)
    {
        if (payloadSize)
            return kBadArgument;
        if (capacity < kHandle + 1 + (tracked ? sizeof(uint32_t) : 0))
            return kNoSpace;
        for (Context &context : contexts_) {
            if (context.owner)
                continue;
            context.owner = owner;
            context.tracking = ++lastTracking_;
            __builtin_memcpy(context.handle, fresh, kHandle);
            reply->put(context.handle, kHandle);
            reply->put(&kLogErrors, 1);
            if (tracked)
                reply->put(&context.tracking, sizeof context.tracking);
            return kSuccess;
        }
        return kNoResources;
    }

    uint32_t lookup(const uint8_t *payload, size_t payloadSize, size_t capacity, bool tracked, Reply *reply)
    {
        if (payloadSize != kHandle)
            return kBadArgument;
        if (capacity < sizeof(uint32_t) + 1 + (tracked ? sizeof(uint32_t) : 0))
            return kNoSpace;
        const Context *const context = find(payload);
        const uint32_t exists = context ? 1 : 0;
        const uint32_t tracking = context ? context->tracking : 0;
        reply->put(&exists, sizeof exists);
        reply->put(&kLogErrors, 1);
        if (tracked)
            reply->put(&tracking, sizeof tracking);
        return kSuccess;
    }

    Context contexts_[Capacity];
    uint32_t lastTracking_ = 0;
};

}  // namespace acm
