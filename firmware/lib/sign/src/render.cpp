#include "render.h"

#include <stdio.h>
#include <string.h>

#include "font5x7.h"

namespace sign {

namespace {

// Amber on black, like the old platform screens. Keep lit areas small: the
// panels' power supply is sized for text, not for filled shapes.
constexpr uint16_t AMBER = rgb565(0xFF, 0xB0, 0x00);
constexpr uint16_t AMBER_DIM = rgb565(0x70, 0x4C, 0x00);
constexpr uint16_t ORANGE = rgb565(0xFF, 0x50, 0x00);
constexpr uint16_t RED = rgb565(0xFF, 0x00, 0x00);
constexpr uint16_t GREEN = rgb565(0x00, 0xFF, 0x00);
constexpr uint16_t BLUE = rgb565(0x00, 0x00, 0xFF);
constexpr uint16_t GREY = rgb565(0x50, 0x50, 0x50);

constexpr int CHAR_W = 6;
constexpr int ROW_H = 8;
constexpr int ROWS = Frame::H / ROW_H;

// Columns of a departure row.
constexpr int MARKER_X = 6;
constexpr int MARKER_W = 2;
constexpr int DEST_X = 10;
/** Space between the destination, the late hint and the countdown. */
constexpr int GAP = 4;

constexpr int TICKER_PX_PER_S = 48;
constexpr int TICKER_HOLD_MS = 2000;

int textWidth(const char *s) {
	int n = (int)strlen(s);
	return n ? n * CHAR_W - 1 : 0;
}

void drawChar(Frame &f, int x, int y, char c, uint16_t color) {
	if (c < FONT_FIRST || c > FONT_LAST) c = '?';
	const uint8_t *glyph = FONT5X7[c - FONT_FIRST];
	for (int col = 0; col < 5; col++)
		for (int row = 0; row < 8; row++)
			if (glyph[col] & (1 << row)) f.set(x + col, y + row, color);
}

/** Draws at most `maxChars` characters; parts outside the frame are clipped. */
void drawText(Frame &f, int x, int y, const char *s, uint16_t color, int maxChars = INT16_MAX) {
	for (; *s && maxChars > 0 && x < Frame::W; s++, maxChars--, x += CHAR_W)
		if (x > -CHAR_W) drawChar(f, x, y, *s, color);
}

/** Draws text ending just before `right`. Returns the x of its left edge. */
int drawTextRight(Frame &f, int right, int y, const char *s, uint16_t color) {
	int x = right - textWidth(s);
	drawText(f, x, y, s, color);
	return x;
}

void drawTextCentred(Frame &f, int y, const char *s, uint16_t color) {
	int width = textWidth(s);
	drawText(f, width < Frame::W ? (Frame::W - width) / 2 : 0, y, s, color);
}

void fillRect(Frame &f, int x, int y, int w, int h, uint16_t color) {
	for (int dy = 0; dy < h; dy++)
		for (int dx = 0; dx < w; dx++) f.set(x + dx, y + dy, color);
}

void drawRect(Frame &f, int x, int y, int w, int h, uint16_t color) {
	fillRect(f, x, y, w, 1, color);
	fillRect(f, x, y + h - 1, w, 1, color);
	fillRect(f, x, y, 1, h, color);
	fillRect(f, x + w - 1, y, 1, h, color);
}

/** One departure: line colour marker, destination, late hint, countdown. */
void drawDeparture(Frame &f, int y, const Departure &d, int64_t now) {
	fillRect(f, MARKER_X, y, MARKER_W, 7, d.lineColor);

	int left = Frame::W;
	char num[12];
	if (d.cancelled) {
		left = drawTextRight(f, left, y, "Cancelled", RED);
	} else {
		int mins = minutesUntil(d, now);
		if (mins <= 0) {
			left = drawTextRight(f, left, y, "Now", AMBER);
		} else {
			// "12 min", with a narrow space to leave room for the destination.
			left = drawTextRight(f, left, y, "min", AMBER);
			snprintf(num, sizeof num, "%d", mins);
			left = drawTextRight(f, left - 3, y, num, AMBER);
		}
		int late = lateBy(d);
		if (late >= LATE_HINT_MIN) {
			snprintf(num, sizeof num, "+%d", late);
			left = drawTextRight(f, left - GAP, y, num, ORANGE);
		}
	}

	// Whole characters only: a destination that doesn't fit is cut short.
	int room = left - GAP - DEST_X;
	drawText(f, DEST_X, y, d.destination, d.cancelled ? AMBER_DIM : AMBER, (room + 1) / CHAR_W);
}

/** One platform's share of the screen: `rows` text rows starting at `row`. */
void drawPlatform(Frame &f, int row, int rows, int number, const Platform *p, int64_t now) {
	if (rows <= 0) return;
	char label[4];
	snprintf(label, sizeof label, "%d", number);
	drawText(f, 0, row * ROW_H, label, AMBER, 1);

	int shown = 0;
	for (int i = 0; p && i < p->count && shown < rows; i++) {
		if (!isUpcoming(p->departures[i], now)) continue;
		drawDeparture(f, (row + shown) * ROW_H, p->departures[i], now);
		shown++;
	}
	if (!shown) drawText(f, DEST_X, row * ROW_H, "No departures", AMBER_DIM);
}

/**
 * Text that fits is drawn still. Longer text holds at its start so it can be
 * read, scrolls to its end, holds, then repeats (like the web app's ticker).
 */
void drawTicker(Frame &f, int y, const char *text, uint16_t color, uint32_t ms) {
	int overflow = textWidth(text) - Frame::W;
	int offset = 0;
	if (overflow > 0) {
		uint32_t scrollMs = (uint32_t)overflow * 1000 / TICKER_PX_PER_S;
		uint32_t t = ms % (scrollMs + 2 * TICKER_HOLD_MS);
		if (t >= TICKER_HOLD_MS + scrollMs) offset = overflow;
		else if (t > TICKER_HOLD_MS) offset = (int)((t - TICKER_HOLD_MS) * TICKER_PX_PER_S / 1000);
	}
	// Skip the characters that have scrolled off the left edge.
	int skip = offset / CHAR_W;
	if (skip < (int)strlen(text)) drawText(f, skip * CHAR_W - offset, y, text + skip, color);
}

} // namespace

void drawBoard(Frame &f, const Board &board, const View &view, int64_t now, int ageSec,
			   uint32_t ms) {
	f.clear();

	int rows = ROWS;
	int statusY = (ROWS - 1) * ROW_H;
	if (ageSec > STALE_AFTER_S) {
		char msg[32];
		snprintf(msg, sizeof msg, "No connection %d min", ageSec / 60);
		drawText(f, 0, statusY, msg, RED);
		rows--;
	} else if (board.ticker[0]) {
		drawTicker(f, statusY, board.ticker, ORANGE, ms);
		rows--;
	}

	int count = view.platforms[1] ? 2 : 1;
	for (int i = 0; i < count; i++) {
		int first = i * ROWS / count;
		int end = (i + 1) * ROWS / count;
		if (end > rows) end = rows;
		int number = view.platforms[i];
		drawPlatform(f, first, end - first, number, board.platform(number), now);
	}
}

void drawNotice(Frame &f, const char *line1, const char *line2, const char *line3) {
	f.clear();
	const char *lines[] = {line1, line2, line3};
	int count = 0;
	for (const char *line : lines)
		if (*line) count++;
	// Rows are spaced 1.5 text rows apart and centred as a block.
	const int pitch = ROW_H * 3 / 2;
	int y = (Frame::H - (count * pitch - pitch + ROW_H)) / 2;
	for (const char *line : lines) {
		if (!*line) continue;
		drawTextCentred(f, y, line, AMBER);
		y += pitch;
	}
}

void drawTestPattern(Frame &f) {
	f.clear();
	const int w = Frame::W / 2;
	const int h = Frame::H / 2;
	const char *labels[2][2] = {{"TL", "TR"}, {"BL", "BR"}};
	for (int r = 0; r < 2; r++) {
		for (int c = 0; c < 2; c++) {
			int x = c * w;
			int y = r * h;
			drawRect(f, x, y, w, h, GREY);
			drawText(f, x + (w - textWidth("TL")) / 2, y + 5, labels[r][c], AMBER);
			int rgbX = x + (w - textWidth("R G B")) / 2;
			drawText(f, rgbX, y + 18, "R", RED);
			drawText(f, rgbX + 2 * CHAR_W, y + 18, "G", GREEN);
			drawText(f, rgbX + 4 * CHAR_W, y + 18, "B", BLUE);
		}
	}
}

} // namespace sign
