<!-- rumdl-disable MD033 MD041 -->
<a id="readme-top"></a>

<div align="center">
  <a href="https://github.com/griefingmaster1/ios-on-switch-lmao">
    <img src=".github/logo.svg" alt="ios-on-switch-lmao logo" width="96" height="96">
  </a>

  <h3 align="center">ios-on-switch-lmao for the Switch v1</h3>

  <p align="center">
    iPadOS running natively on the original Nintendo Switch (v1).
    <br />
    <strong>This is not the OLED version.</strong> Have an OLED? Use
    <a href="https://github.com/brunostjohn/ios-on-switch-lmao">brunostjohn's project</a>.
    <br />
    <br />
    <a href="V1-GUIDE.md">Install and update guide</a>
    &middot;
    <a href="#switch-v1-status">What works</a>
    &middot;
    <a href="BOOT-OPTIONS.md">Boot options</a>
  </p>
</div>

<details>
  <summary>Table of Contents</summary>
  <ol>
    <li><a href="#special-thanks">Special thanks</a></li>
    <li><a href="#read-this-first">Read this first</a></li>
    <li><a href="#about-the-project">About the project</a></li>
    <li><a href="#switch-v1-status">Switch v1 status</a></li>
    <li><a href="#getting-started">Getting started</a></li>
    <li><a href="#contributing">Contributing</a></li>
    <li><a href="#sponsors">Sponsors</a></li>
    <li><a href="#license">License</a></li>
    <li><a href="#contact">Contact</a></li>
    <li><a href="#acknowledgments">Acknowledgments</a></li>
  </ol>
</details>

## Special thanks

Two people made this possible:

