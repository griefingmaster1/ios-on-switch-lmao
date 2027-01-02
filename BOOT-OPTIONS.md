# Boot options on the Switch v1

Options go in `switchroot/ios/bootargs.txt` on the SD card's normal (FAT32) partition. The file is plain text with the
options separated by spaces. Create it if it isn't there. Updates and reinstalls leave it alone.

`Tested` means it ran on the one v1 used for testing (iOS 27, December 2026). Your console may behave differently.

## Start with these

```text
switch-sc7 switch-home-columns=4 switch-no-cde
```

Once iOS runs well, add one option at a time and use the console for a while before adding the next. If iOS stops
starting, put the card in a computer and remove the last one you added.

## Speed

**These change clock speeds and voltages, so use them at your own risk.** An overclock that is too high can crash the
console, switch it off, damage files on the card or damage the hardware.

| Option | What it does | Status |
|---|---|---|
| `switch-emc-khz=1333000` | Memory at 1331 MHz. Without the option it stays at 800 MHz. | Tested, stable |
| `switch-emc-khz=1600000` | Memory at 1600 MHz, the v1's normal top speed | Tested, stable. The biggest improvement of all the options. |
| `switch-emc-khz=1728000` | Memory overclock | Started once, no long test |
| `switch-emc-khz=1862400` or `1932800` | Memory overclock | Untested |
| `switch-emc-khz=1996800` | Memory overclock | Tested, in daily use. One crash during video, cause not proven; see ERISTA.md. |
| `switch-emc-khz=2064000` | Memory overclock | Untested |
| `switch-emc-khz=2131200` | Memory overclock, the highest available | Tested for over 30 minutes at a time. The console switched off when the GPU was overclocked too. |
| `switch-cpu-khz=1887000` | CPU top speed. Without the option it is 1785 MHz. | Tested, no crashes so far |
| `switch-cpu-khz=1989000` | CPU top speed, at a slightly higher voltage | Tested, in daily use. Geekbench 7 finished plugged in and on battery. The power cut out three times on battery at about 45%, with memory at 1996800, so the CPU now slows to 1581 MHz at 60% and below and to 1224 MHz at 20% and below. With the second step at 30%, the console played video from 83% to 5% without a cut and iOS shut it down. |
| `switch-cpu-khz=2091000` | CPU top speed, at a higher voltage again | Untested |
| `switch-gpu-khz=921600` | GPU at 921 MHz. Without the option it is 768 MHz. | **Don't use day to day.** The console switched itself off, with memory at 2131 MHz. [V1-TESTS.md](V1-TESTS.md) has a safer way to try it. At 60% battery and below it drops to 461 MHz. |
| `switch-sd-ddr200` | DDR200 mode, on cards that support it | Tested with one Samsung 128 GB card. Back up the card first. |
| `switch-rdonly-ra-kb=128` | Reads further ahead on the SD card. 64 without the option, 128 at most. | Tested |

## Everyday use

| Option | What it does | Status |
|---|---|---|
| `switch-sc7` | Deep sleep when the screen locks | Tested. About 8% of the battery in 5 hours. |
| `switch-home-columns=4` | A 4x6 Home Screen instead of 3x5. iOS 27 only. | Tested |
| `switch-ui-scale=1`, `1.25` or `1.6` | Size of everything on screen. `1.25` is the default. | Only `1.25` is tested |

## Turning things off to find a problem

