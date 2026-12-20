// RunLate LED sign: shows the Footscray departures board from the RunLate
// Worker on a 128 x 64 HUB75 panel grid. See ../README.md.
//
// This file is the display loop (core 1): buttons, picking the screen, and
// drawing it about 50 times a second. Fetching runs separately in net.cpp.
#include <Arduino.h>
#include <Preferences.h>
#include <esp_task_wdt.h>

#include "config.h"
#include "display.h"
#include "net.h"
#include "render.h"

namespace {

constexpr uint32_t FRAME_MS = 20;
constexpr uint32_t LONG_PRESS_MS = 1500;
constexpr uint32_t DEBOUNCE_MS = 30;

constexpr uint8_t VIEW_COUNT = sizeof config::VIEWS / sizeof config::VIEWS[0];
constexpr uint8_t BRIGHTNESS_COUNT =
	sizeof config::BRIGHTNESS_PERCENT / sizeof config::BRIGHTNESS_PERCENT[0];

/** A push button to ground. Reports a short press on release, a long press while still held. */
class Button {
  public:
	enum Event { NONE, SHORT_PRESS, LONG_PRESS };

	explicit Button(int pin) : pin_(pin) {}

	void begin() { pinMode(pin_, INPUT_PULLUP); }

	Event poll(uint32_t ms) {
		bool down = digitalRead(pin_) == LOW;
		Event event = NONE;
		if (down && !down_) {
			since_ = ms;
			longSent_ = false;
		} else if (down && !longSent_ && ms - since_ >= LONG_PRESS_MS) {
			longSent_ = true;
			event = LONG_PRESS;
		} else if (!down && down_ && !longSent_ && ms - since_ >= DEBOUNCE_MS) {
			event = SHORT_PRESS;
		}
		down_ = down;
		return event;
	}

  private:
	int pin_;
	bool down_ = false;
	bool longSent_ = false;
	uint32_t since_ = 0;
};

Button upButton(config::BUTTON_UP_PIN);
Button downButton(config::BUTTON_DOWN_PIN);
Preferences prefs;

sign::Frame frame;
sign::Board board;
net::Status status;

uint8_t viewIndex;
uint8_t brightnessIndex;
bool testPattern;

/** UP: next view (hold: panel test pattern on/off). DOWN: next brightness level. */
void handleButtons(uint32_t ms) {
	switch (upButton.poll(ms)) {
	case Button::SHORT_PRESS:
		viewIndex = (viewIndex + 1) % VIEW_COUNT;
		prefs.putUChar("view", viewIndex);
		break;
	case Button::LONG_PRESS:
		testPattern = !testPattern;
		break;
	default:
		break;
	}
	if (downButton.poll(ms) == Button::SHORT_PRESS) {
		brightnessIndex = (brightnessIndex + 1) % BRIGHTNESS_COUNT;
		prefs.putUChar("bright", brightnessIndex);
	}
}

bool isNight() {
	time_t t = net::clockTime();
	if (!t) return false;
	struct tm local;
	localtime_r(&t, &local);
	int start = config::NIGHT_START_HOUR;
	int end = config::NIGHT_END_HOUR;
	return start <= end ? (local.tm_hour >= start && local.tm_hour < end)
						: (local.tm_hour >= start || local.tm_hour < end);
}

uint8_t brightnessPercent() {
	uint8_t percent = config::BRIGHTNESS_PERCENT[brightnessIndex];
	if (isNight() && percent > config::NIGHT_BRIGHTNESS_PERCENT)
		percent = config::NIGHT_BRIGHTNESS_PERCENT;
	return percent;
}

void draw(uint32_t ms) {
	if (testPattern) {
		sign::drawTestPattern(frame);
		return;
	}
	if (!status.version) {
		sign::drawNotice(frame, "RunLate", status.problem[0] ? status.problem : "Loading departures",
						 "");
		return;
	}

	uint32_t age = net::uptime() - status.fetchedAt;
	if (age > sign::NO_DATA_AFTER_S) {
		char since[24];
		if (age < 2 * 3600) snprintf(since, sizeof since, "Last update %u min", (unsigned)(age / 60));
		else snprintf(since, sizeof since, "Last update %u h", (unsigned)(age / 3600));
		sign::drawNotice(frame, "No data", status.problem, since);
		return;
	}

	// Until the clock has synced, the board's own timestamp is a good enough clock.
	int64_t now = net::clockTime();
	if (!now) now = board.generatedAt + age;
	sign::drawBoard(frame, board, config::VIEWS[viewIndex], now, (int)age, ms);
}

} // namespace

void setup() {
	Serial.begin(115200);

	esp_task_wdt_config_t watchdog = {};
	watchdog.timeout_ms = config::WATCHDOG_TIMEOUT_S * 1000;
	watchdog.trigger_panic = true;
	esp_task_wdt_reconfigure(&watchdog);
	esp_task_wdt_add(nullptr);

	upButton.begin();
	downButton.begin();
	prefs.begin("sign");
	viewIndex = prefs.getUChar("view", 0) % VIEW_COUNT;
	brightnessIndex = prefs.getUChar("bright", config::DEFAULT_BRIGHTNESS) % BRIGHTNESS_COUNT;

	if (!display::begin()) {
		Serial.println("display: panel driver failed to start, restarting");
		delay(5000);
		ESP.restart();
	}
	net::begin();
}

void loop() {
	esp_task_wdt_reset();
	uint32_t ms = millis();
	handleButtons(ms);
	net::read(board, status);
	draw(ms);
	display::show(frame, brightnessPercent());
	delay(FRAME_MS);
}
