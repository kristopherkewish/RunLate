# RunLate LED sign: firmware handover

Brief for writing firmware that shows RunLate's live Footscray departures on a
128×64 LED dot-matrix sign. The hardware is chosen but **not yet ordered**. Anything marked
_verify_ has to be checked against the real board or panels.

Companion doc for the enclosure: `hardware/sign-case-handover.md`.

The firmware is in `firmware/` (build, flashing and bring-up steps in its README). It builds
and its logic is tested on a PC, but it has **not yet run on the real hardware**: the
"Done when" list below is still open.

## System overview

```
PTV GTFS-R feeds ──▶ RunLate Cloudflare Worker (this repo) ──▶ GET /api/board (JSON)
                                                                   │  Wi-Fi, poll every 30 s
                                                                   ▼
                                               Matrix Portal S3 (ESP32-S3) ──HUB75──▶ 4× P4 panels
```

- The Worker already does all the transit logic: timetable, live delays, cancellations,
  alerts and platform assignment. The firmware only fetches JSON and draws it.
- The firmware must **never** call PTV directly. The PTV API key lives only in the Worker.

## Hardware

| Part             | Detail                                                                                                                                                                                                                                                                                                                                                                                                        |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Controller       | **Adafruit Matrix Portal S3** (Adafruit part 5778), or an AliExpress clone with the same layout (_verify_ the clone's pinout). ESP32-S3, dual core 240 MHz, 8 MB flash, 2 MB PSRAM, Wi-Fi 2.4 GHz + BLE, native USB-C. Plugs straight into the HUB75 IN header of the first panel. Has 2 user buttons (UP/DOWN), a reset button, a NeoPixel status LED, an LIS3DH accelerometer and a STEMMA QT port (unused) |
| Panels           | **4× P4 indoor RGB panels**, 64×32 px each, 4 mm pitch, 256 × 128 mm, **HUB75, 1/16 scan**. Generic AliExpress panels, so the **driver chip is unknown** (often ICN2037, FM6126A or ICN2038S): _verify_ from the chips on the back of the panel                                                                                                                                                               |
| Arrangement      | **2 × 2 grid**: 128 × 64 pixels total. The controller is on a **bottom-row** panel (for a short cable to the bottom-edge exit). Chain order and panel orientation are set when the panels are mounted: _verify_. Make them settings                                                                                                                                                                           |
| Panel power      | External 5 V plugpack (4 A, possibly 8–10 A), connected to the panels through a barrel-jack-to-screw-terminal adapter. **The firmware must cap brightness** so the panels never draw more than the supply can give: default to about 25–40 % brightness, and avoid lighting large areas fully                                                                                                                 |
| Controller power | Its own USB-C phone charger                                                                                                                                                                                                                                                                                                                                                                                   |
| Location         | Indoor wall, Melbourne. Time zone `Australia/Melbourne` (POSIX TZ `AEST-10AEDT,M10.1.0,M4.1.0/3`)                                                                                                                                                                                                                                                                                                             |

### Matrix Portal S3 pins (HUB75)

From Adafruit's Protomatter examples for the Matrix Portal S3. _Verify_ against Adafruit's
pinout page before relying on them:

| Signal            | GPIO               |
| ----------------- | ------------------ |
| R1, G1, B1        | 42, 41, 40         |
| R2, G2, B2        | 38, 39, 37         |
| A, B, C, D, E     | 45, 36, 48, 35, 21 |
| CLK               | 2                  |
| LAT               | 47                 |
| OE                | 14                 |
| Buttons UP / DOWN | 6 / 7 (_verify_)   |

The address E line isn't used by 1/16-scan 64×32 panels.

## Recommended software stack

- **Arduino on ESP32-S3** (arduino-esp32 core, via PlatformIO or Arduino IDE).
- **`ESP32-HUB75-MatrixPanel-DMA`** (mrcodetastic) to drive the panels. It supports the S3,
  custom pins and the FM6126A/ICN2038S chips (`mxconfig.driver`). For the 2 × 2 grid, use its
  `VirtualMatrixPanel` with a chain type such as `CHAIN_BOTTOM_RIGHT_UP`; the exact value
  depends on how the panels are mounted. Adafruit Protomatter is the alternative, but it
  can't set up FM6126A-type panels.
- **ArduinoJson** v7, using a **filter document** so the large `stops` arrays are skipped
  while parsing (see API below).
- `HTTPClient` + `WiFiClientSecure` for HTTPS. Use the ESP32 built-in certificate bundle
  rather than `setInsecure()` if possible.
- SNTP time (`configTzTime`) for the countdowns.
- Wi-Fi credentials and the API URL in a gitignored `secrets.h`, or set up through a captive
  portal (WiFiManager). Never commit Wi-Fi passwords.

## API contract: `GET /api/board`

- URL: `https://runlate.kristopherkewish.workers.dev/api/board` (Worker name is `runlate`,
  see `wrangler.jsonc`).
- Response: JSON, about **20 KB** (measured from the repo's test fixtures:
  20,096 bytes, 51 departures). About half of that is `stops` arrays the sign doesn't need.
  Filter them out when parsing.
- The response is cached for 15 s (`cache-control: public, max-age=15`). Polling every 30 s
  is right; don't poll faster.
- HTTP 503 with `{"error":"timetable missing"}` means the Worker has no timetable. Keep
  showing the last good board and retry.
- A real sample response is in **`hardware/sample-board.json`** (generated from the repo's
  test fixtures with `buildBoard`) for offline parser tests.

Types (source of truth: `src/lib/footscray.ts`):

```ts
interface Board {
	generatedAt: number; // epoch seconds when built
	live: boolean; // false = timetable only, no live data
	feedTimestamp: number | null; // GTFS-R feed time, epoch s
	lines: Record<string, { name: string; color: string; mode: 'metro' | 'vline' }>;
	platforms: { platform: number; mode: 'metro' | 'vline'; departures: Departure[] }[];
	alerts: { id: string; header: string; description: string; lines: string[] }[];
}

interface Departure {
	id: string;
	line: string; // e.g. "SUY", "WER", "WIL", "GEL"
	platform: number;
	destination: string; // e.g. "East Pakenham"
	via: string | null; // e.g. "Metro Tunnel"
	scheduled: number; // epoch s
	estimated: number; // epoch s, live if available
	live: boolean;
	cancelled: boolean;
	stops: string[]; // stations after Footscray. Skip when parsing
}
```

Facts about the data:

- `platforms` always lists platforms **1, 2, 5, 6** (Metro) and **4** (V/Line), in that order.
  - P1: Sunbury line to the city. P2: Sunbury line outbound.
  - P5: Werribee/Williamstown lines to the city. P6: Werribee/Williamstown lines outbound.
  - P4: V/Line services outbound.
- Departures are already sorted by time, at most 14 per platform, covering 30 s ago to 4 h
  ahead.
- `lines[code].color` is a hex string (e.g. Sunbury `#34ACE1`, Werribee `#F178AF`), which
  can be used for a small line-colour marker.

## Display rules (match the web app)

These rules come from `src/lib/display.ts` and `src/routes/+page.svelte`. Follow them so the
sign and the website always agree:

- **Countdown:** `mins = floor((estimated - now) / 60)`. Show `Now` if `mins <= 0`,
  otherwise `"{mins} min"`. Redraw every second from the device clock; don't wait for the next
  poll.
- **Drop departed trains between polls:** keep a departure only while
  `(cancelled ? scheduled : estimated) >= now - 30`.
- **Late hint:** `floor((estimated - scheduled) / 60)` minutes late; show it if ≥ 2 and the
  train isn't cancelled.
- **Cancelled:** keep showing until the scheduled time passes, clearly marked
  (e.g. `Cancelled` instead of the countdown).
- **Alerts:** join as `header: description` (or just `header` if the description is empty)
  with `   •   ` between alerts, and scroll them as a ticker.
- **Stale data:** the web app treats data as stale after **120 s** without a successful fetch.
  Keep drawing the last good board, but show a stale marker. If the data is much older (e.g.
  10 min), show a clear "no data" state instead of countdowns that might be wrong.
- **`live: false`:** times are timetable-only. Show a small marker so viewers know there are
  no live delays.
- **Clock:** if NTP hasn't synced yet, `generatedAt` from the last response is a usable
  rough clock.

## Screen layout

128 × 64 px. With a 5×7 font in 6×8 cells, that's 21 characters × 8 lines.

**Open decision:** the owner hasn't chosen which platforms the sign shows. Make it a setting.
Suggested default:

- 2 sections of 4 rows each, e.g. P1 (Sunbury → city) and P5 (Werribee/Williamstown → city).
- First row of each section: platform number, destination, countdown. Next rows: the
  following departures.
- Optionally use the bottom row for the alert ticker when alerts exist.
- The UP/DOWN buttons could cycle through platform pairs (1+5, 2+6, 4) and adjust brightness.

Style: **amber text on black** (about `#FFB000`), like Melbourne's old platform screens.
Line colour only as a small marker. Avoid large lit areas (power budget).

## Robustness requirements

- Reconnect Wi-Fi automatically. Never block the display refresh while waiting on the
  network: run fetching on the other core or as a non-blocking task.
- HTTP timeout of about 10 s, with backoff on errors (30 s → 60 s → 120 s, capped).
- Hardware watchdog: reboot if the main loop or fetch task hangs.
- Optional night dimming (e.g. 23:00–05:00) to save power and avoid glare.
- Optional OTA updates (ArduinoOTA), so the sign doesn't need to come off the wall.

## Done when

- [ ] Panels show a test pattern with correct panel order, no mirrored or swapped panels, and
      correct colours.
- [ ] The sign shows live departures from the real Worker and they match the website.
- [ ] Countdowns tick every second and departed trains drop off between polls.
- [ ] Unplugging Wi-Fi shows the stale marker. It recovers by itself when Wi-Fi returns.
- [ ] Brightness cap holds the current draw within the plugpack rating (measure with a USB/DC
      power meter if possible).

## Out of scope

- No changes to the Worker are needed. A compact `/api/sign` endpoint was considered but
  **isn't built**. With ArduinoJson filtering, `/api/board` is fine for the ESP32-S3's memory.
- No direct PTV/GTFS calls from the device.
