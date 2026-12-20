#include "board.h"

#include <stdlib.h>
#include <string.h>

#include "frame.h"

namespace sign {

namespace {

int64_t floorDiv(int64_t a, int64_t b) {
	int64_t q = a / b;
	return (a % b != 0 && (a < 0) != (b < 0)) ? q - 1 : q;
}

/** Decodes one UTF-8 sequence and advances `p`. Malformed input yields U+FFFD. */
uint32_t nextCodepoint(const unsigned char *&p) {
	uint32_t c = *p++;
	if (c < 0x80) return c;
	int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
	if (!extra) return 0xFFFD;
	c &= 0x3F >> extra;
	while (extra--) {
		if ((*p & 0xC0) != 0x80) return 0xFFFD;
		c = (c << 6) | (*p++ & 0x3F);
	}
	return c;
}

const char *asciiFor(uint32_t cp) {
	static const char bullet[] = {BULLET, 0};
	switch (cp) {
	case 0x2018:
	case 0x2019:
		return "'";
	case 0x201C:
	case 0x201D:
		return "\"";
	case 0x2013:
	case 0x2014:
		return "-";
	case 0x2026:
		return "...";
	case 0x00A0:
		return " ";
	case 0x2022:
		return bullet;
	default:
		return "?";
	}
}

/** "#34ACE1" -> RGB565. Anything else gives the web app's fallback grey (#666). */
uint16_t parseHexColor(const char *hex) {
	const uint16_t grey = rgb565(0x66, 0x66, 0x66);
	if (hex[0] != '#' || strlen(hex) != 7) return grey;
	char *end;
	unsigned long v = strtoul(hex + 1, &end, 16);
	if (*end) return grey;
	return rgb565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

/** Appends to a fixed buffer, silently stopping when it is full. */
class TextBuf {
  public:
	TextBuf(char *buf, size_t cap) : buf_(buf), cap_(cap) { buf_[0] = 0; }
	bool empty() const { return len_ == 0; }
	void add(const char *ascii) {
		while (*ascii && len_ + 1 < cap_) buf_[len_++] = *ascii++;
		buf_[len_] = 0;
	}
	void addFolded(const char *utf8) { len_ += foldToAscii(utf8, buf_ + len_, cap_ - len_); }

  private:
	char *buf_;
	size_t cap_;
	size_t len_ = 0;
};

const char TICKER_SEPARATOR[] = {' ', ' ', ' ', BULLET, ' ', ' ', ' ', 0};

} // namespace

const Platform *Board::platform(int number) const {
	for (int i = 0; i < platformCount; i++)
		if (platforms[i].number == number) return &platforms[i];
	return nullptr;
}

int minutesUntil(const Departure &d, int64_t now) {
	return (int)floorDiv(d.estimated - now, 60);
}

bool isUpcoming(const Departure &d, int64_t now) {
	return (d.cancelled ? d.scheduled : d.estimated) >= now - 30;
}

int lateBy(const Departure &d) {
	return (int)floorDiv(d.estimated - d.scheduled, 60);
}

size_t foldToAscii(const char *utf8, char *out, size_t cap) {
	if (!cap) return 0;
	size_t len = 0;
	bool pendingSpace = false;
	const unsigned char *p = (const unsigned char *)utf8;
	while (*p) {
		uint32_t cp = nextCodepoint(p);
		char one[2] = {(char)cp, 0};
		const char *ascii = cp <= ' ' ? " " : cp < 0x7F ? one : asciiFor(cp);
		for (; *ascii; ascii++) {
			if (*ascii == ' ') {
				pendingSpace = len > 0;
				continue;
			}
			if (pendingSpace && len + 1 < cap) out[len++] = ' ';
			pendingSpace = false;
			if (len + 1 < cap) out[len++] = *ascii;
		}
	}
	out[len] = 0;
	return len;
}

const JsonDocument &boardFilter() {
	static JsonDocument filter;
	if (filter.isNull()) {
		deserializeJson(filter, R"({
			"generatedAt": true,
			"live": true,
			"lines": {"*": {"color": true}},
			"platforms": [{
				"platform": true,
				"departures": [{
					"line": true, "destination": true,
					"scheduled": true, "estimated": true, "cancelled": true
				}]
			}],
			"alerts": [{"header": true, "description": true}]
		})");
	}
	return filter;
}

bool boardFromJson(JsonVariantConst root, Board &out) {
	JsonArrayConst platforms = root["platforms"];
	if (platforms.isNull()) return false;

	memset(&out, 0, sizeof out);
	out.generatedAt = root["generatedAt"] | (int64_t)0;

	JsonObjectConst lines = root["lines"];
	for (JsonObjectConst p : platforms) {
		if (out.platformCount == MAX_PLATFORMS) break;
		Platform &plat = out.platforms[out.platformCount++];
		plat.number = p["platform"] | 0;
		for (JsonObjectConst d : p["departures"].as<JsonArrayConst>()) {
			if (plat.count == MAX_DEPARTURES) break;
			Departure &dep = plat.departures[plat.count++];
			foldToAscii(d["destination"] | "", dep.destination, DEST_LEN);
			dep.scheduled = d["scheduled"] | (int64_t)0;
			dep.estimated = d["estimated"] | (int64_t)0;
			dep.cancelled = d["cancelled"] | false;
			dep.lineColor = parseHexColor(lines[d["line"] | ""]["color"] | "");
		}
	}

	// Same order and wording as the web app's banners: the live-data notice,
	// then each alert as "header: description".
	TextBuf ticker(out.ticker, TICKER_LEN);
	if (!(root["live"] | false)) ticker.add("Live data unavailable - showing timetabled times");
	for (JsonObjectConst a : root["alerts"].as<JsonArrayConst>()) {
		const char *header = a["header"] | "";
		const char *description = a["description"] | "";
		if (!ticker.empty()) ticker.add(TICKER_SEPARATOR);
		ticker.addFolded(header);
		if (*description) {
			ticker.add(": ");
			ticker.addFolded(description);
		}
	}
	return true;
}

} // namespace sign
