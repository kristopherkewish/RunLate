// Draws the sign's screens into a Frame. Layout: 8 text rows of 21 characters
// (5x7 font in 6x8 cells), amber on black.
#pragma once

#include "board.h"
#include "frame.h"

namespace sign {

/** Platforms shown together, top to bottom. Use 0 for an unused slot. */
struct View {
	uint8_t platforms[2];
};

/**
 * The departures screen. Each platform in the view gets an equal share of the
 * rows: platform number, line colour, destination and countdown. The bottom row
 * becomes a status row when there are alerts or the data is stale.
 *
 * @param now     current time, epoch seconds
 * @param ageSec  seconds since the board was last fetched successfully
 * @param ms      free-running milliseconds, drives the ticker scroll
 */
void drawBoard(Frame &f, const Board &board, const View &view, int64_t now, int ageSec,
			   uint32_t ms);

/** Up to three centred lines of text, for start-up and "no data". Lines may be empty. */
void drawNotice(Frame &f, const char *line1, const char *line2, const char *line3);

/**
 * Panel check for a 2 x 2 grid: every panel is outlined and labelled with its
 * position (TL, TR, BL, BR), and the letters R, G and B are drawn in their own
 * colours. A swapped, rotated or mirrored panel, or swapped colour channels,
 * shows up as a wrong or unreadable label.
 */
void drawTestPattern(Frame &f);

} // namespace sign
