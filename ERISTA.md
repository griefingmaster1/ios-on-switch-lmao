# Erista (Switch v1, HAC-001, unpatched) port

Upstream targets one board: Aula (Switch OLED), SoC T210B01. The Erista Switch is a T210 on the Icosa board. Both
have the same CPU cores, the same GM20B GPU and 4 GiB of LPDDR4. The silicon, the power parts, the memory clock path
and the panel are different, and most drivers program B01 values or refuse anything that isn't one.

The port is Justin Theberge's [ios-on-switch-v1](https://github.com/justinthebergejr/ios-on-switch-v1), merged here onto
upstream `main` as of 9 December 2026. The hardware results below come from that repository, on the older base. The
merged tree reached the iOS 27 Home Screen on a v1 in December 2026, with touch and the GPU, memory at
hekate's 800 MHz. Wi-Fi works from a cold boot since 27 December.

## Approach

Pick the board at build time: `--config=icosa` sets `//bazel:board=icosa` and `SWITCH_BOARD_ICOSA`. It works the
same way the per-iOS-version tables do. The ADT, the DTB, the boot script and the per-board constants are already
fixed at build time, so a runtime switch would only put Aula code paths at risk. Each driver ported to Icosa also
checks HIDREV (`switch_board_soc_matches`) and refuses the wrong chip, so an Icosa build on an OLED (or the reverse)
stops before it writes a register. The DFLL and SwitchThermal already refuse anything that isn't a T210B01.

Bring-up order: get a lit console with everything risky held at hekate's settings first. Then turn subsystems on one
at a time, each behind its existing `switch-no-*` boot-arg until it is proven.

## What differs

