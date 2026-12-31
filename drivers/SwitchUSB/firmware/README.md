# XUSB host controller firmware

The falcon firmware of the Tegra X1's USB host controller, loaded by `XusbHost.cpp` (`Controller::loadFirmware`) and
embedded by `../firmware.S`. The two Tegra X1 revisions need different images. T210B01's starts on a T210 and finds
devices, but on a v1 no isochronous transfer (USB audio) completed with it.

## tegra210_xusb_firmware

For the T210 ("Erista", `--config=icosa`).

- Source: <https://gitlab.com/kernel-firmware/linux-firmware>, path `nvidia/tegra210/xusb.bin`, version 50.29
- Git blob: `233c79e21978f6c308a229ae2475c5eabc2bb693`
- SHA-256: `941873a6a70993b5c40a608cedc4608c281458c11949092d4bce125b96a92025`
- Licence: `LICENCE.nvidia`, from the same repository

## tegra210b01_xusb_firmware

For the T210B01 ("Mariko").

- Source: <https://github.com/TheMuppets/proprietary_vendor_nvidia>, branch `lineage-19.1`, path
  `t210/firmware/xusb/tegra210b01_xusb_firmware`, version 51.06
- Git blob: `7fb94bbb9063303cdf797a6f73e8ccc5e548befe`
- SHA-256: `de36635ad5680fdcd483dde9fe10b9bdf54633325bdc17bc7ce011e0742be6d3`
- Licence: NVIDIA proprietary firmware, redistributed in binary form by NVIDIA's Tegra BSPs and the vendor tree above;
  no separate licence file accompanies it there.
