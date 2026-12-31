// The XUSB host controller's falcon firmware (see firmware/README.md) embedded in the kernel image: T210 and T210B01
// each have their own. Assemble with -I <this directory>/firmware so .incbin finds it, as SwitchWLAN's firmware.S.
// Read-only data: XusbHost.cpp copies it into a DMA buffer the falcon loads from.
    .section __DATA_CONST,__const
    .p2align 8
    .globl _switch_xusb_firmware, _switch_xusb_firmware_end
#if SWITCH_BOARD_ICOSA
_switch_xusb_firmware: .incbin "tegra210_xusb_firmware"
#else
_switch_xusb_firmware: .incbin "tegra210b01_xusb_firmware"
#endif
_switch_xusb_firmware_end:
