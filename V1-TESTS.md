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

## 4. Options worth another try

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
