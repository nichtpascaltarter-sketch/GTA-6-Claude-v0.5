#include "bl/time.h"

namespace bl {

namespace {
constexpr double kDay = 86400.0;

// The n-th Sunday (1 = the first) of a month
Date nthSunday(i32 year, i32 month, i32 n) {
    const i32 first = weekday({year, month, 1});
    return {year, month, 1 + (7 - first) % 7 + 7 * (n - 1)};
}
}  // namespace

// Howard Hinnant's days_from_civil and civil_from_days
i64 daysFromDate(const Date& d) {
    const i64 y = static_cast<i64>(d.year) - (d.month <= 2 ? 1 : 0);
    const i64 era = (y >= 0 ? y : y - 399) / 400;
    const i64 yoe = y - era * 400;
    const i64 doy = (153 * (d.month + (d.month > 2 ? -3 : 9)) + 2) / 5 + d.day - 1;
    const i64 doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

Date dateFromDays(i64 days) {
    const i64 z = days + 719468;
    const i64 era = (z >= 0 ? z : z - 146096) / 146097;
    const i64 doe = z - era * 146097;
    const i64 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const i64 doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const i64 mp = (5 * doy + 2) / 153;
    Date d;
    d.day = static_cast<i32>(doy - (153 * mp + 2) / 5 + 1);
    d.month = static_cast<i32>(mp < 10 ? mp + 3 : mp - 9);
    d.year = static_cast<i32>(yoe + era * 400 + (d.month <= 2 ? 1 : 0));
    return d;
}

bool isLeapYear(i32 year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }

i32 daysInMonth(i32 year, i32 month) {
    static constexpr std::array<i32, 12> kDays = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    return month == 2 && isLeapYear(year) ? 29 : kDays[static_cast<std::size_t>(month - 1)];
}

i32 dayOfYear(const Date& d) { return static_cast<i32>(daysFromDate(d) - daysFromDate({d.year, 1, 1})) + 1; }

i32 weekday(const Date& d) {
    const i64 r = (daysFromDate(d) + 4) % 7;   // 1970-01-01 was a Thursday
    return static_cast<i32>(r < 0 ? r + 7 : r);
}

double secondsOfDay(const DateTime& t) { return t.hour * 3600.0 + t.minute * 60.0 + t.second; }

bool readDateTime(std::string_view text, DateTime& t) {
    // The pattern: 0 is a digit, everything else stands for itself
    static constexpr std::string_view kPattern = "0000-00-00 00:00:00";
    if (text.size() != 10 && text.size() != 16 && text.size() != 19) return false;
    std::array<i32, 6> n{};
    std::size_t part = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (kPattern[i] != '0') {
            if (text[i] != kPattern[i]) return false;
            ++part;
        } else {
            if (text[i] < '0' || text[i] > '9') return false;
            n[part] = n[part] * 10 + (text[i] - '0');
        }
    }
    if (n[2] < 1 || n[2] > daysInMonth(n[0], n[1]) || n[3] > 23 || n[4] > 59 || n[5] > 59) return false;
    t = {{n[0], n[1], n[2]}, n[3], n[4], static_cast<double>(n[5])};
    return true;
}

std::string writeDateTime(const DateTime& t) {
    std::string s = "0000-00-00 00:00";
    const auto put = [&s](std::size_t at, std::size_t digits, i32 v) {
        for (std::size_t i = digits; i-- > 0; v /= 10) s[at + i] = static_cast<char>('0' + v % 10);
    };
    put(0, 4, clampTo(t.date.year, 0, 9999));
    put(5, 2, t.date.month);
    put(8, 2, t.date.day);
    put(11, 2, t.hour);
    put(14, 2, t.minute);
    return s;
}

double unixFromUtc(const DateTime& t) { return static_cast<double>(daysFromDate(t.date)) * kDay + secondsOfDay(t); }

DateTime utcFromUnix(double unix) {
    const double day = std::floor(unix / kDay);
    double s = unix - day * kDay;
    if (s >= kDay) s = std::nextafter(kDay, 0.0);
    DateTime t;
    t.date = dateFromDays(static_cast<i64>(day));
    t.hour = static_cast<i32>(s / 3600.0);
    t.minute = static_cast<i32>((s - t.hour * 3600.0) / 60.0);
    t.second = s - t.hour * 3600.0 - t.minute * 60.0;
    return t;
}

double easternOffset(double unix) {
    const i32 year = utcFromUnix(unix - 5.0 * 3600.0).date.year;
    // 2:00 EST is 7:00 UTC, 2:00 EDT is 6:00 UTC
    const double begins = unixFromUtc({nthSunday(year, 3, 2), 7, 0, 0.0}), ends = unixFromUtc({nthSunday(year, 11, 1), 6, 0, 0.0});
    return unix >= begins && unix < ends ? -4.0 * 3600.0 : -5.0 * 3600.0;
}

DateTime easternFromUnix(double unix) { return utcFromUnix(unix + easternOffset(unix)); }

double unixFromEastern(const DateTime& t) {
    const double wall = unixFromUtc(t);
    const double asDaylight = wall + 4.0 * 3600.0, asStandard = wall + 5.0 * 3600.0;
    if (easternOffset(asDaylight) == -4.0 * 3600.0) return asDaylight;
    return asStandard;
}

Season seasonOf(const Date& d) {
    if (d.month == 12 || d.month <= 2) return Season::Winter;
    if (d.month <= 5) return Season::Spring;
    return d.month <= 8 ? Season::Summer : Season::Autumn;
}

void GameClock::skipTo(i32 hour, i32 minute) {
    DateTime t = easternFromUnix(unix);
    t.hour = clampTo(hour, 0, 23);
    t.minute = clampTo(minute, 0, 59);
    t.second = 0.0;
    double next = unixFromEastern(t);
    if (next <= unix) {
        t.date = dateFromDays(daysFromDate(t.date) + 1);
        next = unixFromEastern(t);
    }
    unix = next;
}

}  // namespace bl
