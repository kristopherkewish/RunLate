// The LED panels: copies frames to them and keeps their current draw within the power supply.
#pragma once

#include "frame.h"

namespace display {

/** Starts the panels, blank. False if the panel driver couldn't start. */
bool begin();

/**
 * Shows the frame at the given brightness, or dimmer if the frame lights so
 * many pixels that the power supply couldn't keep up.
 */
void show(const sign::Frame &frame, uint8_t brightnessPercent);

} // namespace display