- [Bruno St John](https://github.com/brunostjohn), who created
  [ios-on-switch-lmao](https://github.com/brunostjohn/ios-on-switch-lmao). Nearly everything here is built on that work.
- [justinthebergejr](https://github.com/justinthebergejr), whose
  [ios-on-switch-v1](https://github.com/justinthebergejr/ios-on-switch-v1) got iOS running on the original Switch before this
  version.

## Read this first

> [!CAUTION]
> **You run this at your own risk.**
>
> - It controls your console's voltages, clock speeds, memory timings, charging and cooling. A mistake in any of them
>   can crash the console, wipe the SD card or permanently damage the hardware.
> - The overclocking options raise that risk. Leave them out until iOS runs well without them.
> - There is no warranty. Nobody here can replace a broken console or lost files.
> - Back up your SD card and your NAND before you start.

> [!IMPORTANT]
> **Only for the original Switch (v1, model HAC-001).** If you have a Switch OLED, please go to
> [brunostjohn/ios-on-switch-lmao](https://github.com/brunostjohn/ios-on-switch-lmao). Nobody has tested this build on
> the Switch Lite or the newer HAC-001(-01), so don't expect it to work there.

Thanks for stopping by! If you get stuck, have a question or find a bug, [get in touch](#contact). I'm happy to hear
from you. I work on this in my free time around a job and everything else, so a reply can take a few days.

## About the project

<br />

<img src=".github/switch-v1-home.jpg" alt="An original Switch showing the iPadOS Home Screen" width="720">

<img src=".github/switch-v1-geekbench.jpg" alt="An original Switch with Settings and Geekbench 7 side by side" width="720">

*An original Switch (v1) running iPadOS 27.2.*

iPadOS running directly on the Switch. The kernel is Apple's XNU, built from the source published by Apple, with drivers
for the Switch's hardware. Everything else is generated from the iPadOS IPSW downloaded during the installation process.
You boot it the same way people boot Android/Linux from Hekate.

[How it works](https://ios-on-switch-lmao.brunostjohn.com/how-it-works) on Bruno's site explains the technical side. It
describes the OLED version, and most of it applies here too.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Switch v1 status

Results from one original Switch (HAC-001) running iOS 27, as of 1 January 2027. Other consoles may behave
differently. [V1-GUIDE.md](V1-GUIDE.md) covers installing, updating and sending logs, [BOOT-OPTIONS.md](BOOT-OPTIONS.md)
lists every boot option, and [ERISTA.md](ERISTA.md) has the technical details.

> [!TIP]
> **The faster your microSD card, the better iOS runs.** iOS reads from the card all the time, and a slow one makes
> everything feel slow. Get one that supports DDR200 if you can. hekate's SD card info page shows the card's maximum bus
> speed. SDR104 cards work too. DDR200 is off by default: add `switch-sd-ddr200` to the boot options to use it. It has
> been tested with one card so far, so back the card up first.

### Works

- The Home Screen, widgets, App Library, touch and rotation
- Graphics on the Switch's GPU
- Wi-Fi, including from a cold boot and after a long sleep
- Auto-brightness
- Sound from the speakers, the headphone jack, USB-C headphones and Bluetooth headphones
- Safari, with YouTube playback
- Hardware video decoding up to 1080p
- Screenshots, screen recording and sending files with AirDrop
- Sleep and wake, with `switch-sc7`
- Charging, including from a charger plugged in before iOS starts
- Memory at up to 2131 MHz, with `switch-emc-khz`. The stable limit depends on the console's memory chips.
- The CPU at up to 1989 MHz, with `switch-cpu-khz`. Geekbench 7 finished with 275 single-core and 827 multi-core on
  battery.
- Playing video on battery from 83% to 5% in 1 hour 53 minutes. iOS warns at 10% and 5% and shuts down cleanly at
  about 2%. The CPU slows down at
  60% and again at 20%, because a low battery used to cut the power under load.
- Shut Down, which returns to hekate
- Installing IPAs that have Siri support in both the app and its Apple Watch app

### Works with problems

- The keyboard can still pause briefly on Shift and 123, and during fast typing.
- Scrolling, dragging apps and heavy animations stutter.
- Web pages are slow to load and scroll.
- Starting iOS takes 65 to 90 seconds, and longer the first time.
- With the depth effect on, some wallpapers cover the Lock Screen clock. Turn the effect off to see it.

### Doesn't work

- The App Store and signing in to an Apple Account
- The GPU at 921 MHz: the console switched itself off during tests, so leave `switch-gpu-khz` unset.
- `switch-cde`, which has crashed at startup. Leave it off.

The v1 has no built-in microphone. Headset microphones and docked video haven't been confirmed on it.

### Being tested

These changes are in the code, but nobody has confirmed them on a v1 yet:

- `switch-acm`, which lets Photos, Passwords and other apps see that no passcode is set. Charging, USB-C headphones
  and Photos work with it on. The Unlock button in Passwords still does nothing.
- The CPU at 2091 MHz
- Other USB accessories
- Dock video settings that match the v1 instead of the OLED
- A fix for a crash in the Joy-Con driver

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Getting started

### What you need

- An original Switch that starts hekate
- An Apple silicon Mac with Xcode 27.2 and [Bazelisk](https://github.com/bazelbuild/bazelisk)
- A 128 GB or larger microSD card, as fast as you can get, split into two partitions:

  | Partition | Size | Holds |
  |---|---|---|
  | Normal (FAT32) | **At least 35 GB** | hekate and the installer files |
  | Android | 40 GB or more | iOS itself |

> [!WARNING]
> The installer files take about 30 GB. With less than 35 GB on the normal partition, they won't fit.

[V1-GUIDE.md](V1-GUIDE.md) has every step and command. In short:

### Install

1. Build the image on your Mac and copy it to the card.
2. Put the card in the Switch and start hekate.
3. Open **Payloads** and choose **install-ios.bin**.
4. Move with the volume buttons and choose with POWER. Pick the iOS image, then the Android partition. **Everything on
   that partition is erased.**
5. When it finishes, press POWER to return to hekate. Open **More Configs**, then **iOS**.

### Update

| | Keeps your apps and data | How |
|---|---|---|
| [Update command](V1-GUIDE.md#update-and-keep-your-data) | Yes | One command with the card in your Mac. You don't run `install-ios.bin`. |
| [Full wipe](V1-GUIDE.md#update-with-a-full-wipe) | No | Copy a new image to the card and run `install-ios.bin` again. |

Use the update command unless iOS is badly broken or you want a fresh start.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Contributing

Pull requests for the v1 are welcome. Fill in the PR template and say which console you tested on. Changes that only
affect the OLED belong in [Bruno's project](https://github.com/brunostjohn/ios-on-switch-lmao).
[Contributing](https://ios-on-switch-lmao.brunostjohn.com/contributing) on Bruno's site covers building and testing.

Testing helps too. [V1-GUIDE.md](V1-GUIDE.md#what-to-test) lists what to try and how to send logs.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Sponsors

If you'd like to support the original project,
[sponsor Bruno St John](https://github.com/sponsors/brunostjohn).

<!-- sponsors --><!-- sponsors -->

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## License

The project's own code is licensed under GPL-2.0-only (see [LICENSE](LICENSE)). Upstream code keeps its own licence, as
[NOTICE](NOTICE) explains.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Contact

Questions, problems and ideas about the v1 are welcome here:

- [Open an issue](https://github.com/griefingmaster1/ios-on-switch-lmao/issues) on GitHub
- Message **griefyboi** on Discord
- [Open a pull request](https://github.com/griefingmaster1/ios-on-switch-lmao/pulls) if you have a fix

Please don't contact Bruno or Justin for help with this version. Don't attach logs to a public issue, because they
contain private details.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Acknowledgments

Thanks to these projects and the people behind them:

- [ios-on-switch-lmao](https://github.com/brunostjohn/ios-on-switch-lmao) by Bruno St John, the original project
- [ios-on-switch-v1](https://github.com/justinthebergejr/ios-on-switch-v1) by justinthebergejr, an earlier v1 version
- [UniXNU](https://github.com/UniXNU/UniXNU) and [UniXNU-qemu](https://github.com/xVanTuring/UniXNU-qemu)
- [hekate](https://github.com/CTCaer/hekate) by CTCaer
- [switchroot](https://gitlab.com/switchroot), including
  [nx-firmware](https://gitlab.com/switchroot/android/nx-firmware) and the
  [L4T kernel](https://github.com/CTCaer/switch-l4t-kernel-4.9)
- [HakiOS](https://github.com/oosexgang/hakios-xnu-kernel)
- [IOS-26-Hot](https://github.com/nithinyadavamaraboina-online/IOS-26-Hot)
- [nullmoth](https://github.com/nullmoth/nvidia-macos-driver)
- [metal2vulkan](https://github.com/steelbrain/metal2vulkan) by steelbrain
- [Mesa](https://mesa3d.org) and its [NVK](https://docs.mesa3d.org/drivers/nvk.html) driver, and
  [nouveau](https://nouveau.freedesktop.org)
- [Linux](https://www.kernel.org) and NVIDIA's [L4T](https://developer.nvidia.com/embedded/jetson-linux)
- [libvpx](https://chromium.googlesource.com/webm/libvpx)
- [Berkeley SoftFloat](https://github.com/ucb-bar/berkeley-softfloat-3)
- André Eikmeyer's
  [brcmfmac AWDL series](https://lore.kernel.org/linux-wireless/?q=brcmfmac+AWDL)<!-- TODO(url): the series' cover letter on lore.kernel.org -->
  (LKML, 2026-11-04) and [KaiT2en](https://github.com/kaiT2en)'s t2-drop<!-- TODO(url): t2-drop's repository -->
- [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere)
- [Bergamota](https://github.com/ry-diffusion/Bergamota)
- [ios-sweet](https://github.com/dipa-studio/ios-sweet)
- [switch-frame-tap](https://github.com/TomasUribe/switch-frame-tap) by TomasUribe
- [libdrm](https://gitlab.freedesktop.org/mesa/libdrm), [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo),
  [FFmpeg](https://ffmpeg.org) and [LZ4](https://github.com/lz4/lz4)
- Infineon's [Wi-Fi Host Driver](https://github.com/Infineon/wifi-host-driver)
- Apple, for publishing [XNU's source](https://github.com/apple-oss-distributions/xnu)

<p align="right">(<a href="#readme-top">back to top</a>)</p>

---

Apple, iOS, iPadOS and the Apple logo are trademarks of Apple Inc. Nintendo Switch is a trademark of Nintendo. This
project claims no ownership of them and intends no infringement.
