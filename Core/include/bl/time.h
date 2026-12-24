// Calendar and clock. Moments are seconds since 1970-01-01 00:00 UTC ("unix"); both cities show US Eastern time, with
// daylight saving from the second Sunday of March to the first Sunday of November (the rule since 2007).
#pragma once
#include "bl/base.h"

namespace bl {

struct Date {
    i32 year = 2026, month = 1, day = 1;   // month 1 to 12, day 1 to 31
    friend constexpr bool operator==(const Date& a, const Date& b) { return a.year == b.year && a.month == b.month && a.day == b.day; }
};
struct DateTime {
    Date date;
    i32 hour = 0, minute = 0;
    double second = 0.0;
};

// Days since 1970-01-01 in the Gregorian calendar, and back
i64 daysFromDate(const Date& d);
Date dateFromDays(i64 days);
bool isLeapYear(i32 year);
i32 daysInMonth(i32 year, i32 month);
i32 dayOfYear(const Date& d);   // 1 to 366
i32 weekday(const Date& d);     // 0 Sunday to 6 Saturday

double unixFromUtc(const DateTime& t);
DateTime utcFromUnix(double unix);

// Eastern time's distance from UTC in seconds: -18000 (EST) or -14400 (EDT)
double easternOffset(double unix);
DateTime easternFromUnix(double unix);
// The hour that does not exist in March counts as the one after it; of the two in November the first is meant
double unixFromEastern(const DateTime& t);

// Seconds since midnight on the clock on the wall, 0 to 86400
double secondsOfDay(const DateTime& t);

// "2026-10-20 22:30", also with seconds or the date alone. False when the text is anything else or no real time.
bool readDateTime(std::string_view text, DateTime& t);
std::string writeDateTime(const DateTime& t);   // to the minute, for every year from 0 to 9999

// Seasons for looks and shops: the meteorological ones, whole months
enum class Season : u8 { Winter = 0, Spring, Summer, Autumn };
Season seasonOf(const Date& d);

// The game's clock: a day lasts 48 minutes at the usual speed
struct GameClock {
    static constexpr double kUsualSpeed = 30.0;
    double unix = 0.0;
    double speed = kUsualSpeed;   // game seconds in a real second; 0 stands still
    void advance(double realSeconds) { unix += std::max(0.0, realSeconds) * speed; }
    // Goes forward to the next time the clock on the wall shows this time
    void skipTo(i32 hour, i32 minute);
};

}  // namespace bl
