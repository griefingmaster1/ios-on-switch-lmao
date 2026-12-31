<!-- rumdl-disable MD033 MD041 -->
<a id="readme-top"></a>

<div align="center">
  <a href="https://github.com/brunostjohn/ios-on-switch-lmao">
    <img src=".github/logo.svg" alt="ios-on-switch-lmao logo" width="96" height="96">
  </a>

  <h3 align="center">ios-on-switch-lmao</h3>

  <p align="center">
    iPadOS natively on a Nintendo Switch OLED.
    <br />
    <a href="https://ios-on-switch-lmao.brunostjohn.com"><strong>Read the docs »</strong></a>
    <br />
    <br />
    <a href="https://ios-on-switch-lmao.brunostjohn.com/installation">Installation</a>
    &middot;
    <a href="https://ios-on-switch-lmao.brunostjohn.com/what-works">What works</a>
    &middot;
    <a href="https://ios-on-switch-lmao.brunostjohn.com/how-it-works">How it works</a>
  </p>
</div>

<details>
  <summary>Table of Contents</summary>
  <ol>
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

## About the project

> [!CAUTION]
> **Read this before you do anything.**
>
> - There is no warranty. If you break your console, that's your fault.
> - Upstream runs on the Nintendo Switch OLED and nothing else. This fork also builds for the original Switch (v1,
>   `--config=icosa`): see [Switch v1 status](#switch-v1-status).
> - There is no support with running this, for installing it, or for anything else. Issues are disabled.
> - Don't send me Twitter DMs or emails asking for help.
> - PRs are accepted, but straight slop won't be merged. im not reading allat.
> - There's no promise when, or whether, a PR gets merged. i have a life too.

<br />

<img src="docs/assets/switch-ios.jpg" alt="A Switch OLED showing the iPadOS Home Screen" width="720">

iPadOS running directly on the Switch. The kernel is Apple's XNU, built from the source published by Apple, with drivers
for the Switch's hardware. Everything else is generated from the iPadOS IPSW downloaded during the installation process.
You boot it the same way people boot Android/Linux from Hekate.

The docs list [what works and what doesn't](https://ios-on-switch-lmao.brunostjohn.com/what-works) on the OLED and
explain [how it works](https://ios-on-switch-lmao.brunostjohn.com/how-it-works).

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Switch v1 status

Results from one original Switch (HAC-001) running iOS 27, as of 31 December 2026. Other consoles may behave
differently. [V1-GUIDE.md](V1-GUIDE.md) covers installing, updating and sending logs, [BOOT-OPTIONS.md](BOOT-OPTIONS.md)
lists every boot option, and [ERISTA.md](ERISTA.md) has the technical details.

> [!TIP]
> A microSD card that supports DDR200 is recommended. iOS spends much of its startup waiting for the card. hekate's
> SD card info page shows the card's maximum bus speed. DDR200 is off by default on the v1. It works with the one card
> tested so far: add `switch-sd-ddr200` to the boot arguments to use it, and don't keep anything important on the card.
> SDR104 cards work too, only slower.

### Works

- The Home Screen, widgets, App Library, touch and rotation
- Graphics on the Switch's GPU
- Wi-Fi, including from a cold boot
- Auto-brightness
- Sound from the speakers, the headphone jack, USB-C headphones and Bluetooth headphones
- Safari, with YouTube playback
- Hardware video decoding up to 1080p
- Screenshots, screen recording and sending files with AirDrop
- Sleep and wake, with `switch-sc7`
- Charging, including from a charger plugged in before iOS starts
- Memory at up to 2131 MHz, with `switch-emc-khz`. The stable limit depends on the console's memory chips.
- Shut Down, which returns to hekate
- Installing IPAs that have Siri support in both the app and its Apple Watch app

### Works with problems

- The keyboard can still pause briefly on Shift and 123, and during fast typing.
- Scrolling, dragging apps and heavy animations stutter.
- Web pages are slow to load and scroll.
- Starting iOS takes 65 to 90 seconds, and longer the first time.
- Longer use warms the battery past 43 °C, and iOS slows itself down.
- With the depth effect on, some wallpapers cover the Lock Screen clock. Turn the effect off to see it.

### Doesn't work

- The App Store and signing in to an Apple Account
- The GPU at 921 MHz: the console switched itself off during tests, so leave `switch-gpu-khz` unset.
- `switch-cde`, which has crashed at startup. Leave it off.

The v1 has no built-in microphone. Headset microphones and docked video haven't been confirmed on it.

### Being tested

These changes are in the code, but nobody has confirmed them on a v1 yet:

- A CPU speed above 1887 MHz, with `switch-cpu-khz`
- A fan that speeds up earlier, to keep iOS from slowing itself down
- Other USB accessories
- Dock video settings that match the v1 instead of the OLED
- A fix for a crash in the Joy-Con driver

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Getting started

You need a Switch that already boots hekate, a microSD card, and a Mac with
[Bazelisk](https://github.com/bazelbuild/bazelisk) installed. For an original Switch, follow
[V1-GUIDE.md](V1-GUIDE.md). For an OLED, the
[installation guide](https://ios-on-switch-lmao.brunostjohn.com/installation) will explain how to sort out everything
else.

Support questions are answered in the docs. Please do **NOT** DM me on twitter or e-mail me about help with
installing/using this.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Contributing

Pull requests are the only contributions accepted. Fill in every section of the PR template, because I likely won't look
at your PR otherwise. [Contributing](https://ios-on-switch-lmao.brunostjohn.com/contributing) covers building and
testing.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Sponsors

Thank you for your ongoing support. [Click here to become my sponsor.](https://github.com/sponsors/brunostjohn)

<!-- sponsors --><!-- sponsors -->

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## License

The project's own code is licensed under GPL-2.0-only (see [LICENSE](LICENSE)). Upstream code keeps its own licence, as
[NOTICE](NOTICE) explains.

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Contact

Bruno St John: [@brunostjohn](https://x.com/brunostjohn) on Twitter. Please don't DM me for help with running this.

Project link: [github.com/brunostjohn/ios-on-switch-lmao](https://github.com/brunostjohn/ios-on-switch-lmao)

<p align="right">(<a href="#readme-top">back to top</a>)</p>

## Acknowledgments

Thanks to these projects and the people behind them:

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