| Option | What it turns off | Status |
|---|---|---|
| `switch-no-cde` | Compressed frames from the compositor. Photos scrolls cleanly with it. | Tested, recommended |
| `switch-no-planes` | Drawing layers with the display hardware. Try it if part of an app is black. | Tested |
| `switch-no-gpu-compression` | All GPU compression | Tested. Photos tore while scrolling. |
| `switch-no-tiled-cache` | A GPU cache setup | Untested |
| `switch-no-gpu` | The GPU. Very slow. | Tested on iOS 17 only |
| `switch-no-sleep` | Turning the screen off on lock, and deep sleep. Overrides `switch-sc7`. | Tested |
| `switch-no-audio` | Speakers and headphone jack | Tested |
| `switch-no-wlan` | Wi-Fi | Tested on iOS 17 only |
| `switch-no-bt` | Bluetooth, wireless Joy-Cons and all sound | Tested on iOS 17 only |
| `switch-no-nvdec` | Hardware video | Tested |
| `switch-no-dfll` | The CPU's variable speed | Tested. Everything is very slow. |
| `switch-no-a57-tune` | CPU and memory bus tuning | Untested |
| `switch-no-sd-uhs` | The SD card's fast modes | Untested |
| `switch-no-sd-ddr200` | DDR200. Overrides `switch-sd-ddr200`. | Untested |
| `switch-no-jit-patch` | The kernel's fixes for Safari's JavaScript. Pages get slower or crash. | Only for finding a Safari bug |
| `switch-no-tweaks` | Tweaks installed with Sileo | Untested |
| `switch-no-location-fix` | This project's changes to location services | Untested |
| `switch-no-appleid-fix` | This project's changes to Apple Account services | Untested |
| `switch-halt-off` | Returning to hekate on Shut Down. The console switches off instead. | Untested |

## Experimental

| Option | What it does | Status |
|---|---|---|
| `switch-cde` | Shows compressed frames directly | **Don't use.** It crashed at startup. A later fix is untested. |
| `switch-gpu-vm-tlb` | Clears less of the GPU's address cache at a time | Starts, no clear benefit |
| `vm_compressor=32` | iOS 27: saves background apps and Safari tabs to the SD card instead of closing them, as an iPad does. Uses up to 640 MB of space and writes up to 2 GB a day. | Untested. Remove it to go back. |
| `switch-acm` | iOS 27: lets Photos, Passwords and apps learn that no passcode is set. May affect other USB-C accessories. | Tested once. Charging, USB-C headphones and Photos worked. Unlock in Passwords did nothing. |

## For developers

None of these has been tested on a v1.

| Option | What it does |
|---|---|
| `switch-sd-cache-mb=` | Size of the SD card cache. Default 32, `0` turns it off. |
| `switch-sd-zcache-mb=` | Size of the compressed SD card cache. Default 8. |
| `switch-sd-wb=0` | Writes go to the card at once instead of through the cache |
| `switch-sd-strict-flush` | Every flush request reaches the card |
| `switch-no-sd-cache` | Leaves the card's own cache off |
| `switch-no-block-express` | Turns off the short path for block reads |
| `switch-no-dma-clean` | Turns off skipping cache maintenance on clean pages |
| `switch-no-app-prefetch` | Turns off reading an app's files ahead when it opens |
| `switch-no-native-decmpfs` | Leaves decompressing system files to Apple's code |
| `switch-strict-fullfsync` | Every full sync reaches the card |
| `switch-fsync-barrier=0` | Uses the cheaper barrier for background apps only |
| `switch-no-fsync-coalesce` | Turns off merging of syncs |
| `switch-ephemeral-tmp` | Keeps temporary files in memory. `switch-no-ephemeral-tmp` overrides it. |
| `switch-ephemeral-tmp-mb=` | Size of that memory, 4 to 64. Default 32. |
| `switch-sd-verify` | Checks system files against their hashes as they are read |
| `switch-no-dsc-l2block` | Turns off mapping Apple's shared libraries in 2 MB blocks |
| `switch-dsc-l2block-cap-mb=` | Most memory those blocks may use |
| `switch-migration-console` | Shows progress as text while iOS sets itself up |
| `switch-wlan-dump` | Prints the Wi-Fi link's registers, then crashes on purpose |

`switch-no-sd-208` does nothing on a v1, whose card never runs that fast.

These work only in debug builds: `-v` (text while starting), `switch-early-panic=`, `switch-no-nvn-golden=`,
`switch-display-qualification`, `switch-wlan-backend=` and `switch-bt-dump-rom`.

[boot/README.md](boot/README.md#bootargstxt) lists the errors a bad `bootargs.txt` shows on screen.
