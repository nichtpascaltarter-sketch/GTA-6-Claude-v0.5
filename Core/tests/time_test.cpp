#include "bl/time.h"
#include "test.h"

using namespace bl;

static bool same(const DateTime& t, Date d, i32 h, i32 m) { return t.date == d && t.hour == h && t.minute == m; }

BL_TEST(time_calendar) {
    BL_EXPECT(daysFromDate({1970, 1, 1}) == 0 && daysFromDate({2000, 3, 1}) == 11017 && daysFromDate({1969, 12, 31}) == -1);
    for (i64 d = -200000; d < 200000; d += 37) BL_EXPECT(daysFromDate(dateFromDays(d)) == d);
    BL_EXPECT(isLeapYear(2028) && !isLeapYear(2100) && isLeapYear(2000) && daysInMonth(2028, 2) == 29 && daysInMonth(2027, 2) == 28);
    BL_EXPECT(dayOfYear({2028, 12, 31}) == 366 && dayOfYear({2027, 1, 1}) == 1);
    BL_EXPECT(weekday({2026, 12, 24}) == 4 && weekday({2027, 7, 4}) == 0);   // a Thursday, a Sunday
    BL_EXPECT(seasonOf({2027, 12, 1}) == Season::Winter && seasonOf({2027, 9, 1}) == Season::Autumn);
}

BL_TEST(time_eastern) {
    // 2027: daylight saving from 14 March 2:00 to 7 November 2:00
    const double spring = unixFromUtc({{2027, 3, 14}, 7, 0, 0.0}), autumn = unixFromUtc({{2027, 11, 7}, 6, 0, 0.0});
    BL_EXPECT(same(easternFromUnix(spring - 60.0), {2027, 3, 14}, 1, 59) && same(easternFromUnix(spring), {2027, 3, 14}, 3, 0));
    BL_EXPECT(same(easternFromUnix(autumn - 60.0), {2027, 11, 7}, 1, 59) && same(easternFromUnix(autumn), {2027, 11, 7}, 1, 0));
    // the wall clock back to the moment, also for the hour that is missing and the one that comes twice
    BL_NEAR(unixFromEastern({{2027, 7, 1}, 12, 0, 0.0}), unixFromUtc({{2027, 7, 1}, 16, 0, 0.0}), 0.0);
    BL_NEAR(unixFromEastern({{2027, 1, 1}, 12, 0, 0.0}), unixFromUtc({{2027, 1, 1}, 17, 0, 0.0}), 0.0);
    BL_NEAR(unixFromEastern({{2027, 11, 7}, 1, 30, 0.0}), autumn - 1800.0, 0.0);
    BL_NEAR(unixFromEastern({{2027, 3, 14}, 2, 30, 0.0}), spring + 1800.0, 0.0);
    for (double t = spring - 3.0e7; t < spring + 3.0e7; t += 86400.0 * 3.3) BL_NEAR(unixFromUtc(easternFromUnix(t)) - easternOffset(t), t, 1e-3);
    // New Year's Eve in the city, already January in UTC
    BL_EXPECT(same(easternFromUnix(unixFromUtc({{2028, 1, 1}, 4, 30, 0.0})), {2027, 12, 31}, 23, 30));
}

BL_TEST(time_game_clock) {
    GameClock c;
    c.unix = unixFromEastern({{2026, 10, 9}, 22, 0, 0.0});
    c.advance(60.0);   // a real minute is half an hour in the game
    BL_EXPECT(same(easternFromUnix(c.unix), {2026, 10, 9}, 22, 30));
    c.skipTo(6, 15);
    BL_EXPECT(same(easternFromUnix(c.unix), {2026, 10, 10}, 6, 15));
    c.skipTo(6, 15);
    BL_EXPECT(same(easternFromUnix(c.unix), {2026, 10, 11}, 6, 15));
    c.speed = 0.0;
    const double before = c.unix;
    c.advance(100.0);
    c.advance(-5.0);
    BL_NEAR(c.unix, before, 0.0);
}

BL_TEST(times_as_text) {
    bl::DateTime t;
    BL_EXPECT(bl::readDateTime("2026-10-20 22:30", t));
    BL_EXPECT(t.date == (bl::Date{2026, 10, 20}) && t.hour == 22 && t.minute == 30 && t.second == 0.0);
    BL_EXPECT(bl::writeDateTime(t) == "2026-10-20 22:30");
    BL_EXPECT(bl::readDateTime("2028-02-29", t) && t.hour == 0 && t.date.day == 29);
    BL_EXPECT(bl::readDateTime("2026-01-02 03:04:05", t) && t.second == 5.0);
    BL_EXPECT(bl::writeDateTime(t) == "2026-01-02 03:04");
    const bl::DateTime before = t;
    for (const char* no : {"", "2026-10-20 24:00", "2026-10-20 22:60", "2026-13-01", "2026-00-10", "2026-02-29", "2026-04-31 10:00",
                           "2026-10-00", "2026-10-20T22:30", "2026-10-20 22:3", "26-10-20 22:30", "2026-10-20 22:30:60", "2026/10/20", " 2026-10-20",
                           "2026-10-20 22:30 ", "-026-10-20", "2026-1a-20"}) {
        BL_EXPECT(!bl::readDateTime(no, t));
    }
    BL_EXPECT(t.date == before.date && t.hour == before.hour);   // (a wrong text changes nothing)
}
