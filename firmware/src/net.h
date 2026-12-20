// Wi-Fi, clock and the background task that polls the Worker for the board.
// Nothing here blocks the caller: the display keeps running while the network is slow or down.
#pragma once

#include <stdint.h>

#include "board.h"

namespace net {

struct Status {
	/** Counts successful fetches; 0 until the first one. */
	uint32_t version = 0;
	/** When the latest board arrived, in seconds since power-on. */
	uint32_t fetchedAt = 0;
	/** What's wrong, in a few words for the screen. Empty when all is well. */
	char problem[24] = "";
};

/** Joins Wi-Fi, starts the clock sync and the fetch task. */
void begin();

/** Updates `status`, and `board` too if a newer one has arrived since `status.version`. */
void read(sign::Board &board, Status &status);

/** Seconds since power-on. */
uint32_t uptime();

/** Wall-clock time in epoch seconds, or 0 until the clock has synced. */
int64_t clockTime();

} // namespace net
