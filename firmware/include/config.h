// Settings for the RunLate sign. Everything that depends on the real parts
// (the "verify" items in hardware/firmware-handover.md) is here.
// Wi-Fi details live in secrets.h instead.
#pragma once

#include <ESP32-HUB75-VirtualMatrixPanel_T.hpp>

#include "render.h"

namespace config {

// ---------- Departures ----------

constexpr char BOARD_URL[] = "https://runlate.kristopherkewish.workers.dev/api/board";
/** The Worker caches the board for 15 s, so polling faster gains nothing. */
constexpr uint32_t POLL_INTERVAL_S = 30;
/** After repeated failures the retry interval doubles, up to this. */
constexpr uint32_t MAX_RETRY_INTERVAL_S = 120;
constexpr uint32_t HTTP_TIMEOUT_MS = 10000;

/**
 * Screens the UP button cycles through: one or two platforms each.
 * P1/P5 run to the city, P2/P6 away from it, P4 is V/Line.
 */
constexpr sign::View VIEWS[] = {{{1, 5}}, {{2, 6}}, {{4, 0}}};

// ---------- Panels ----------

constexpr int PANEL_WIDTH = 64;
constexpr int PANEL_HEIGHT = 32;
constexpr int PANEL_ROWS = 2;
constexpr int PANEL_COLS = 2;

/**
 * Where the first panel (the one the controller plugs into) sits, seen from the
 * FRONT, and which way the chain runs from there. Plain names mean every second
 * row is mounted upside down (short ribbon cables); the _ZZ names mean all panels
 * are the same way up (long cables). If the test pattern's labels are in the wrong
 * places or upside down, change this.
 */
constexpr PANEL_CHAIN_TYPE PANEL_CHAIN = CHAIN_BOTTOM_LEFT_UP;

/**
 * Driver chips on the back of the panels. SHIFTREG suits plain shift-register
 * chips (e.g. ICN2037); use FM6126A or ICN2038S if the panels have those and
 * stay dark or show garbage.
 */
constexpr HUB75_I2S_CFG::shift_driver PANEL_DRIVER = HUB75_I2S_CFG::SHIFTREG;

/** Flip this if the image is shifted sideways by one pixel or has ghost columns. */
constexpr bool PANEL_CLOCK_PHASE = true;

// ---------- Pins (Adafruit Matrix Portal S3; check a clone against these) ----------

/** r1, g1, b1, r2, g2, b2, a, b, c, d, e, lat, oe, clk. E is -1 (unused) for 1/16-scan panels. */
constexpr HUB75_I2S_CFG::i2s_pins HUB75_PINS = {42, 41, 40, 38, 39, 37, 45,
												  36, 48, 35, -1, 47, 14, 2};
constexpr int BUTTON_UP_PIN = 6;
constexpr int BUTTON_DOWN_PIN = 7;

// ---------- Brightness and power ----------

/** Levels the DOWN button cycles through, in percent of full brightness. */
constexpr uint8_t BRIGHTNESS_PERCENT[] = {10, 20, 30, 40};
/** Index into BRIGHTNESS_PERCENT used until the DOWN button is first pressed. */
constexpr uint8_t DEFAULT_BRIGHTNESS = 2;

/** Rating of the 5 V plugpack that feeds the panels. */
constexpr float SUPPLY_AMPS = 4.0f;
/** Share of the rating the sign may use. */
constexpr float SUPPLY_HEADROOM = 0.8f;
/** What one panel draws showing full white at full brightness. Measure if you can. */
constexpr float PANEL_FULL_WHITE_AMPS = 4.0f;

/** Dim to at most NIGHT_BRIGHTNESS_PERCENT between these hours, local time. Equal hours: never. */
constexpr int NIGHT_START_HOUR = 23;
constexpr int NIGHT_END_HOUR = 5;
constexpr uint8_t NIGHT_BRIGHTNESS_PERCENT = 8;

// ---------- Misc ----------

/** Australia/Melbourne, as a POSIX TZ string. */
constexpr char TIME_ZONE[] = "AEST-10AEDT,M10.1.0,M4.1.0/3";
/** Network name of the sign, also used for over-the-air updates (runlate-sign.local). */
constexpr char HOSTNAME[] = "runlate-sign";
/** Reboot if the display loop or the fetch task hangs for this long. */
constexpr uint32_t WATCHDOG_TIMEOUT_S = 60;

} // namespace config
