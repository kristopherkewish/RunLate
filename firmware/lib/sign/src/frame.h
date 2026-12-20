// Off-screen image of the whole sign. The renderer draws into a Frame; the
// firmware copies it to the LED panels.
#pragma once

#include <stdint.h>
#include <string.h>

namespace sign {

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
	return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

struct Frame {
	static constexpr int W = 128;
	static constexpr int H = 64;

	/** RGB565, row by row from the top-left. */
	uint16_t px[W * H];

	void clear() { memset(px, 0, sizeof px); }

	void set(int x, int y, uint16_t color) {
		if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) px[y * W + x] = color;
	}
};

} // namespace sign