| Area | Aula (today) | Icosa (needed) | Where |
|---|---|---|---|
| Boot gate | `t210b01=1`, `sku=3` | `t210b01=0`, `sku=0` | `boot/u-boot-script.txt` |
| Board identity | `nintendo,aula`, `nvidia,tegra210b01` | `nintendo,icosa`, `nvidia,tegra210` | `tools/package/native_oled_adt.py`, DTB |
| DRAM at handoff | 204 MHz, BPMP-FW does DVFS | hekate's Minerva trains and leaves 800 MHz; table at `MTCTABLE_BASE`; no BPMP-FW | `boot/loader/emc.c`, `drivers/TegraBPMP`, `drivers/SwitchPower/SwitchEMC*` |
| VDD_CPU | MAX77812 M4 (0x31/0x33) | MAX77621 on I2C5 0x1b | `drivers/TegraDFLL`, `SwitchThermal.cpp`, `SwitchClocks.h` |
| VDD_GPU | MAX77812 M1 | MAX77621 on I2C5 0x1c | `drivers/TegraGM20B/platform.c`, `gpu_power.c` |
| CPU DVFS | B01 CVB tables, A01 only | T210 CVB tables (L4T `tegra210_cpu_cvb_tables`), lower ceiling | `drivers/TegraDFLL` |
| GPU DVFS | B01 NA-PLL / voltage tables | T210 GPCPLL tables, 921 MHz ceiling | `drivers/TegraGM20B/gpu_clock.c` |
| Panel | Samsung AMS699VC01, DCS brightness | JDI / InnoLux / AUO 6.2" LCD (several IDs), PWM0 backlight, LCD AVDD rails | `drivers/NativeMobileDisplay/TegraDisplayPower.*`, `drivers/SwitchBrightness` |
| PCIe / USB pads | B01 UPHY, PLLE, prod values | T210 values (the PCIe code started from a verified Erista sequence) | `drivers/SwitchWLAN/TegraPCIe.cpp`, `drivers/SwitchUSB/Xusb*` |
| Security engine | SE1 + SE2 | SE1 only | `drivers/TegraSE` |
| Thermal limits, fan | B01 SOC_THERM, speedo | T210 limits, speedo and fuse layout | `drivers/SwitchPower/SwitchSocTherm*`, `SwitchThermal.cpp` |
| SC7 sleep | B01 warmboot | T210 warmboot (hekate's L4T path differs) | `drivers/SwitchSuspend` |
| Tuning | OLED tables | Icosa ALS window table (`SwitchALSMath.h`), LCD speaker EQ. Still the OLED's: the charge table, which lacks Nintendo's 512 mA limit for an Icosa cell under 3320 mV | `SwitchBrightness`, `SwitchBattery`, `SwitchAudio` |

Touch (STM FTM4, I2C3 0x49), Joy-Con, Bluetooth and the BCM4356 Wi-Fi chip are the same part on both. They need their
GPIO/pinmux checked against `tegra210-icosa.dts` and nothing else.

## The test console

From hekate's HW & Fuses Info and its switchroot boot log. Phase 4 needs the panel; the rest pins what the tables in
phases 6–8 must cover.

| What | Value |
|---|---|
| SoC | T210 (Erista) A02, SKU 0x83, Icosa / Odin retail |
| Speedo (CPU / GPU / SoC) | 2096 / 2093 / 1989; L4T: CPU speedo ID 3, CPU process 0, SoC process 1 |
| DRAM | DRAM ID 0, Samsung K4F6E304HB-MGCH, 4 GiB LPDDR4; L4T caps EMC at 1600 MHz |
| Panel | AUO A062TAN01, hekate `PANEL_AUO_A062TAN01` (0x0F30): PWM0 on LCD_BL_PWM (PV0), WLED enable PV1, reset PV2, AVDD PI0/PI1 |
| Touch | Nissha NFT-K12D, STM FTM4CD60D (chip id 0x3670, what SwitchTouch checks) |
| Regulators | MAX77620 (I2C5 0x3c), MAX77621 for VDD_CPU and VDD_GPU |

For the AUO panel, hekate (`bdk/display/di.c`) does this on init: sleep out (180 ms), unlock the extended commands
(`B9 FF 83 94`), then power control (`B1 48 11 71 09 32 14`). On deinit it applies `_di_dsi_panel_deinit_config_auo`,
then sleep in (50 ms). PLLD's T210 settings differ from the B01's (`clock_enable_plld`).

## Building for Icosa

```text
bazel build //:boot --config=icosa
```

`bazel/pinned/firmware/icosa-sku0.dtb` is entry 0 (ODIN rev 0) of switchroot's `nx-plat.dtimg`, extracted with
`bazel run //tools/package:dtimg -- extract <nx-plat.dtimg> 0 <out.dtb>`.

First boot args, in `switchroot/ios/bootargs.txt`:

```text
-v switch-no-gpu switch-no-sleep switch-no-wlan switch-no-bt switch-no-audio switch-no-nvdec switch-no-dfll
```

U-Boot prints each refusal on screen. `WRONG_BOARD` means U-Boot's `${t210b01}`/`${sku}` aren't `0`/`0`
(`tools/package/boot_script.py` `BOARDS`).

GPU rail gating at idle, the A57 and MSELECT tuning, compressed display surfaces and the DFLL's exit, which parks the
CPU on `pll_p_out4`, came after those runs. They are on by default and in daily use on the test console.
If a boot that used to work fails, try `switch-no-a57-tune`, `switch-no-gpu-compression`, `switch-no-tiled-cache` and
`switch-no-cde` before digging further. If part of an app stays black, `switch-no-planes` makes the GPU draw every layer.
If Safari crashes on iOS 27, `switch-no-jit-patch` stops the kernel from patching its JavaScript code. Until 30 December
the replacement code went into a kernel-only copy of its page, so YouTube ran zeros and crashed.

On 31 December every driver's pins, rails and tables were compared with switchroot's `tegra210-odin` device tree. The
differences now follow the board: the light sensor's window table, pull-ups on the battery gauge's and charger's
interrupt pins, the dock video rail (1.05 V) and its top drive level, and the touch panel's size. VBUS for a USB-C
accessory comes from the charger's boost alone, so `SwitchPD` keeps that on while the partner waits for power. The
headphone jack, touch, charging and auto-brightness work with them; the dock values are untested. The USB host controller
loads the T210's own falcon firmware since the same day. A USB-C headset still hung every app that played sound with it:
the falcon has one interrupter, and Apple's handler for that one never completes isochronous requests.
`SwitchXHCI::primaryInterrupt` now runs the completion pass after it, and the headset plays. The sound was broken up:
`usbaudiod` writes samples into slices of its ring it has already queued, and the DMA mapper had copied each slice when
it was queued. The buffers IOUSBHostFamily shares with a process are uncached now and are no longer copied, and
the headset plays cleanly on a v1. The thermal shutdown limits stay the OLED's, which are lower than the T210's.

chronod, the widget daemon, aborted once on nearly every start: QuartzCore gives up when backboardd's window server
doesn't answer within 5 s, and it took 1.8 to 11.5 s to come up. launchd restarts chronod at once. Holding
eight more daemons at background priority in those seconds was not enough: on 2 January chronod still aborted on both
starts, once within a second of the window server coming up, and holding fifteen more did not stop it either. On
iOS 27 `ui_scale_sites_24B119.h` now gives every process 20 s to reach the window server; not booted yet.

Notes (twice), Safari and the Photos wallpaper were killed in the background between 31 December and 1 January for
missing FrontBoard's 10 s scene update limit. Notes and Safari were laying out views for the app switcher's snapshots,
with Safari getting 6.4 s of CPU in its 10. iOS has scales for slower devices, and setting both to 3 did not help: Notes
and Spotify were killed at 10 s on 2 January, because FrontBoard ignores the scale for an app that is leaving the
foreground. `ui_scale_sites_24B119.h` now makes that limit 30 s, and `gpu/system_prefs/24B119.json` keeps only the launch
scale; not booted yet.

The kernel scans a third-party app's whole executable before its first start after a boot, and read one over 32 MB twice:
Geekbench 7, 103 MB, took 4.2 s to spawn. Pages with nothing to translate now skip the second pass, which halves the scan
on a host with the same result; not booted yet.
An app with nothing to translate was scanned again after every boot, because only translated apps reached `switch-aotd`.
Spotify took 2.1 to 3.0 s to spawn on 1 and 2 January and left no line from the daemon, which fits that case. The daemon
now keeps the cdhash of each such image in `/private/var/Switch/aot-cache/.native`, and the kernel maps it unread. The
list starts over with a new kernel or translator. Geekbench and HW Test are still scanned: their stubs don't fit in the
space their own files leave.

On iOS 27 a rail Joy-Con becomes a game controller when used and stops being one at the next touch. Brushing a stick while
touching the screen did that five times in ten minutes, starting gamecontrollerd each time. Within 1.5 s of a touch an
input now has to last 250 ms; not booted yet.

iOS shuts down at once when the battery driver reports the critical level, and one reading at 3300 mV or less reported it.
Geekbench 7 pulled the pack to 3286 mV at 59 % and the console went back to hekate. The level now follows the gauge's
averaged voltage, with 3100 mV as the floor for a single reading; not booted yet.

The PMIC also cuts the power by itself when the battery falls to 2.8 V (hekate sets that cutoff). On 1 January a v1 went
black playing video at 42%, and the next boot read `main battery low (MBLSD)` from NVERC. The cell sags about 0.12 ohm
times the load: 3138 mV at 51% under Geekbench. `SwitchPowerBudget.h` now caps the CPU by charge and by the gauge's
voltage alert; the same v1 then ran from 48% to 30% without a cut.

On 2 January that v1 played YouTube from 83% to 5% in 113 minutes at 1600 MHz memory, about 0.7% a minute, and iOS shut it
down when the average voltage reached 3300 mV. iPads warn at 10% and 5% (`+[UIStatusBar lowBatteryLevel]`, 20% is the
iPhone's), so the shutdown came at the same moment as the second warning. The average's limit is now 3200 mV and the
1224 MHz step starts at 20% instead of 30%. On 2 January the same v1 ran Geekbench 7 from 24% to 7% (192 single, 527
multi) and then video. iOS warned at 10% and 5% and shut down at 2%, 3284 mV, without a power cut.

On 2 January the same v1 panicked at 88% in a YouTube video, 517 s after boot, with the CPU at 1989 MHz and memory at 1996.8.
The saved record opens with `Unhandled implementation specific error`, an SError on CPU 0. Within 20 ms of it the display
panicked on CPU 2: a GPU present had waited 10 s and the GPU's own hang recovery had not ended it. The likely cause is a
frame waiting for a command buffer the app had not submitted; what raised the SError is not known. The GPU driver put no
limit on that wait, and an app may hold one for 10 minutes. The driver now drops such a frame after 7 s, keeps the
previous one on screen and logs what the frame was waiting for. A frame that waits on several producers at once is a GPU
job and cannot be dropped, so the driver gives the unsubmitted command buffer up after the same 7 s. The SError panic
now prints ESR and the A57's cache error registers, and the record keeps the first CPU to panic. None of this has booted
yet.

YouTube at 30 fps shows one or two frames 16 ms late every 6 s. The decoder keeps up. Core Animation's own timings put
drawing the screen at about 17.1 ms, 10 of them on the CPU before the GPU starts, and the frame still waits 16 ms for its
turn on the panel. A late frame costs about the same but starts being drawn one 16.7 ms period late, and a release log
does not say why. A late frame in steady 30 Hz video raises the CPU clock for a second, as one in a 60 Hz animation
already did.

An access point can drop the console while it sleeps, and the firmware raises no event for that at the wake. Wi-Fi stayed
"connected" with no traffic for two hours. The driver now asks the firmware for the access point after each wake and
reports the link lost when it is gone, so iOS joins again. The firmware can also come back hearing no network at all, so
the driver then takes the radio down and up. On 1 January a v1 whose joins had failed with status 3 found the network
after that restart and was back on it 2 s into the next wake.

switch-aotd saves an app's translated code so the next start can skip the work. It saved one app and gave up on the
others without saying why, then tried each again after every restart: 26 s of CPU and 196 MB in one boot. It now keeps a
list of the apps it cannot translate, which starts over when switch-aotd itself changes, and logs the reason once; not
booted yet.

iOS asks a service called AppleCredentialManager for a context before it answers any passcode question, and nothing
published one, so Photos, Passwords, ctkd and HW Test's crypto.local_authentication got "Authentication failure" in
place of "no passcode is set". `switch-acm` publishes one on iOS 27. It hands out contexts and refuses every command that
would check a credential. It is off by default because Apple's USB-C and USB host drivers look for the same service, and
may turn accessories away once they find it. On a v1, charging, USB-C headphones and Photos worked with it on 1
January. Passwords opens, but its Unlock button does nothing.
Passwords' Unlock fails on two of the refused commands (hardware log, 24B119): coreauthd's context pool query, without
which every new context evicts the one before, and the verify (0x03) of DeviceOwnerAuthentication.

Two GPU paths wait behind a boot arg. `switch-cde` lets window A scan the compositor's compressed frames; without it
every such frame is copied first. It panicked at the first frame on a v1 on 29 December: the converter's ring was mapped
read-only, and the GPU writes into it. The ring is writable now, and a conversion that fails turns the path off and
copies the frame. Neither fix has booted. `switch-gpu-vm-tlb` makes a GPU TLB invalidate drop one app's translations;
without it every app's go. It booted and is still off by default; the page faults first seen with it happen without it
too (next paragraph). `switch-no-cde` leaves the compositor's frames uncompressed, so window A can
scan them with no copy; Photos scrolls cleanly with it on a v1.

WebKit's GPU process takes page faults on YouTube, and each one loses the frames in flight: 10 faults in four minutes on
a v1 with `switch-gpu-vm-tlb` off, and 22 in two minutes of typing and Wikipedia another day. The three addresses seen
(`0x1010cf000`, `0x10867f000`, `0x101faf000`) are each 4 GiB plus the page under a 64 KiB boundary. Shaders are built
with no bounds checks, and Mesa adds their 32-bit buffer offsets to a 64-bit address without the sign
(`nir_lower_explicit_io.c`, `addr_to_global`), so a read just before a buffer lands there. A log of 29 December confirms
it: a fault at `0x10122f000` with a buffer at `0x1230000`, in a Core Animation pass. Core Animation ships with that
read, so AGX must tolerate it; every connection's address space now reads 0 across 4 to 8 GiB (`TGM_WRAP_WINDOW_VA`) and
the driver allocates around it. This has not booted, and it does not cover a buffer allocated above 8 GiB. If kills go
on, their lines name the buffer and the states used.

Turning a Home Screen page with widgets used to uncover a black box. iOS drew it: screen recordings show it, and
`switch-no-cde` did not remove it. The clients' fence observers gave up after 0.6 s, which outlasts the stock 0.5 s
server deadline but not the 2 s it has here, and a v1's log has them giving up in most turns. They now wait 2.1 s
(`ui_scale_sites_24B119.h`, slot 13), and the box is gone on a v1.

Safari opened minutes after boot was killed twice for missing iOS's 18 s launch limit. It had run for about 2 s; its
main thread was mostly asleep in the kernel, and the CPUs had idle time. Meanwhile `STExtractionService`, which unpacks
downloaded assets, wrote 1 GB to the card at the same I/O tier. The kernel now gives that service I/O tier 2, so an app's
requests go first (`switch/storage_yield.h`). Safari opens on a v1 with the change.

Typing in Safari still stalls on a v1, at any time after boot. On 29 December, 25 minutes after a HW Test run began, the
keyboard took 7.5 s to come up (UIKit's own threshold is 0.3 s), and the first keystrokes took about 1 s each. UIKit's
stall signposts count the main thread's instructions: 1.86 billion for the keyboard, about 0.5 billion for each of those
keystrokes, at 250 to 550 million a second. The cores hold 1784 MHz with no throttling, so the main thread waits for
much of that time. On what is not known. It is not shader compiles (Safari asked for no state the corpus lacks) nor a
missing A57 setting. Memory was short: iOS was ending idle daemons, and 1.4 GB was wired.
One suspect is the card. In all six HW Test reports from this console (U1 card) that ran `storage.mixed_ui`, one read
waited 1.7 to 4.2 s while the driver drained its full 32 MiB host cache, because the drain only made way for tier-0
reads. A waiting read of any tier now goes after 50 ms of it, and a batch stops when a tier-0 read arrives. On a v1 the
longest read fell to 268 ms, and Safari's keyboard now takes 1.1 to 3.5 s to come up. It still stalls.

A YouTube video in Safari could freeze the page on a v1: on 30 December WebKit's GPU process hung invalidating its VP9
session and iOS killed it, and the next session held its first frame for 41 s. NVDEC had decoded the frame. When a
session's first job completes before its Submit returns, `AVDEmitter.c` has to keep the completion, but it compared the
fence with 0, and a syncpoint past 2^31 (this console's was at 3741230959) reads as older. The frame never went out, nor
did any after it. A host test reproduces it, and the log fits it without showing that instant. The fix has not run on a
console yet.

The SD card runs UHS-I SDR104 at up to 199.68 MHz with the T210's pad values (`SwitchSdPads.h`). Until 27 December the
driver refused the T210 and the card stayed at U-Boot's 48 MHz, where HW Test read 20 MB/s and wrote 8. It has
since booted on a v1 at 199.68 MHz. A panic naming SwitchSD at boot, or I/O errors, means `switch-no-sd-uhs`.

On 2 January the same v1 crashed after waking from sleep, and macOS then refused to mount its Data volume. `fsck_apfs`
called a block of the extent-reference tree a bit flip (subtype 0xb where 0xf belongs), but the block also carries the
flags of an object-map node, so it is a whole block of another kind and a write was lost or overtaken. SwitchSD could do
that in two ways when power went: it wrote both sides of a barrier into the card's own cache without a flush between
them, and a write that bypasses the host cache could pass older cached writes. This Samsung card has such a cache; the
console's first card did not. Both are fixed, and `sd_power_loss_test` fails without either fix. The fix has not run on a
console, and the crash itself is not explained.

`switch-sd-ddr200` lets a card that lists DDR200 use it at the same 199.68 MHz clock. One v1
has run it since 30 December. Its logs show occasional reads that failed their CRC and were tried again. hekate's DDR200 tuning is written for the X1 but is compiled out of
its releases, so other consoles may differ. A card with no sampling window at boot goes back to SDR104, and so does one
whose transfers keep failing.

`switch_idle_board()` (`osfmk/arm64/cpu.c`) now names `nintendo,icosa`, so an idle core keeps its caches in WFI as on
the OLED. Untested on a T210.

Installing:

```text
bazel run //:image --config=icosa
bazel run //:image_to_card --config=icosa -- diskN --yes
```

`//:image_to_card` copies what `//:image` left in `out/sd`, `install-ios.bin` included, so run `//:image` again after
changing the installer. Hekate's partition manager writes a GPT, which the installer needs, only when the layout has
an Android partition: an Android-only layout works, and iOS goes into its `userdata`. On an Icosa the installer
ends in RCM if the card has no hekate to start, since a plain reboot of an unpatched console starts Horizon instead of hekate.

## Phases

Done: 1 to 3, the brightness of 4, 6, 8 and most of 9. On 30 November 2026 the test console booted iPadOS 17.7.11 to
the Home Screen with the first-boot arguments; by 3 December the GPU (768 MHz), the CPU on the DFLL (1785 MHz), audio,
Bluetooth, rotation and USB to a Mac work, booted with `-v switch-no-sleep switch-no-nvdec switch-no-wlan`. Wi-Fi
came up on two cold boots out of two on 27 December. Shut Down ends in hekate. Open: an occasional
freeze of the DFLL's closed loop (then `switch-no-dfll`), USB host mode and the audio squeal of phase 9. The
first boot and a reboot went through on 27 December with the fix for the unretired boot screen frames
(`completionLook`): backboardd held 143 MB where it had reached 7 GB. On 28 December a release kernel
overflowed a 16 KB kernel stack at 450 s (the thread is not known). XNU 12377 lends such a thread a page on SPTM devices
only, so ours now has 32 KB stacks (`vm_param.h`), booted since. One earlier second boot stopped before launchd
wrote its log, cause unknown. Rotation used to go within minutes, mostly on waking the screen: a client's rate change
that landed during a sample left the data-ready interrupt masked, and the watchdog took that for a dead sensor. Fixed in
SwitchMotion's `finishAsyncIdle`, booted since: the console rotates. In portrait the App Library's three columns
stood half a category to the left, sized as four; fixed in `ui_scale_sites_24B119.h` (slot 4), not booted yet. Home
Screen icons still slide about 8 px and jump back, cause unknown: HW Test read the gyroscope at 0.0017 rad/s, too
little for it to be the offset `SwitchMotionBias.h` learns. A turned video in a small window (1080p into 300x534) lost
every frame for its whole 10 s on 28 December: a swap's memory admission and the change into landscape replaced each
other's grant every frame. Fixed in `SwitchDisplayBandwidthDisplay.h`, not booted yet. Shift and 123 on the
keyboard stalled the app's main thread for 0.4 to 0.6 s. In a recording most of that was a split keyboard transition
the 10.2-inch iPad's layout class starts at every change; fixed in `ui_scale_sites_24B119.h` (TextInputUI
`supportsSplitStyle`). On a v1 a change went from about 450 ms to 180 ms, all of it the full layout iOS runs whenever
the keyplane's name changes. While charging, the battery passed 42 C with the fan at 51/256, and iOS throttled
itself for the rest of the session. A warm battery raises the fan (`SwitchThermalCurve.h`), but at 153/256 it still
reached 45 C on 31 December, off the charger too, and iOS spent most of the session throttled. The fan now reaches full
speed at 42 C of battery, not booted yet. NVDEC decoded every HW Test codec up to 4K in a debug build on 27 December, then
failed eight 1080p and MPEG-2 cases later that day in a release build (NVDEC errors 0x08, 0x1b and 0x28 after 11 to 44
good frames). The H.264 case passes with the CPU held at its boot clock (`switch-no-dfll`). NVDEC's queue takes 16 jobs
and AVD needs 17 input buffers to cycle, but its ring stopped at 16: a CPU ahead of NVDEC wrote the next picture over
one a queued job still read. Fixed in `NVDECRing.h`: the H.264 and MPEG-2 1080p cases pass on a v1 at full speed. Until 28 December SwitchThermal gave the
T210 the OLED's TMP451 offset, so the SoC read 12.5 C low, and the OLED's fan curve: the fan first turned at a real
56 C. It now has L4T's T210 offset and curve (`SwitchThermalCurve.h`, first turn at about 41 C), and the fan runs on a v1. Photos
showed a black box on the panel and in no screenshot: the GPU driver compressed app surfaces Core Animation detaches,
and windows B and C cannot read them. Such surfaces stay uncompressed now (`SwitchGpuSurfaceComp.h`), and on a v1 the
box is gone but the grid came out as bands across the panel: the overlay composite, used when memory admission refuses
an overlay, had VIC read the GPU's blocks as rows. It takes the layout from `SwitchPackedSource.h` now, not booted yet.
Earlier,
`switch-no-gpu-compression` removed the box on a v1, and the grid then tore as it scrolled. One way to a part-stale
overlay is fixed, not booted and not proven to be that tear: a job could release its writer promise with its last pixels
still in the GPU's L2 (`SwitchGpuJobVisibility.h`). The OLED's boot script and ADT come out
byte-identical.

1. **Build host.** A Mac with the pinned Xcode. Nothing below builds without it.
2. **Board flag.** `//bazel:board`, `--config=icosa`, `SWITCH_BOARD_ICOSA` for drivers and the loader, and
   `kits/SwitchBoard` (the HIDREV decode SwitchCAR now uses too).
3. **First boot, held settings.** Get the boot gate, ADT and DTB to the Icosa values. In the loader, skip the EMC
   raise on T210 (it already stops on `LOADER_EMC_NO_FIRMWARE`, but it shouldn't ring a BPMP that isn't there).
   SwitchPMIC: skip the BPMP EMC step. The boot report's MAX77812 read only gets a NACK on Icosa ("VDD_CPU
   unreadable") until phase 6 reads the MAX77621. The DFLL and the fixed PLL ladder already
   refuse a non-B01 chip, so the CPU stays at hekate's clock. Boot with `-v switch-no-gpu switch-no-sleep switch-no-wlan
   switch-no-bt switch-no-audio switch-no-nvdec switch-no-dfll`. The goal is the Home Screen on hekate's scanout.
4. **Panel and backlight.** Brightness is PWM0's duty (`drivers/SwitchBrightness/TegraPanelPwm.h`), which hekate
   leaves clocked and muxed. Lock and shutdown send display off and sleep in over the same DCS engine, and wake sends
   sleep out and display on; the panel keeps its registers in sleep mode. The cold init and
   deinit for SC7 are phase 10's. Still to do: `backlight-calibration-parameters` for the LCD's luminance
   (`SwitchBacklightMath.h` assumes 400 nits).
5. **USB, touch, buttons.** Use the T210 XUSB pad values. Charging comes before any long session.
6. **CPU DVFS.** On the DFLL, as L4T runs the T210: its `CPU_CVB_TABLE_ODN` rows (speedo ID 3, 825..1257 mV) over
   VDD_CPU's MAX77621 at 0x1B, which the DFLL writes through VOUT_DVS (0x01; the enable bit is VOUT's and never
   written). The DFLL node and regulator are `icosa-sku0.dtb`'s (`//drivers/TegraDFLL/test:icosa_dt_test`), the
   thermal floor and caps L4T's T210 ones (950 mV below 15 C, 1170 mV from 66 C, 1132 mV from 86 C). SwitchThermal
   checks the rail first (output on, CONTROL1 0xb0, a code inside the ODN range) and has no PLL ladder on the T210:
   `switch-no-dfll` keeps the CPU at hekate's clock. 1224 MHz held on the test console (landed 1198 MHz at 931 mV,
   SoC 21 C, 9 minutes); the cap is now 1785 MHz (1225 mV in the table), Horizon's boost clock. `switch-cpu-khz`
   raises it to 1887, 1989 or 2091 MHz (1225, 1227.5 and 1256.25 mV; 2091 is L4T's own top). 1887 MHz has run on a v1. SOC_THERM's die sensors take the T210 sampling (tsample 120, pdiv 8) in `SwitchSensors.cpp`. The first boot of
   the merged tree ran them with the T210B01's; none of them answered, and thermalmonitord's failed health check ended
   in a watchdog panic at 226 s.
7. **DRAM 1600 MHz.** hekate's L4T launch (`minerva_prep_boot_l4t`) trains every rate it keeps (204, 408, 800 MHz,
   1333 MHz up), leaves the EMC at 800 MHz and copies the trained table to 0xFFE80000 (`MTCTABLE_BASE`, kept from XNU
   by the loader). `drivers/TegraMinerva` runs hekate's own Minerva cell (`hekate/`, vendored from 8e1392d, its
   register bases mapped) on the CPU: boot-arg `switch-emc-khz=1600000` makes SwitchEMC's fixed-rate setup switch to
   that row first (refused unless the row is trained and VDD_CORE, hekate's 1125 mV, meets its `min_volt`), then run
   the cell's periodic training every 100 ms and its over-temperature refresh every second, as hekate's GUI does.
   Every cell entry runs with interrupts masked (erratum 832075: the cell's register loads are plain). It is opt-in
   until it has held for longer than an evening. A rate within 1% of a row names it. On 27 December `switch-emc-khz=1333000` crashed
   early in boot with a corrupted framebuffer, and 1600 MHz failed to boot once it switched. The cell writes its 22
   per-channel MRW, VREF and trimmer registers at 0x3000 and 0x4000 from the broadcast EMC base, and only 4 KiB of that
   was mapped. By iOS 27's downward layout of permanent I/O mappings, channel 1's values went to both channels and
   channel 0's to 0x7001A000. `TegraMinervaWindows.h` now maps the EMC and both channels as one window, and with it a
   v1 booted and ran at 1331.2 MHz the same evening. With `switch-emc-khz=1600000` it then booted and ran without trouble
   in a first session (28 December; the log reads `EMC 800000 -> 1600000 kHz`). `//drivers/TegraMinerva/test:all` runs the cell
   over a register file of those windows. For `ram_oc` hekate only copies the 1600 MHz row under a new rate
   and leaves the timings to L4T, so the driver skips that row and ends the table at 1600 MHz.
   `switch-emc-khz=` 1728000, 1862400, 1932800, 1996800, 2064000 or 2131200 adds one faster row of the driver's own
   (`TegraMinervaOverclock.h`): the 1600 MHz row with its minimum delays recounted, trained from 204 MHz with VDD_DDR
   (MAX77620 SD1) at 1125 to 1200 mV by rate, then 32 MiB written and read back. If a step fails, the log says why and the EMC ends at 1600 MHz. RL, WL and QUSE stay the 1600 MHz row's.
   1728, 1996.8 and 2131.2 MHz have run on a v1; the memory check cannot show that a rate is stable.
8. **GPU.** VDD_GPU is the MAX77621 at 0x1C (`drivers/TegraGM20B/rail_icosa.c`): MAX77620 GPIO6 high (its enable pin,
   as L4T's probe leaves it), hekate's HOS CONTROL1/2, voltage through VOUT_DVS, on and off with VOUT bit 7. L4T's
   `NA_FREQ_CVB_TABLE` row for speedo ID 3 (810..1150 mV, 921.6 MHz top; `icosa_gpu_table_test`), the GPU speedo
   converted as L4T does on a T210. First runs cap VDD_GPU at 968.75 mV, where the table rates 768 MHz at GPU speedo 2093; the B1 runs the fixed
   PLL (the NAPLL is C1-only). 614.4 MHz, 20% below that in frequency (`tgm_fixed_select_rate_khz`), held through HW
   Test on 1 December; since 3 December the v1 takes no margin and runs 768 MHz at that voltage. The first hardware
   runs (1 December 2026) stayed at 76.8 MHz: the OLED's picker took the 20% on the voltage, which no T210 row fits.
   At 76.8 MHz HW Test's heavy GPU tests ran into context-switch timeouts, and the recovery left a present waiting
   on a killed channel: three SwitchDisplay "not completed in 10000 ms" panics. Then drop `switch-no-gpu`.
   L4T runs this PLL noise-aware, which `NA_FREQ_CVB_TABLE` is for; without that mode its `FIXED_FREQ_CVB_TABLE` rates
   768 MHz at 1025 mV and 921.6 MHz at 1137.5 mV at the same speedo, against the row's 1150 mV maximum. Boot-arg
   `switch-gpu-khz=921600` (or `768000`) runs that rate at that voltage; a chip that would need more than 1150 mV, and
   any other value, keeps the default. By voltage squared times clock 921.6 MHz draws about 1.7 times the default's
   dynamic power. A v1 ran it on 28 December with the EMC at 2131 MHz and stopped twice, once going dark with no panic
   until POWER was pressed; which of the two did it is open. Battery tier 1 (60% and below) now ends the overclock; that
   PLL has no 768 MHz divider, so the GPU runs 460.8 MHz there. The boot log's `SwitchReset` lines say why the PMIC last
   turned off. The default stays 56 mV under the fixed table and has held on two consoles.
9. **Wi-Fi, Bluetooth, audio, video engines.** Bluetooth needed nothing. Audio: PLLA_MISC0 takes the T210 default
   (0x12000020), not the B01's lock-enable value. After each power-on of the APE partition the driver runs the T210's
   MBIST workaround (without it the AHUB's RAMs can come up corrupted, the likely cause of a loud squeal reported on
   27 December), and the speakers use L4T's v1 EQ and limiter in the codec. With both, a v1 played sound
   without the squeal, after idle too (28 December).
   Rotation: the v1's motion sensor is ST's LSM6DS3H, whose mount matrix is X = -y, Y = +x. Its
   gyroscope's offset can reach 10 dps, so `SwitchMotionBias.h` also learns it from a long flat rest. Wi-Fi
   (`drivers/SwitchWLAN/TegraPCIe.cpp`, BCM4356 on port 1, lane pcie-0): the
   T210's UPHY PLL calibration and DCO controls and root port tuning (ECTL, clamp threshold, PCA, ERPT) are nxk's; the
   rest was matched against switchroot Ubuntu's registers read on the test console with Wi-Fi up (2 December):
   MSELECT bit 24 off and 28 on, `AFI_PEX_CTRL` CLKREQ_EN off (0x19), the CLKREQ pad a tristated input, PH0 ("Wi-Fi
   RF Disable") driven low, port 0 given its clock and PERST# pulse and then disabled before enumeration, PCIEXCLK
   held while the AFI is programmed, and L4T's full root port setup, completion timeout included. Without MSELECT
   and CLKREQ_EN as Linux has them, the first configuration read of the endpoint never completed. It still didn't on
   most cold boots (3 December): the link trained, then the first read was retried for about 40 s and ended in an
   SError. The PMIC (all 96 registers), the lanes' IDDQ and PCA on port 1 were compared with Linux and ruled out. What was
   missing is L4T's `mbist_war`, which only the T210 gets: PCA on root port 0, held on while the links train, clears
   the RAM test mode a power-on can leave behind. The driver now does that, and asks the root port to report a chip that
   isn't ready (CRS) so it can wait 5 s and then stop Wi-Fi without a panic. Two cold boots out of two brought Wi-Fi up on
   27 December. If it fails, power.log says how, and `switch-no-wlan` skips Wi-Fi. `switch-wlan-dump` prints the PCIe-side
   registers just before that read and panics, for a diff against switchroot Linux. The PCIe bring-up
   also calibrates the UPHY PLL that USB's SuperSpeed lane runs on. NVDEC works.
10. **Sleep (SC7).** Off unless the `switch-sc7` boot-arg is there. The first try (28 December, EMC at 2131 MHz) went in
   and came straight back three times, blaming the right Joy-Con's rail line (PMC wake 6), which is no longer armed on a
   v1. That evening, with the EMC at its boot rate, it slept for 80 s, 514 s and 109 s and the kernel and drivers came
   back each time, but the screen stayed dark: two POWER presses ended SC7 and neither reached iOS, which went back to
   sleep 6 s later. The likely cause is that the wake code read the PMIC's IRQTOP before SwitchButtons, which looked for
   a press only if IRQTOP still showed one. It now always reads ONOFFIRQ, and a POWER wake with no press left in the PMIC
   is pressed for iOS. A v1 has since slept for 5 hours, lost about 8% of its battery and woken. Each wake logs how
   long the RTC says it slept, which wake lines were asserted on the way in, and whether BL31 refused (a pending
   interrupt). hekate loads the T210's firmware for it (`sc7entry.bin`, `sc7exit.bin`) and hands the entry firmware to
   BL31, whose SYSTEM_SUSPEND uses it when no BPMP firmware runs (`plat_psci_handlers.c`). On the way in the CPU moves
   the EMC to 204 MHz, the rate the warm boot restores (L4T does the same), and sleep is called off if the CAR does
   not show that rate. The awake rate comes back after I2C5 does. The panel gets hekate's cold init for its ID
   (`TegraDisplayLcd.h`), and the DFLL's outputs are off before BL31 opens its loop. The PCIe link's return and BL31's
   Security Engine save are unchecked on this board. Without `switch-no-sleep` and without `switch-sc7`, lock turns
   only the panel off, which has not run on a v1 either.

11. **Background apps and app starts.** XNU's freezer keeps suspended apps by writing their compressed memory to
   `/private/var/vm`. The device tree asks for compressor mode 2, which has no swap, so iOS closes them instead.
   `vm_compressor=32` picks the mode an iPad uses (iOS 27 only). The kernel makes the folder, and swap files skip the
   data protection class on our Data volume, which has no per-file keys. Untested on a console.
   `SwitchAppPrefetch` now records the first 6 s of an app's start and up to 48 MiB, keeps the app's own files first
   when it has to choose, and adds to an earlier record. Its replay now stops only when memory is short; before, it
   asked the resident set's policy, which refuses in everyday use. Over 1 and 2 January, Spotify opened in 0.9 to 1.6 s
   with its files in memory and 4.8 to 10.3 s without, one start with 1092 separate page-ins. iOS's own launch
   prefetcher discards what it records on the first start after a boot. The gain is not measured.

## Risk

Phases 6–8 write regulator voltages and clock tables. A wrong entry can damage the SoC or the DRAM. Each one lands
with a unit test that checks the table against its L4T source, and it runs on hardware first with a conservative cap.
