#include "display.h"

#include "config.h"

using sign::Frame;

static_assert(config::PANEL_WIDTH * config::PANEL_COLS == Frame::W &&
				  config::PANEL_HEIGHT * config::PANEL_ROWS == Frame::H,
			  "the screen layout in lib/sign is drawn for a 128 x 64 sign");

namespace display {

namespace {

constexpr int PANEL_COUNT = config::PANEL_ROWS * config::PANEL_COLS;

MatrixPanel_I2S_DMA *panels;
VirtualMatrixPanel_T<config::PANEL_CHAIN> *grid;
/** What the panels are showing now, so only changed pixels are rewritten. */
Frame shown;
uint8_t brightness;

void setBrightness(uint8_t value) {
	if (value == brightness) return;
	brightness = value;
	panels->setBrightness8(value);
}

/**
 * Highest brightness (0-255) at which this frame stays within the power supply.
 * Current is taken as proportional to the summed channel levels of all pixels,
 * which errs on the high side.
 */
uint8_t powerLimit(const Frame &frame) {
	// Per pixel: 5-bit red and blue doubled plus 6-bit green, so white is 187.
	uint32_t level = 0;
	for (uint16_t c : frame.px) level += ((c >> 11) << 1) + ((c >> 5) & 0x3F) + ((c & 0x1F) << 1);
	float amps = PANEL_COUNT * config::PANEL_FULL_WHITE_AMPS * level / (187.0f * Frame::W * Frame::H);
	float budget = config::SUPPLY_AMPS * config::SUPPLY_HEADROOM;
	return amps <= budget ? 255 : (uint8_t)(255 * budget / amps);
}

} // namespace

bool begin() {
	HUB75_I2S_CFG cfg(config::PANEL_WIDTH, config::PANEL_HEIGHT, PANEL_COUNT, config::HUB75_PINS,
					  config::PANEL_DRIVER);
	cfg.clkphase = config::PANEL_CLOCK_PHASE;

	panels = new MatrixPanel_I2S_DMA(cfg);
	if (!panels->begin()) return false;
	panels->setBrightness8(0);
	panels->clearScreen();

	grid = new VirtualMatrixPanel_T<config::PANEL_CHAIN>(config::PANEL_ROWS, config::PANEL_COLS,
														 config::PANEL_WIDTH, config::PANEL_HEIGHT);
	grid->setDisplay(*panels);
	shown.clear();
	return true;
}

void show(const Frame &frame, uint8_t brightnessPercent) {
	uint8_t limit = powerLimit(frame);
	uint8_t target = (uint8_t)(brightnessPercent * 255 / 100);
	if (target > limit) target = limit;

	// Dim before drawing a brighter frame; brighten only after drawing a darker one.
	if (target < brightness) setBrightness(target);
	for (int i = 0; i < Frame::W * Frame::H; i++) {
		if (frame.px[i] == shown.px[i]) continue;
		grid->drawPixel(i % Frame::W, i / Frame::W, frame.px[i]);
		shown.px[i] = frame.px[i];
	}
	setBrightness(target);
}

} // namespace display
