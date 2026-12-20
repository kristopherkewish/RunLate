// The departures board as the sign needs it: a compact, fixed-size copy of the
// Worker's /api/board response, plus the display rules shared with the web app.
// Plain C++ (no Arduino dependencies) so it also builds and tests on a PC.
#pragma once

#include <ArduinoJson.h>
#include <stdint.h>

namespace sign {

constexpr int MAX_PLATFORMS = 5;
/** The Worker sends at most 14 departures per platform. */
constexpr int MAX_DEPARTURES = 14;
constexpr int DEST_LEN = 24;
constexpr int TICKER_LEN = 1024;

/** Stands in for "•" in sign text; the font draws it as a bullet. */
constexpr char BULLET = 0x7f;

struct Departure {
	char destination[DEST_LEN];
	/** Epoch seconds. */
	int64_t scheduled;
	/** Epoch seconds, live if available. */
	int64_t estimated;
	/** Line colour, RGB565. */
	uint16_t lineColor;
	bool cancelled;
};

struct Platform {
	uint8_t number;
	uint8_t count;
	Departure departures[MAX_DEPARTURES];
};

struct Board {
	/** Epoch seconds when the Worker built the board. */
	int64_t generatedAt;
	uint8_t platformCount;
	Platform platforms[MAX_PLATFORMS];
	/** Text for the bottom-row ticker (alerts, and a notice when there is no live data). Empty if none. */
	char ticker[TICKER_LEN];

	const Platform *platform(int number) const;
};

// ---------- Display rules (keep in step with src/lib/display.ts and +page.svelte) ----------

/** Without a successful fetch for this long, the board is marked stale. */
constexpr int STALE_AFTER_S = 120;
/** Without a successful fetch for this long, countdowns can't be trusted: show "no data". */
constexpr int NO_DATA_AFTER_S = 600;
/** Minutes late before the "+N" hint is shown. */
constexpr int LATE_HINT_MIN = 2;

/** Whole minutes until departure; "Now" when <= 0. */
int minutesUntil(const Departure &d, int64_t now);
/** Still worth showing at `now` (trims departed trains between polls). */
bool isUpcoming(const Departure &d, int64_t now);
/** Whole minutes behind schedule. */
int lateBy(const Departure &d);

// ---------- Parsing ----------

/** ArduinoJson filter that keeps only the fields the sign uses (drops the large `stops` arrays). */
const JsonDocument &boardFilter();

/** Fills `out` from a parsed /api/board response. False if it isn't a board (e.g. an error body). */
bool boardFromJson(JsonVariantConst root, Board &out);

/** Parses an /api/board response from anything ArduinoJson can read (Stream, string, ...). */
template <typename TInput> bool parseBoard(TInput &&input, Board &out) {
	JsonDocument doc;
	if (deserializeJson(doc, input, DeserializationOption::Filter(boardFilter()))) return false;
	return boardFromJson(doc, out);
}

/**
 * Copies UTF-8 text as the printable ASCII the sign's font can draw: typographic
 * punctuation is replaced, other non-ASCII becomes "?", and whitespace runs
 * (including newlines) collapse to one space. Returns the length written.
 */
size_t foldToAscii(const char *utf8, char *out, size_t cap);

} // namespace sign
