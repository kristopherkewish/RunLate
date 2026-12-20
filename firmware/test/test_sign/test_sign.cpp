// Run with: pio test -e native   (from the firmware/ directory)
#include <unity.h>

#include <string.h>

#include <fstream>
#include <string>

#include "board.h"
#include "frame.h"

using namespace sign;

static Board board;

void setUp() {}
void tearDown() {}

static Departure departure(int64_t scheduled, int64_t estimated, bool cancelled = false) {
	Departure d = {};
	d.scheduled = scheduled;
	d.estimated = estimated;
	d.cancelled = cancelled;
	return d;
}

static std::string bullet() {
	return std::string("   ") + BULLET + "   ";
}

// ---------- Display rules (must agree with src/lib/display.ts) ----------

static void test_minutes_round_down() {
	const int64_t now = 1000000;
	TEST_ASSERT_EQUAL(0, minutesUntil(departure(0, now + 59), now));
	TEST_ASSERT_EQUAL(1, minutesUntil(departure(0, now + 60), now));
	TEST_ASSERT_EQUAL(1, minutesUntil(departure(0, now + 119), now));
	// Just departed: still "Now" (<= 0), not rounded up towards zero.
	TEST_ASSERT_EQUAL(-1, minutesUntil(departure(0, now - 1), now));
}

static void test_departed_trains_drop_after_30s() {
	const int64_t now = 1000000;
	TEST_ASSERT_TRUE(isUpcoming(departure(0, now - 30), now));
	TEST_ASSERT_FALSE(isUpcoming(departure(0, now - 31), now));
}

static void test_cancelled_trains_stay_until_scheduled_time() {
	const int64_t now = 1000000;
	// The estimate of a cancelled train is meaningless; its scheduled time decides.
	TEST_ASSERT_TRUE(isUpcoming(departure(now + 300, now - 600, true), now));
	TEST_ASSERT_FALSE(isUpcoming(departure(now - 31, now + 600, true), now));
}

static void test_late_by_rounds_down() {
	TEST_ASSERT_EQUAL(0, lateBy(departure(1000, 1059)));
	TEST_ASSERT_EQUAL(1, lateBy(departure(1000, 1119)));
	TEST_ASSERT_EQUAL(2, lateBy(departure(1000, 1120)));
	// Running early is never "late".
	TEST_ASSERT_EQUAL(-1, lateBy(departure(1000, 970)));
}

// ---------- Parsing ----------

static void test_parses_sample_board() {
	std::ifstream file("../hardware/sample-board.json");
	TEST_ASSERT_TRUE_MESSAGE(file.good(), "run from the firmware/ directory");
	TEST_ASSERT_TRUE(parseBoard(file, board));

	TEST_ASSERT_EQUAL(1794134110, board.generatedAt);
	TEST_ASSERT_EQUAL(5, board.platformCount);
	const int numbers[] = {1, 2, 5, 6, 4};
	for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL(numbers[i], board.platforms[i].number);

	const Platform *p1 = board.platform(1);
	TEST_ASSERT_NOT_NULL(p1);
	TEST_ASSERT_EQUAL(14, p1->count);
	const Departure &first = p1->departures[0];
	TEST_ASSERT_EQUAL_STRING("East Pakenham", first.destination);
	TEST_ASSERT_EQUAL(1794134460, first.scheduled);
	TEST_ASSERT_EQUAL(1794134460, first.estimated);
	TEST_ASSERT_FALSE(first.cancelled);
	// Sunbury line, #34ACE1.
	TEST_ASSERT_EQUAL_HEX16(rgb565(0x34, 0xAC, 0xE1), first.lineColor);

	int cancelled = 0;
	for (int i = 0; i < p1->count; i++) cancelled += p1->departures[i].cancelled;
	TEST_ASSERT_EQUAL(1, cancelled);

	// Live board without alerts: nothing for the ticker.
	TEST_ASSERT_EQUAL_STRING("", board.ticker);
	TEST_ASSERT_NULL(board.platform(3));
}

static void test_rejects_error_body() {
	TEST_ASSERT_FALSE(parseBoard(R"({"error":"timetable missing"})", board));
	TEST_ASSERT_FALSE(parseBoard("<html>502 Bad Gateway</html>", board));
}

static void test_unknown_line_gets_fallback_colour() {
	TEST_ASSERT_TRUE(parseBoard(R"({"live":true,"lines":{},"alerts":[],"platforms":[
		{"platform":1,"departures":[{"line":"XYZ","destination":"Nowhere",
		"scheduled":1,"estimated":1,"cancelled":false}]}]})",
								board));
	TEST_ASSERT_EQUAL_HEX16(rgb565(0x66, 0x66, 0x66), board.platforms[0].departures[0].lineColor);
}

static void test_ticker_joins_alerts_like_the_web_app() {
	TEST_ASSERT_TRUE(parseBoard(R"({"live":true,"platforms":[],"alerts":[
		{"header":"Buses replace trains","description":"Newport to Werribee"},
		{"header":"Lift out of order","description":""}]})",
								board));
	std::string expected =
		"Buses replace trains: Newport to Werribee" + bullet() + "Lift out of order";
	TEST_ASSERT_EQUAL_STRING(expected.c_str(), board.ticker);
}

static void test_ticker_says_when_there_is_no_live_data() {
	TEST_ASSERT_TRUE(parseBoard(
		R"({"live":false,"platforms":[],"alerts":[{"header":"Delays","description":""}]})", board));
	std::string expected = "Live data unavailable - showing timetabled times" + bullet() + "Delays";
	TEST_ASSERT_EQUAL_STRING(expected.c_str(), board.ticker);
}

static void test_text_is_folded_to_what_the_font_can_draw() {
	char out[64];
	foldToAscii("  Don\xE2\x80\x99t  travel \xE2\x80\x94\nuse \xE2\x80\x9C" "bus\xE2\x80\x9D caf\xC3\xA9\xE2\x80\xA6 ",
				out, sizeof out);
	TEST_ASSERT_EQUAL_STRING("Don't travel - use \"bus\" caf?...", out);
}

static void test_long_alerts_are_cut_to_fit() {
	std::string json = R"({"live":true,"platforms":[],"alerts":[{"header":")" +
					   std::string(3 * TICKER_LEN, 'x') + R"(","description":"more"}]})";
	TEST_ASSERT_TRUE(parseBoard(json, board));
	TEST_ASSERT_EQUAL(TICKER_LEN - 1, strlen(board.ticker));
}

int main() {
	UNITY_BEGIN();
	RUN_TEST(test_minutes_round_down);
	RUN_TEST(test_departed_trains_drop_after_30s);
	RUN_TEST(test_cancelled_trains_stay_until_scheduled_time);
	RUN_TEST(test_late_by_rounds_down);
	RUN_TEST(test_parses_sample_board);
	RUN_TEST(test_rejects_error_body);
	RUN_TEST(test_unknown_line_gets_fallback_colour);
	RUN_TEST(test_ticker_joins_alerts_like_the_web_app);
	RUN_TEST(test_ticker_says_when_there_is_no_live_data);
	RUN_TEST(test_text_is_folded_to_what_the_font_can_draw);
	RUN_TEST(test_long_alerts_are_cut_to_fit);
	return UNITY_END();
}
