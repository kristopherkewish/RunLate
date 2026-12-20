# RunLate sign firmware

Firmware for the LED departures sign: an Adafruit Matrix Portal S3 (ESP32-S3) driving four
64×32 HUB75 panels as one 128×64 display. It polls the RunLate Worker's `/api/board` every
30 seconds and draws the next departures, following the same rules as the website.

Hardware and requirements: [`hardware/firmware-handover.md`](../hardware/firmware-handover.md).

## What the sign shows

```
1|East Pakenham   5 min     platform, line colour, destination, countdown
 |Cranbourne     15 min
 |East Paken Cancelled      cancelled trains stay until their scheduled time
 |Cranbourne     35 min
5|Sandringham +2  1 min     "+2": running 2 minutes late
 |Sandringham    20 min
 |Sandringham    39 min
Planned work: Buses rep     bottom row, only when there is something to say
```

- Countdowns tick from the sign's own clock and departed trains drop off between polls.
- The bottom row scrolls service alerts, and says when the Worker has no live data.
- No successful update for 2 minutes: the bottom row turns into a red `No connection N min`.
  After 10 minutes the countdowns can't be trusted, so the screen changes to `No data`.
- Brightness is capped: the highest level is 40 %, and a frame that would draw more than
  the plugpack can give is dimmed further.

## Buttons

| Button | Press                             | Hold 1.5 s                |
| ------ | --------------------------------- | ------------------------- |
| UP     | Next view: P1 + P5, P2 + P6, P4   | Panel test pattern on/off |
| DOWN   | Next brightness: 10, 20, 30, 40 % |                           |

The view and brightness are remembered across restarts.

## See it on a PC

The `preview` tool draws the screens to image files with the same code the sign runs, so
no hardware is needed. It needs PlatformIO and a C++ compiler (`g++`) on the PATH; on
Windows, `winget install BrechtSanders.WinLibs.POSIX.UCRT` provides one.

From this directory:

```
pio run -e preview
curl.exe -s -o .pio/board.json https://runlate.kristopherkewish.workers.dev/api/board
.\.pio\build\preview\program.exe .pio/board.json .pio/preview
start .pio\preview\departures.bmp
```

It writes the departures screen as it would look now, the same screen with the alert
ticker scrolling (if there are alerts), the `No connection` state and the panel test
pattern. Add platform numbers to see another view, e.g. `... .pio/preview 2 6` or
`... .pio/preview 4`. `hardware/sample-board.json` works in place of a live board.

## Build and flash

1. Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/) (or
   the PlatformIO extension for VS Code).
2. Copy `include/secrets.example.h` to `include/secrets.h` and fill in the Wi-Fi name and
   password (2.4 GHz only). `secrets.h` is ignored by git.
3. Plug the controller into the computer with USB-C and run, from this directory:

   ```
   pio run -t upload
   pio device monitor
   ```

   If the upload can't find the board, put it in bootloader mode (see Adafruit's Matrix
   Portal S3 guide) and run the upload again.

The serial monitor prints the Wi-Fi address and any fetch problems.

### Updating over Wi-Fi

Set `OTA_PASSWORD` in `secrets.h` and flash once over USB. After that:

```
set RUNLATE_OTA_PASSWORD=the-same-password
pio run -e ota -t upload
```

## First power-up checklist

Hold UP for 1.5 s to show the test pattern, then work down this list. All settings are in
[`include/config.h`](include/config.h).

| What you see                                                   | Change                                           |
| -------------------------------------------------------------- | ------------------------------------------------ |
| Panels dark or showing garbage                                 | `PANEL_DRIVER` (read the chip names on the back) |
| `TL` `TR` `BL` `BR` labels in the wrong places, or upside down | `PANEL_CHAIN`                                    |
| The letter R isn't red, G isn't green or B isn't blue          | Swap the colour pins in `HUB75_PINS`             |
| Picture shifted by a pixel, or ghost columns                   | `PANEL_CLOCK_PHASE`                              |
| Nothing at all on a clone controller                           | `HUB75_PINS`, `BUTTON_UP_PIN`, `BUTTON_DOWN_PIN` |

Then check the power draw with a meter at each brightness level. `SUPPLY_AMPS` is the
plugpack's rating and `PANEL_FULL_WHITE_AMPS` is what one panel draws at full white; the
firmware uses them to keep every frame under 80 % of the rating.

Other settings: which platforms each view shows (`VIEWS`), brightness levels, night dimming
(23:00 to 05:00 by default), the Worker URL and the time zone.

## Code

| Path              | What it does                                                              |
| ----------------- | ------------------------------------------------------------------------- |
| `lib/sign/`       | Board parsing, display rules and drawing. Plain C++, no hardware needed   |
| `src/main.cpp`    | Display loop: buttons, choosing the screen, brightness                    |
| `src/net.cpp`     | Wi-Fi, clock, over-the-air updates and the fetch task (on the other core) |
| `src/display.cpp` | Panel driver and the power limit                                          |
| `preview/`        | Draws the screens to image files on a PC                                  |
| `test/test_sign/` | Unit tests for `lib/sign`                                                 |

The tests also run on the computer, with the same compiler as the preview:

```
pio test -e native
```
