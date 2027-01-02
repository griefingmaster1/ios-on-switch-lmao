// SPDX-License-Identifier: BSD-2-Clause-Patent
// Publishes SwitchCredentialManager.cpp from the board thread. The command layouts are 24B119's, so iOS 17 has no
// service.
#include <IOKit/IOLib.h>
#include <IOKit/IOService.h>
#include <libkern/c++/OSMetaClass.h>
#include <libkern/c++/OSSymbol.h>
#include <pexpert/pexpert.h>

extern "C" {
OSReturn switch_kernel_classes(void (*initialize)());
void switch_credential_manager_static_init(void) __asm__("__GLOBAL__sub_I_SwitchCredentialManager.cpp");
IOService *switch_credential_manager_allocate(void);
int switch_credential_manager_start(void);
}

int switch_credential_manager_start(void)
{
#if XNU_12377_121_6
    unsigned wanted = 0;
    if (!PE_parse_boot_argn("switch-acm", &wanted, sizeof wanted) || !wanted)
        return 0;
    const OSSymbol *name = OSSymbol::withCString("AppleCredentialManager");
    const bool taken = !name || OSMetaClass::getMetaClassWithName(name);
    OSSafeReleaseNULL(name);
    if (taken || switch_kernel_classes(switch_credential_manager_static_init))
        return -1;
    IOService *provider = IOService::getResourceService();
    IOService *service = switch_credential_manager_allocate();
    const bool attached = provider && service && service->init() && service->attach(provider);
    const bool started = attached && service->start(provider);
    if (attached && !started)
        service->detach(provider);
    OSSafeReleaseNULL(service);
    if (!started)
        return -1;
    IOLog("SwitchCredentialManager: on, for LocalAuthentication\n");
#endif
    return 0;
}
