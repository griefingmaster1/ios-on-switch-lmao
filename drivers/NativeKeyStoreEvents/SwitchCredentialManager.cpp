// SPDX-License-Identifier: BSD-2-Clause-Patent
// AppleCredentialManager for iOS 27 without a SEP (ACMContexts.h). LocalAuthentication makes one of its contexts before
// it answers anything, "no passcode is set" included; Photos, Passwords, ctkd and SpringBoard ask at every use.
//
// Only with switch-acm: 24B119's IOAccessoryManager, IOUSBHostFamily and AppleMobileFileIntegrity look this service up as
// well (ACMKernelTransport's performCommandV3, which IOService answers unsupported here). Whether a USB-C accessory is
// still let in with the service present has not been tried on a console.
#include <IOKit/IOLib.h>
#include <IOKit/IOLocks.h>
#include <IOKit/IOService.h>
#include <IOKit/IOUserClient.h>
#include <sys/random.h>

#include "ACMContexts.h"

namespace {
constexpr size_t kContexts = 256;
acm::Contexts<kContexts> gContexts;
IOLock *gContextsLock;
}  // namespace

// NOLINTNEXTLINE(misc-use-internal-linkage): OSDefineMetaClassAndStructors needs external linkage (kalloc type view)
class AppleCredentialManagerUserClient final : public IOUserClient {
    // NOLINTNEXTLINE(misc-explicit-constructor): IOKit's structors macro declares the metaclass constructor
OSDeclareDefaultStructors(AppleCredentialManagerUserClient) public : IOReturn clientClose() override
    {
        terminate();
        return kIOReturnSuccess;
    }

    void stop(IOService *provider) override
    {
        IOLockLock(gContextsLock);
        gContexts.close(this);
        IOLockUnlock(gContextsLock);
        IOUserClient::stop(provider);
    }

    IOReturn externalMethod(uint32_t selector, IOExternalMethodArguments *args, IOExternalMethodDispatch *, OSObject *,
                            void *) override
    {
        if (isInactive())
            return kIOReturnNotAttached;
        if (selector != 0)
            return kIOReturnUnsupported;
        if (!args || args->scalarInputCount || args->scalarOutputCount || args->asyncWakePort != MACH_PORT_NULL ||
            !args->structureInput || args->structureInputDescriptor || args->structureOutputDescriptor) {
            return kIOReturnBadArgument;
        }
        uint8_t fresh[acm::kHandle];
        read_random(fresh, sizeof fresh);
        acm::Reply reply;
        IOLockLock(gContextsLock);
        const uint32_t rc =
            gContexts.perform(this, static_cast<const uint8_t *>(args->structureInput), args->structureInputSize, fresh,
                              args->structureOutput ? args->structureOutputSize : 0, &reply);
        IOLockUnlock(gContextsLock);
        if (rc == acm::kSuccess) {
            if (reply.size)
                __builtin_memcpy(args->structureOutput, reply.bytes, reply.size);
            args->structureOutputSize = static_cast<uint32_t>(reply.size);
        }
        return static_cast<IOReturn>(rc);
    }
};

OSDefineMetaClassAndStructors(AppleCredentialManagerUserClient, IOUserClient)

    // NOLINTNEXTLINE(misc-use-internal-linkage): OSDefineMetaClassAndStructors needs external linkage (kalloc type view)
    class AppleCredentialManager final : public IOService {
    // NOLINTNEXTLINE(misc-explicit-constructor): IOKit's structors macro declares the metaclass constructor
OSDeclareDefaultStructors(AppleCredentialManager) public : bool start(IOService *provider) override
    {
        if (!IOService::start(provider))
            return false;
        gContextsLock = IOLockAlloc();
        if (!gContextsLock) {
            IOService::stop(provider);
            return false;
        }
        registerService();
        return true;
    }

    IOReturn newUserClient(task_t task, void *security, UInt32 type, OSDictionary *properties,
                           IOUserClient **out) override
    {
        if (!out)
            return kIOReturnBadArgument;
        *out = nullptr;
        AppleCredentialManagerUserClient *client = new AppleCredentialManagerUserClient;
        if (!client)
            return kIOReturnNoMemory;
        if (!client->initWithTask(task, security, type, properties) || !client->attach(this)) {
            client->release();
            return kIOReturnError;
        }
        if (!client->start(this)) {
            client->detach(this);
            client->release();
            return kIOReturnError;
        }
        *out = client;
        return kIOReturnSuccess;
    }
};

OSDefineMetaClassAndStructors(AppleCredentialManager, IOService)

    extern "C" IOService *switch_credential_manager_allocate(void)
{
    return new AppleCredentialManager;
}
