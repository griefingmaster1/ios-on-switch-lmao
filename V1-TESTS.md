# Full test for the Switch v1

Do this after a new build, in order. Write down the Switch's clock time for anything that fails, and whether it was on
the charger. Skip what you don't have the parts for. [V1-GUIDE.md](V1-GUIDE.md#send-logs) explains how to send the logs.

## 1. Automatic tests

About 15 minutes. Connect to Wi-Fi, turn Bluetooth on, plug in the charger and lean the console at an angle, since the
motion test skips a console that lies flat.

Open **HW Test** and tap **Start**. Don't touch the console until it finishes.

## 2. Tests that need you

In **HW Test**, tap **Interactive** and follow the prompts. It covers touch, the keyboard, Joy-Cons, other controllers,
the headphone jack, a headset microphone, a USB drive, the light sensor, and sleep and wake. A test for something you
don't have will fail or time out. Note which ones those were.

## 3. By hand

| Part | Try this | It works if |
|---|---|---|
| Buttons | Volume up and down, then POWER to lock and unlock | Each press works the first time |
| Touch | Drag one icon to all four corners, then pinch a photo | No dead spots or jumps |
| Joy-Cons on the rails | Press every button and move both sticks | Each one responds |
| Joy-Cons off the rails | Slide them off and use them for a minute | They stay connected |
| Brightness | Move the slider, then cover the light sensor with Auto-Brightness on | The screen dims and brightens |
| Rotation | Turn it each way on the Home Screen, in Safari and during a video | It turns with no black box |
| Speakers | Play music and go from silent to full volume | Both sides play without crackling |
| Headphone jack | Plug in and unplug while music plays | The sound moves each time |
| USB-C headphones | The same | The same |
| Bluetooth headphones | Play music for 5 minutes with Wi-Fi in use | No dropouts |
| Headset microphone | Record in Voice Memos with a wired headset | You can hear yourself |
| USB drive | Open it in Files and copy a file each way | Both copies open |
| Wi-Fi | Turn it off and on, then load a page. Repeat after an hour asleep. | It reconnects by itself |
| AirDrop | Send a photo each way | Both arrive |
| Charging | Plug in while on, while asleep and before starting iOS | The battery icon shows it each time |
| Fan | Run Geekbench | The fan speeds up, then slows down afterward |
| Video | YouTube at 1080p for 10 minutes, full screen | Smooth, and the sound stays in step |
| Dock | Dock it with a TV connected | Write down what the TV shows |
| Sleep | Lock it for an hour off the charger | It wakes at once and loses 2% or less |
| Shut Down | Use the slider | It returns to hekate |

The v1 has no camera, GPS, built-in microphone or Touch ID, so apps that need them won't work.

## 4. Apps and multitasking

These are the usual checks for iPadOS on new hardware. Use apps you already have.

| Test | Try this | It works if |
|---|---|---|
| Cold start | Restart iOS, wait 5 minutes, then open Settings, Safari, Notes and Spotify. Time each one. | Write down the times. The goal is under 3 seconds. |
| Cold start, again | Restart and repeat | Each one is faster than the first time |
| Warm start | Go to the Home Screen and open the same app again | It opens in about a second, where you left it |
| Background | Open five apps, then go back to the first | It hasn't started over |
| Safari tabs | Open six pages, use another app for 5 minutes and come back | The pages don't reload |
| Music in the background | Play Spotify, lock the screen, then browse in Safari | The music doesn't stop or skip |
| Two apps at once | Open two windows side by side and resize them | Both keep up with your finger |
| Picture in Picture | Start a video in Safari and go to the Home Screen | The video keeps playing in a small window |
| Typing | Type a paragraph quickly in Notes, in both rotations | No letters are missing and no pause is over a second |
| Files | Download a file, rename it, zip it and open it | Each step works |
| Notifications | Set a timer for 2 minutes and lock the screen | It wakes the screen and makes a sound |
| Camera and microphone prompts | Open an app that asks for one | The app says it isn't there and doesn't crash |
| Installing | Install an IPA, use it, then delete it | The icon and its storage are gone |
| Storage | Copy a 2 GB file, restart, and open it | It opens, and iOS starts as usual |
| Long run | Play video for 2 hours on the charger | No crash, and the console doesn't slow down |
| Restarts | Restart ten times over a few days | It starts every time |

