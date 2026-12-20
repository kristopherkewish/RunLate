#include "net.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <esp_timer.h>

#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copy include/secrets.example.h to include/secrets.h and fill in your Wi-Fi details"
#endif

namespace net {

namespace {

constexpr uint32_t WIFI_RETRY_MS = 30000;
/** Any time before this means the clock hasn't been set yet (2023-11-14). */
constexpr int64_t CLOCK_VALID_AFTER = 1700000000;

SemaphoreHandle_t lock;
// Guarded by `lock`.
sign::Board latest;
Status current;

void setProblem(const char *text) {
	xSemaphoreTake(lock, portMAX_DELAY);
	bool changed = strcmp(current.problem, text) != 0;
	strlcpy(current.problem, text, sizeof current.problem);
	xSemaphoreGive(lock);
	if (changed && *text) Serial.printf("net: %s\n", text);
}

void publish(const sign::Board &board) {
	xSemaphoreTake(lock, portMAX_DELAY);
	latest = board;
	current.version++;
	current.fetchedAt = uptime();
	current.problem[0] = 0;
	bool first = current.version == 1;
	xSemaphoreGive(lock);
	if (first) Serial.println("net: first board received");
}

/** Fetches and parses the board. On failure returns false and describes it in `problem`. */
bool fetchBoard(sign::Board &out, char *problem, size_t cap) {
	NetworkClientSecure client;
	client.useBuiltinCACertBundle();
	client.setHandshakeTimeout(config::HTTP_TIMEOUT_MS / 1000);

	HTTPClient http;
	// HTTP/1.0 rules out chunked encoding, so the body can be parsed straight off the socket.
	http.useHTTP10(true);
	http.setConnectTimeout(config::HTTP_TIMEOUT_MS);
	http.setTimeout(config::HTTP_TIMEOUT_MS);
	if (!http.begin(client, config::BOARD_URL)) {
		strlcpy(problem, "Bad server address", cap);
		return false;
	}

	bool ok = false;
	int code = http.GET();
	if (code < 0) strlcpy(problem, "Can't reach server", cap);
	else if (code != HTTP_CODE_OK) snprintf(problem, cap, "Server error %d", code);
	else if (!sign::parseBoard(http.getStream(), out)) strlcpy(problem, "Bad server reply", cap);
	else ok = true;
	http.end();
	return ok;
}

/** Over-the-air updates (pio run -e ota -t upload), if a password is set in secrets.h. */
void startUpdates() {
	if (!OTA_PASSWORD[0]) return;
	ArduinoOTA.setHostname(config::HOSTNAME);
	ArduinoOTA.setPassword(OTA_PASSWORD);
	// An upload keeps the fetch task busy for longer than the watchdog allows.
	ArduinoOTA.onProgress([](unsigned, unsigned) { esp_task_wdt_reset(); });
	ArduinoOTA.begin();
}

void fetchTask(void *) {
	// Parsed here first, so a failed fetch never disturbs the board on screen.
	static sign::Board incoming;
	esp_task_wdt_add(nullptr);

	bool updatesStarted = false;
	bool connected = false;
	uint32_t wifiStartedAt = millis();
	uint32_t failures = 0;
	uint32_t lastFetchAt = 0;
	uint32_t interval = 0;

	for (;;) {
		esp_task_wdt_reset();
		vTaskDelay(pdMS_TO_TICKS(250));

		if (WiFi.status() != WL_CONNECTED) {
			connected = false;
			setProblem("No Wi-Fi");
			// The Wi-Fi stack reconnects by itself; this is the fallback if it gives up.
			if (millis() - wifiStartedAt >= WIFI_RETRY_MS) {
				WiFi.disconnect();
				WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
				wifiStartedAt = millis();
			}
			continue;
		}
		if (!connected) {
			connected = true;
			wifiStartedAt = millis();
			interval = 0; // Wi-Fi is back: fetch straight away
			Serial.printf("net: Wi-Fi connected, %s\n", WiFi.localIP().toString().c_str());
			if (!updatesStarted) startUpdates();
			updatesStarted = true;
		}
		ArduinoOTA.handle();
		if (millis() - lastFetchAt < interval) continue;

		char problem[sizeof current.problem];
		if (fetchBoard(incoming, problem, sizeof problem)) {
			failures = 0;
			publish(incoming);
		} else {
			failures++;
			setProblem(problem);
		}
		// 30 s normally and after a first failure, then 60 s, then 120 s.
		uint32_t seconds = config::POLL_INTERVAL_S;
		for (uint32_t i = 1; i < failures && seconds < config::MAX_RETRY_INTERVAL_S; i++)
			seconds *= 2;
		if (seconds > config::MAX_RETRY_INTERVAL_S) seconds = config::MAX_RETRY_INTERVAL_S;
		interval = seconds * 1000;
		lastFetchAt = millis();
	}
}

} // namespace

void begin() {
	lock = xSemaphoreCreateMutex();

	WiFi.mode(WIFI_STA);
	WiFi.setHostname(config::HOSTNAME);
	WiFi.setAutoReconnect(true);
	WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
	configTzTime(config::TIME_ZONE, "pool.ntp.org", "time.google.com");

	// Core 0, away from the display loop on core 1.
	xTaskCreatePinnedToCore(fetchTask, "fetch", 16384, nullptr, 1, nullptr, 0);
}

void read(sign::Board &board, Status &status) {
	xSemaphoreTake(lock, portMAX_DELAY);
	if (current.version != status.version) board = latest;
	status = current;
	xSemaphoreGive(lock);
}

uint32_t uptime() {
	return (uint32_t)(esp_timer_get_time() / 1000000);
}

int64_t clockTime() {
	int64_t t = time(nullptr);
	return t > CLOCK_VALID_AFTER ? t : 0;
}

} // namespace net
