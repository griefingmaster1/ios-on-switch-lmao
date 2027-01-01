# Installing and testing on a Switch v1

For an original Switch (HAC-001) that can start hekate, with iOS 27. This is the way that has worked on the console used
for testing. [What works](README.md#switch-v1-status) lists the current state. For a Switch OLED, use
[brunostjohn's project](https://github.com/brunostjohn/ios-on-switch-lmao).

> [!CAUTION]
> **You do this at your own risk.** It controls the console's voltages, clock speeds, memory timings and charging, and
> could permanently damage it. Partitioning can erase the SD card, so copy everything on it to a computer first.

## What you need

- An original Switch that can start hekate. Testing so far was on one unpatched console, started through RCM.
- A 128 GB microSD card, or larger. **The faster the card, the better iOS runs.** DDR200 cards are the fastest, and
  SDR104 cards work.
- **At least 35 GB on the card's normal (FAT32) partition** for the installer files, and an Android partition of 40 GB
  or more for iOS.
- An Apple silicon Mac with plenty of free space. The install files alone take about 30 GB, and the build stops and says
  how much is missing if it runs out.
- Xcode 27.2 (build 27B52), opened once so that it finishes installing. The build refuses other versions.
- [Homebrew](https://brew.sh).

In Terminal, install Bazelisk and Xcode's Metal compiler:

```bash
brew install bazelisk
```

```bash
xcodebuild -downloadComponent MetalToolchain
```

## Install

This erases any iOS already on the card.

1. In hekate, open **Tools**, then **Partition SD Card**. Make an Android partition of 40 GB or more, and keep at
   least 35 GB for the normal partition. It has to be Android: the installer can't use the layout hekate makes for Linux
   alone. Don't install Android onto it.

2. Download the source. The v1 work is on this branch, not on `main`:

   ```bash
   cd ~/Downloads && git clone -b claude/compassionate-wozniak-7f7kxp https://github.com/griefingmaster1/ios-on-switch-lmao.git
   ```

   ```bash
   cd ~/Downloads/ios-on-switch-lmao
   ```

3. Build it. The first time takes an hour or more and downloads several gigabytes. `caffeinate` keeps the Mac awake.

   ```bash
   caffeinate -i bazelisk run //:image --config=icosa --config=ios27 --config=release --config=hwtest
   ```

4. Put the card in the Mac and find its name, such as `disk4` or `disk6`:

   ```bash
   diskutil list external
   ```

   Every command below says `diskN`. **Put your card's name there instead**, and check it each time, because it can
   change.

5. Copy the installer to the card:

   ```bash
   caffeinate -i bazelisk run //:image_to_card --config=icosa --config=ios27 --config=release --config=hwtest -- diskN --image IOS27 --yes
   ```

6. Create `switchroot/ios/bootargs.txt` on the card with this line in it. In TextEdit, choose **Format**, then **Make
   Plain Text** before saving.

   ```text
   switch-sc7 switch-home-columns=4 switch-no-cde
   ```

7. Put the card in the Switch. In hekate, open **Payloads**, then **install-ios.bin**. Move with the volume buttons,
   choose with POWER, and check the partition before you confirm. iOS goes into the Android layout's `userdata`
   partition. When it's done, press POWER to go back to hekate. If the screen stays black
   instead, the console is in RCM, so start hekate the way you usually do.

8. In hekate, open **More Configs**, then **iOS**. The first start can take 30 to 45 minutes, depending on your SD
   card's speed. Later ones take 65 to 90 seconds. iOS is slow for a while after the first start, because it is still
   setting itself up.

   The fan gets loud, and that's normal. iOS is very demanding for an ARM CPU this old.

[BOOT-OPTIONS.md](BOOT-OPTIONS.md) lists what else you can put in `bootargs.txt`. Memory speed makes the biggest
difference.

## Update and keep your data

This is the quick way. It keeps your apps, settings and data, and you don't run `install-ios.bin`.

1. Shut down iOS and put the card in the Mac. Find its name with `diskutil list external`.

2. Get the new source:

   ```bash
   cd ~/Downloads/ios-on-switch-lmao && git pull
   ```

3. Build it and write it to the card, with your card's name in both places:

   ```bash
   caffeinate -i bazelisk run //deploy:sd --config=icosa --config=ios27 --config=release --config=hwtest -- diskN --yes --confirm=diskN
   ```

4. Wait for `deployed`. Then put the card back and start iOS from hekate. The first start after an update
   can take 15 to 20 minutes.

`install-ios.bin` on the card still holds the build you first installed. Running it erases iOS and goes back to that
build.

## Update with a full wipe

This erases iOS, with all its apps, settings and data, and installs the newest build from scratch. Your `bootargs.txt`
stays as it is.

1. Shut down iOS, put the card in the Mac, and find its name with `diskutil list external`.

2. Get the new source and build the image:

   ```bash
   cd ~/Downloads/ios-on-switch-lmao && git pull
   ```

   ```bash
   caffeinate -i bazelisk run //:image --config=icosa --config=ios27 --config=release --config=hwtest
   ```

3. Copy it to the card, with your card's name:

   ```bash
   caffeinate -i bazelisk run //:image_to_card --config=icosa --config=ios27 --config=release --config=hwtest -- diskN --image IOS27 --yes
   ```

   If it says there isn't enough space, delete the old `IOS27.SII` files from `switchroot/ios` on the card, empty the
   Trash and run it again.

4. Put the card in the Switch. In hekate, open **Payloads**, then **install-ios.bin**. Pick the image and the iOS
   partition, and confirm with POWER.

5. Open **More Configs**, then **iOS**. The first start can take 30 to 45 minutes again.

## Send logs

Write down the time shown on the Switch when something goes wrong. It makes the problem much easier to find.

1. Shut down iOS. If it is frozen, hold POWER until the screen goes black.

2. Put the card in the Mac, find its name, and run:

   ```bash
   cd ~/Downloads/ios-on-switch-lmao && bazelisk run //deploy:pull_logs --config=icosa --config=ios27 --config=release --config=hwtest -- diskN --out ~/Desktop/switch-logs
   ```

   Use a new folder name each time. The folder has the system log, crash reports, HW Test results and screenshots.

3. Zip it:

   ```bash
   cd ~/Desktop && zip -qr switch-logs.zip switch-logs
   ```

> [!CAUTION]
> Logs contain private details, such as Wi-Fi names, device names, app activity and your screenshots. Send them
> privately to someone you trust. Don't attach them to a public issue or post them online.

With the logs, send:

- what you did, what happened, and the times on the Switch's clock
- everything in your `bootargs.txt`
- the SD card's model, and the memory type hekate shows under **Console Info**, then **HW & Fuses Info**
- whether it was charging, docked or handheld
- a photo of the screen if it showed an error

## What to test

1. Start iOS twice. Time both starts, from choosing iOS in hekate to the Lock Screen.
2. Use Wi-Fi, sound from the speakers and headphones, and rotation.
3. Scroll the Home Screen and a long web page, then play a YouTube video.
4. Type in Notes in both rotations.
5. Lock it for 10 minutes and wake it.
6. Use it for 15 minutes and note whether it slows down as it gets warm.
7. Open **HW Test**, tap **Start** and leave it alone until it finishes. It takes about 15 minutes.

## If it won't start

- **It stopped after you added a boot option.** Remove the option from `bootargs.txt`.
- **The Apple logo stays for more than 10 minutes on a normal start.** Hold POWER until the screen goes black, then
  start it again. If that happens twice, send the logs. This doesn't apply to the first start after an install or an
  update. Give an update 15 to 20 minutes, and an install 30 to 45, depending on your SD card's speed.
- **`WRONG_BOARD` on screen.** The build is for the other Switch model. Check that the command had `--config=icosa`.
- **A crash screen.** Take a photo of it, then send the logs.