### If apps feel slow

Try these one at a time. They are normal iPad settings and easy to undo. None has been measured on a v1.

- **Settings > Accessibility > Display & Text Size > Reduce Transparency** removes the blur the GPU redraws on every
  frame.
- **Settings > Accessibility > Motion > Reduce Motion** replaces zooms with fades.
- **Settings > General > Background App Refresh > Off** stops apps waking up in the background.
- Remove widgets you don't use. Each one runs its own process.

## 5. Options worth another try

These failed or were never finished, and something else may have been to blame. Back up the card first. **The GPU and
memory options change clocks and voltages, and a power cut can damage files on the card.**

Change one option at a time and use the console for 30 minutes before going on. Start each one from your usual options
with memory at `switch-emc-khz=1600000`. If one fails, put the old options back and send the logs.

1. `switch-gpu-khz=768000`. The same GPU speed at the voltage L4T uses, 1025 mV instead of 969. It won't be faster. If
   GPU errors stop, the lower voltage was causing them.
2. `switch-gpu-khz=921600`, with `switch-cpu-khz` removed, on the charger and above 60% battery. Only if the first one
   was stable. It switched the console off on 28 December, but memory was at 2131 MHz at the time. Stop if the screen
   goes black even once.
3. `switch-cde` in place of `switch-no-cde`. It crashed at startup because of a bug that has since been fixed. Check
   that Photos still scrolls cleanly.
4. `switch-emc-khz=1728000`, then `1862400`. Give each a day. 1996.8 MHz ran for days and had one crash nobody has
   explained.
5. Settings > Accessibility > Display & Text Size > Reduce Transparency. Nothing to put back if it doesn't help. Another
   iOS port found background blur costly. Compare dragging windows and opening Control Center with it on and off.

## 6. Not confirmed yet

Nobody has reported a result on a v1 for these. Changes marked with a date need a build from that day or later.

### Changes in the newest builds

| Change | How to check it |
|---|---|
| Files survive a power cut better (2 January) | Use it normally for a week. Report any `fsck` or mount error before repairing anything. |
| Apps read their files ahead on a cold start (2 January) | The two cold start tests above |
| Big apps are checked once per update, and no longer after every restart (2 January) | Same tests. Spotify should open 2 to 3 seconds sooner from the second restart on. |
| Slow apps get 30 seconds to leave the screen before iOS closes them (2 January) | Leave a heavy app while it is still loading |
| Widgets get 20 seconds to start (2 January) | After a restart, every widget fills in |
| The overclocked GPU slows down at 60% battery (2 January) | Only with `switch-gpu-khz=921600` |
| The second CPU step is at 20% battery (2 January) | Use it from 30% down to the shutdown at about 2% |
| A frame that waits too long is dropped (2 January) | No crash screen during video or after waking |
| The shader compiler has 32 newer fixes from Mesa (2 January) | Home Screen, Photos, Maps and a game look right: no wrong colors, flicker or missing parts |

### Features

- Joy-Cons, on the rails and off them, and other controllers
- A headset microphone, over the jack and USB-C
- USB drives, keyboards and mice, and USB hubs
- A TV through the dock, with sound
- Receiving a file with AirDrop
- Sleeping overnight, and waking up with Wi-Fi connected every time
- Picture in Picture and two apps side by side
- A full charge from empty, and the percentage staying accurate
- Unlock in the Passwords app, which does nothing today

### Boot options

- `vm_compressor=32`, which keeps background apps on the SD card. Try it once the plain options have been stable for a
  day, and repeat the Background and Safari tabs tests.
- `switch-cpu-khz=2091000`
- `switch-emc-khz=1862400`, `1932800` and `2064000`
- The ones marked untested in [BOOT-OPTIONS.md](BOOT-OPTIONS.md)
