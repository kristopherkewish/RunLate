// Draws the sign's screens to image files on a PC, using the same parsing and
// drawing code as the firmware (lib/sign). See "See it on a PC" in ../README.md.
//
//   preview <board.json> <output-dir> [platform [platform]]
#include <stdio.h>
#include <stdlib.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "board.h"
#include "render.h"

using namespace sign;

namespace {

/** Each LED is drawn as a square this many pixels wide, including a 1 px dark gap. */
constexpr int SCALE = 6;

/** Writes the frame as a 24-bit BMP, enlarged so the individual LEDs are visible. */
bool writeImage(const std::filesystem::path &path, const Frame &frame) {
	const int w = Frame::W * SCALE;
	const int h = Frame::H * SCALE;
	const int rowBytes = (w * 3 + 3) & ~3;
	std::vector<uint8_t> file(54 + rowBytes * h, 0);

	auto put32 = [&](int at, uint32_t v) {
		for (int i = 0; i < 4; i++) file[at + i] = (uint8_t)(v >> (8 * i));
	};
	file[0] = 'B';
	file[1] = 'M';
	put32(2, (uint32_t)file.size());
	put32(10, 54); // pixel data offset
	put32(14, 40); // info header size
	put32(18, w);
	put32(22, h);
	file[26] = 1;  // planes
	file[28] = 24; // bits per pixel
	put32(34, rowBytes * h);

	for (int y = 0; y < h; y++) {
		// BMP rows run bottom to top, pixels are blue-green-red.
		uint8_t *row = &file[54 + rowBytes * (h - 1 - y)];
		for (int x = 0; x < w; x++) {
			uint16_t c = frame.px[(y / SCALE) * Frame::W + x / SCALE];
			bool gap = x % SCALE == SCALE - 1 || y % SCALE == SCALE - 1;
			uint8_t unlit = gap ? 8 : 24;
			bool lit = c && !gap;
			row[x * 3 + 0] = lit ? (c & 0x1F) * 255 / 31 : unlit;
			row[x * 3 + 1] = lit ? ((c >> 5) & 0x3F) * 255 / 63 : unlit;
			row[x * 3 + 2] = lit ? (c >> 11) * 255 / 31 : unlit;
		}
	}

	FILE *out = fopen(path.string().c_str(), "wb");
	if (!out) return false;
	bool ok = fwrite(file.data(), 1, file.size(), out) == file.size();
	return fclose(out) == 0 && ok;
}

} // namespace

int main(int argc, char **argv) {
	if (argc < 3) {
		fprintf(stderr, "usage: preview <board.json> <output-dir> [platform [platform]]\n");
		return 1;
	}

	static Board board;
	std::ifstream json(argv[1]);
	if (!json || !parseBoard(json, board)) {
		fprintf(stderr, "%s is not a saved /api/board response\n", argv[1]);
		return 1;
	}
	View view = {{1, 5}};
	if (argc > 3) view = {{(uint8_t)atoi(argv[3]), (uint8_t)(argc > 4 ? atoi(argv[4]) : 0)}};

	std::filesystem::path dir = argv[2];
	std::filesystem::create_directories(dir);

	// The moment the board was built, so a saved board always shows its departures.
	const int64_t now = board.generatedAt;
	// Far enough into the ticker's cycle that long text has started scrolling.
	const uint32_t tickerMs = 8000;

	static Frame frame;
	bool ok = true;
	auto save = [&](const char *name) {
		std::filesystem::path path = dir / name;
		if (writeImage(path, frame)) {
			printf("%s\n", path.string().c_str());
		} else {
			fprintf(stderr, "can't write %s\n", path.string().c_str());
			ok = false;
		}
	};

	drawBoard(frame, board, view, now, 0, 0);
	save("departures.bmp");
	if (board.ticker[0]) {
		drawBoard(frame, board, view, now, 0, tickerMs);
		save("departures-ticker-scrolling.bmp");
	}
	drawBoard(frame, board, view, now + 180, 180, 0);
	save("no-connection.bmp");
	drawTestPattern(frame);
	save("test-pattern.bmp");
	return ok ? 0 : 1;
}
