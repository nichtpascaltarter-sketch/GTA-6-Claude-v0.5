#include "bl/rng.h"
#include "bl/sky.h"
#include "bl/weather.h"
#include "test.h"

using namespace bl;

namespace {
using Months = std::array<double, 12>;
constexpr double kHour = 3600.0, kDay = 86400.0;
constexpr double kMmPerInch = 25.4;
constexpr u64 kSeed = 20260;
constexpr i32 kFirstYear = 2026, kYears = 20;

constexpr double celsius(double fahrenheit) { return (fahrenheit - 32.0) / 1.8; }
constexpr std::size_t indexOf(City c) { return static_cast<std::size_t>(c); }

// U.S. Climate Normals 1991-2020 as NOAA publishes them: degrees Fahrenheit, inches, days with 0.01, 0.50 and 1.00 inch.
// Central Park and Miami International Airport.
struct Normals {
    Months highF, lowF, rainInch, rainDays, halfInchDays, inchDays, snowInch;
};
constexpr std::array<Normals, 2> kNormals = {{
    {
        {39.5, 42.2, 49.9, 61.8, 71.4, 79.7, 84.9, 83.3, 76.2, 64.5, 54.0, 44.3},
        {27.9, 29.5, 35.8, 45.5, 55.0, 64.4, 70.1, 68.9, 62.3, 51.4, 42.0, 33.8},
        {3.64, 3.19, 4.29, 4.09, 3.96, 4.54, 4.60, 4.56, 4.31, 4.38, 3.58, 4.38},
        {10.8, 10.0, 11.1, 11.4, 11.5, 11.2, 10.5, 10.0, 8.8, 9.5, 9.2, 11.4},
        {2.5, 2.2, 2.7, 2.4, 2.7, 3.1, 3.2, 3.1, 2.7, 2.8, 2.6, 3.3},
        {0.9, 1.0, 1.0, 1.0, 1.0, 1.1, 1.4, 1.2, 1.3, 1.5, 1.0, 1.2},
        {8.8, 10.1, 5.0, 0.4, 0.0, 0.0, 0.0, 0.0, 0.0, 0.1, 0.5, 4.9},
    },
    {
        {76.2, 78.2, 80.6, 83.6, 86.7, 89.3, 90.6, 90.7, 89.0, 85.9, 81.3, 78.2},
        {61.0, 63.2, 65.6, 69.8, 73.4, 76.3, 77.5, 77.7, 76.9, 74.2, 68.3, 64.3},
        {1.83, 2.15, 2.46, 3.36, 6.32, 10.51, 7.36, 9.58, 10.22, 7.65, 3.53, 2.44},
        {7.7, 6.5, 6.3, 6.9, 10.8, 17.6, 17.3, 19.4, 18.1, 13.8, 8.6, 8.0},
        {1.2, 1.3, 1.6, 2.1, 3.5, 6.5, 4.8, 6.7, 6.4, 4.0, 1.9, 1.2},
        {0.4, 0.5, 1.0, 1.3, 1.9, 3.6, 2.2, 2.9, 3.3, 2.0, 1.0, 0.5},
        {},
    },
}};

double sum(const Months& v) {
    double s = 0.0;
    for (const double x : v) s += x;
    return s;
}

// Means of a month over all the years: temperatures of a day, sums and counts of a month, shares and speeds of an hour
struct Mean {
    Months high{}, low{}, dewPoint{}, rainMm{}, rainDays{}, halfInchDays{}, inchDays{}, snowCm{}, snowDays{}, thunderDays{}, fogDays{};
    Months clear{}, cloudy{}, wind{};
};
Mean meanOf(City city) {
    Mean m;
    constexpr i32 kStates = 8;   // a day
    for (i32 y = kFirstYear; y < kFirstYear + kYears; y++) {
        for (std::size_t i = 0; i < 12; i++) {
            const i32 days = daysInMonth(y, static_cast<i32>(i) + 1);
            const double perDay = 1.0 / (kYears * days), perState = perDay / kStates;
            for (i32 d = 1; d <= days; d++) {
                const Date date{y, static_cast<i32>(i) + 1, d};
                const WeatherDay w = weatherOfDay(kSeed, city, date);
                m.high[i] += w.high * perDay;
                m.low[i] += w.low * perDay;
                m.rainMm[i] += w.waterMm / kYears;
                m.rainDays[i] += (w.waterMm >= 0.254 ? 1.0 : 0.0) / kYears;
                m.halfInchDays[i] += (w.waterMm >= 12.7 ? 1.0 : 0.0) / kYears;
                m.inchDays[i] += (w.waterMm >= 25.4 ? 1.0 : 0.0) / kYears;
                m.snowCm[i] += w.snowCm / kYears;
                m.snowDays[i] += (w.snowCm >= 0.254 ? 1.0 : 0.0) / kYears;
                m.thunderDays[i] += (w.thunder ? 1.0 : 0.0) / kYears;
                m.fogDays[i] += (w.fog ? 1.0 : 0.0) / kYears;
                const double midnight = unixFromUtc({date, 5, 0, 0.0});
                for (const WeatherState& s : weatherRun(kSeed, city, midnight, kDay / kStates, kStates)) {
                    m.dewPoint[i] += s.dewPoint * perState;
                    m.clear[i] += (s.cloudCover <= 0.25 ? 1.0 : 0.0) * perState;
                    m.cloudy[i] += (s.cloudCover >= 0.87 ? 1.0 : 0.0) * perState;
                    m.wind[i] += s.wind * perState;
                }
            }
        }
    }
    return m;
}
const Mean& means(City city) {
    static const std::array<Mean, 2> all = {meanOf(City::NewYork), meanOf(City::Miami)};
    return all[indexOf(city)];
}

bool same(const WeatherState& a, const WeatherState& b) {
    return a.cloudCover == b.cloudCover && a.cloudBase == b.cloudBase && a.clouds.thin == b.clouds.thin && a.clouds.cumulus == b.clouds.cumulus &&
           a.clouds.stratus == b.clouds.stratus && a.clouds.storm == b.clouds.storm && a.rain == b.rain && a.snow == b.snow &&
           a.haze == b.haze && a.fog == b.fog && a.curtain == b.curtain && a.visibility == b.visibility && a.windFromDeg == b.windFromDeg &&
           a.wind == b.wind && a.gust == b.gust && a.temperature == b.temperature && a.dewPoint == b.dewPoint && a.humidity == b.humidity &&
           a.lightning == b.lightning;
}

bool possible(const WeatherState& s) {
    const double shares = s.clouds.thin + s.clouds.cumulus + s.clouds.stratus + s.clouds.storm;
    return s.cloudCover >= 0.0 && s.cloudCover <= 1.0 && s.cloudBase > 20.0 && s.cloudBase < 7000.0 && std::fabs(shares - 1.0) < 1e-9 &&
           s.clouds.thin >= 0.0 && s.clouds.cumulus >= 0.0 && s.clouds.stratus >= 0.0 && s.clouds.storm >= 0.0 && s.rain >= 0.0 &&
           s.rain < 500.0 && s.snow >= 0.0 && s.snow < 60.0 && s.visibility > 30.0 && s.visibility < 300000.0 && s.windFromDeg >= 0.0 &&
           s.windFromDeg < 360.0 && s.wind >= 0.0 && s.gust >= s.wind && s.gust < 60.0 && s.temperature > -30.0 && s.temperature < 42.0 &&
           s.dewPoint <= s.temperature && s.humidity > 0.03 && s.humidity <= 1.0 && s.lightning >= 0.0 && s.lightning < 60.0;
}

// The states of a run change by no more than WeatherPace allows for steps of a second
void expectSmooth(const std::vector<WeatherState>& run) {
    auto step = [](double a, double b) { return std::fabs(a - b); };
    auto ratio = [](double a, double b) { return std::fabs(a - b) / std::min(a, b); };
    double worst = 0.0;   // against the limit
    bool fine = true;
    for (std::size_t i = 1; i < run.size(); i++) {
        const WeatherState &a = run[i - 1], &b = run[i];
        fine = fine && possible(b);
        worst = std::max({worst, step(a.cloudCover, b.cloudCover) / WeatherPace::cloudCover, ratio(a.cloudBase, b.cloudBase) / WeatherPace::cloudBase,
                          step(a.clouds.thin, b.clouds.thin) / WeatherPace::cloudShare, step(a.clouds.cumulus, b.clouds.cumulus) / WeatherPace::cloudShare,
                          step(a.clouds.stratus, b.clouds.stratus) / WeatherPace::cloudShare, step(a.clouds.storm, b.clouds.storm) / WeatherPace::cloudShare,
                          step(a.rain, b.rain) / WeatherPace::rain, step(a.snow, b.snow) / WeatherPace::snow,
                          ratio(a.visibility, b.visibility) / WeatherPace::visibility, step(a.wind, b.wind) / WeatherPace::wind,
                          step(a.gust, b.gust) / (2.0 * WeatherPace::wind), step(angleBetweenDeg(a.windFromDeg, b.windFromDeg), 0.0) / WeatherPace::windFromDeg,
                          step(a.temperature, b.temperature) / WeatherPace::temperature, step(a.humidity, b.humidity) / WeatherPace::humidity,
                          step(a.lightning, b.lightning) / WeatherPace::lightning});
    }
    BL_EXPECT(fine);
    BL_EXPECT(worst <= 1.0);
}

double percentile(std::vector<double> v, double share) {
    std::sort(v.begin(), v.end());
    return v.empty() ? -1.0 : v[static_cast<std::size_t>(share * static_cast<double>(v.size() - 1))];
}
double hourOf(double unix) { return secondsOfDay(easternFromUnix(unix)) / kHour; }
// Midnight in standard time, day days after New Year 2027
double midnightOf(i32 day) { return unixFromUtc({{2027, 1, 1}, 5, 0, 0.0}) + kDay * day; }
}  // namespace

BL_TEST(weather_climate_is_the_published_one) {
    for (const City c : kCities) {
        const Normals& n = kNormals[indexOf(c)];
        double rain = 0.0, days = 0.0, snow = 0.0, thunder = 0.0;
        for (i32 month = 1; month <= 12; month++) {
            const std::size_t i = static_cast<std::size_t>(month - 1);
            const Climate k = climateOf(c, month);
            BL_NEAR(k.high, celsius(n.highF[i]), 0.06);
            BL_NEAR(k.low, celsius(n.lowF[i]), 0.06);
            BL_NEAR(k.rainMm, n.rainInch[i] * kMmPerInch, 1.0);
            BL_NEAR(k.rainDays, n.rainDays[i], 0.01);
            BL_NEAR(k.snowCm, n.snowInch[i] * 2.54, 0.1);
            BL_NEAR(k.clear + k.partly + k.cloudy, 1.0, 1e-9);
            BL_EXPECT(k.dewPoint < k.low + 1.0 && k.wind > 2.5 && k.wind < 6.0 && k.cloudy > 0.05);
            rain += k.rainMm;
            days += k.rainDays;
            snow += k.snowCm;
            thunder += k.thunderDays;
        }
        // the published sums of the year: 49.52 and 67.41 inches of rain, 29.8 inches of snow
        BL_NEAR(rain, (c == City::NewYork ? 49.52 : 67.41) * kMmPerInch, 3.0);
        BL_NEAR(days, c == City::NewYork ? 125.4 : 141.0, 0.1);
        BL_NEAR(snow, c == City::NewYork ? 75.7 : 0.0, 0.3);
        BL_EXPECT(c == City::NewYork ? thunder > 20.0 && thunder < 30.0 : thunder > 65.0 && thunder < 80.0);
    }
}

// Tolerances: three times what 20 years miss the long mean by, as single months of the real records scatter with
// deviations of 1.4 to 2.4 K in New York and 0.4 to 1.7 K in Miami, about half the month's rain, and 3 rain days
BL_TEST(weather_of_20_years_gives_the_climate) {
    for (const City c : kCities) {
        const bool ny = c == City::NewYork;
        const Normals& n = kNormals[indexOf(c)];
        const Mean& m = means(c);
        for (std::size_t i = 0; i < 12; i++) {
            const Climate k = climateOf(c, static_cast<i32>(i) + 1);
            BL_NEAR(m.high[i], celsius(n.highF[i]), ny ? 1.5 : 0.9);
            BL_NEAR(m.low[i], celsius(n.lowF[i]), ny ? 1.5 : 0.9);
            BL_NEAR(m.dewPoint[i], k.dewPoint, ny ? 1.7 : 1.1);
            BL_NEAR(m.rainMm[i] / (n.rainInch[i] * kMmPerInch), 1.0, 0.35);
            BL_NEAR(m.rainDays[i], n.rainDays[i], 2.0);
            BL_NEAR(m.thunderDays[i], k.thunderDays, ny ? 1.7 : 3.3);
            BL_NEAR(m.snowDays[i], k.snowDays, ny ? 1.4 : 0.0);
            BL_NEAR(m.clear[i], k.clear, 0.05);
            BL_NEAR(m.cloudy[i], k.cloudy, 0.05);
            BL_NEAR(m.wind[i], k.wind, 0.4);
        }
        // the years as a whole
        BL_NEAR(sum(m.rainMm) / (sum(n.rainInch) * kMmPerInch), 1.0, 0.10);
        BL_NEAR(sum(m.rainDays), sum(n.rainDays), 7.0);
        BL_NEAR(sum(m.halfInchDays), sum(n.halfInchDays), 5.0);
        BL_NEAR(sum(m.inchDays), sum(n.inchDays), 4.0);
        BL_NEAR(sum(m.thunderDays), ny ? 25.2 : 71.3, ny ? 5.0 : 8.0);
        BL_NEAR(sum(m.fogDays), ny ? 11.0 : 4.4, ny ? 3.0 : 2.0);
        BL_NEAR(sum(m.snowCm), sum(n.snowInch) * 2.54, ny ? 25.0 : 0.0);
        for (std::size_t i = 4; i < 9; i++) BL_EXPECT(m.snowDays[i] < 0.15);   // May to September
    }
}

BL_TEST(weather_summer_days_in_miami) {
    // June to August of 6 years. Reference: hourly reports of the airport, 2009-2020
    std::vector<double> starts, lengths, hourly, drops;
    double humidAtSeven = 0.0, dewAtSeven = 0.0, heapsAtNoon = 0.0, heapsAtFour = 0.0, clearAtOne = 0.0, warmNights = 0.0, days = 0.0;
    for (i32 y = kFirstYear; y < kFirstYear + 6; y++) {
        const double from = unixFromEastern({{y, 6, 1}, 0, 0, 0.0}), until = unixFromEastern({{y, 9, 1}, 0, 0, 0.0});
        for (const WeatherSpell& s : weatherSpells(kSeed, City::Miami, from, until)) {
            if (s.kind != WeatherKind::Thunderstorm) continue;
            starts.push_back(hourOf(s.from));
            lengths.push_back((s.until - s.from) / 60.0);
            drops.push_back(weatherAt(kSeed, City::Miami, s.from - 600.0).temperature - weatherAt(kSeed, City::Miami, s.until).temperature);
        }
        const std::vector<WeatherState> run = weatherRun(kSeed, City::Miami, from, 120.0, static_cast<i32>((until - from) / 120.0));
        for (std::size_t i = 0; i + 30 <= run.size(); i += 30) {
            double mm = 0.0;
            for (std::size_t k = i; k < i + 30; k++) mm += run[k].rain / 30.0;
            if (mm >= 0.254) hourly.push_back(mm);
        }
        for (double d = from; d < until; d += kDay) {
            const WeatherState seven = weatherAt(kSeed, City::Miami, d + 7.0 * kHour), noon = weatherAt(kSeed, City::Miami, d + 13.0 * kHour);
            const WeatherState four = weatherAt(kSeed, City::Miami, d + 4.0 * kHour);
            humidAtSeven += seven.humidity;
            dewAtSeven += seven.dewPoint;
            heapsAtNoon += noon.cloudCover * (noon.clouds.cumulus + noon.clouds.storm);
            heapsAtFour += four.cloudCover * (four.clouds.cumulus + four.clouds.storm);
            clearAtOne += noon.cloudCover < 0.2 ? 1.0 : 0.0;
            warmNights += four.temperature > 23.0 ? 1.0 : 0.0;
            days += 1.0;
        }
    }
    BL_NEAR(humidAtSeven / days, 0.85, 0.06);
    BL_NEAR(dewAtSeven / days, 23.2, 0.8);
    BL_EXPECT(heapsAtNoon > 1.25 * heapsAtFour);   // heaps grow over the warm land
    BL_NEAR(clearAtOne / days, 0.04, 0.05);
    BL_EXPECT(warmNights / days > 0.85);
    // one thunderstorm in two days and more; most of them begin between 11 and 19 o'clock and pass within an hour
    BL_EXPECT(starts.size() > 180);
    double afternoon = 0.0;
    for (const double h : starts) afternoon += h >= 11.0 && h < 19.0 ? 1.0 : 0.0;
    BL_NEAR(afternoon / static_cast<double>(starts.size()), 0.68, 0.12);
    BL_NEAR(percentile(starts, 0.5), 14.6, 1.0);
    BL_NEAR(percentile(lengths, 0.5), 48.0, 15.0);
    BL_NEAR(percentile(drops, 0.5), 3.4, 1.5);   // K
    // The rain gauge: 55 hours of rain a month; one of ten brings 12 mm and more, one of twenty 20 mm
    BL_NEAR(static_cast<double>(hourly.size()) / 18.0, 55.0, 12.0);
    BL_NEAR(percentile(hourly, 0.9), 11.9, 4.0);
    BL_NEAR(percentile(hourly, 0.95), 20.1, 7.0);
}

BL_TEST(weather_fronts_in_new_york) {
    // November to March of 12 winters: what comes with 10 mm of rain or snow, and after it
    std::vector<double> hours;
    double after = 0.0, dry = 0.0, clearer = 0.0, fromLand = 0.0, colder = 0.0, count = 0.0;
    for (i32 y = kFirstYear; y < kFirstYear + 12; y++) {
        const double from = unixFromEastern({{y, 11, 1}, 0, 0, 0.0}), until = unixFromEastern({{y + 1, 4, 1}, 0, 0, 0.0});
        const std::vector<WeatherState> run = weatherRun(kSeed, City::NewYork, from, 1800.0, static_cast<i32>((until - from) / 1800.0));
        double mm = 0.0;
        std::size_t begin = 0, end = 0;   // of the wet spell; a break of 4 hours ends it
        for (std::size_t i = 0; i < run.size(); i++) {
            const double rate = run[i].rain + run[i].snow;
            if (rate > 0.2) {
                if (mm == 0.0) begin = i;
                end = i;
                mm += 0.5 * rate;
            }
            if (mm == 0.0 || i < end + 8) continue;
            if (mm >= 10.0 && end + 72 < run.size()) {
                hours.push_back(static_cast<double>(end - begin + 1) / 2.0);
                const WeatherState &wet = run[end], &next = run[end + 60];   // 30 hours later
                count += 1.0;
                dry += wet.dewPoint - next.dewPoint;
                colder += wet.temperature - next.temperature;
                clearer += wet.cloudCover - next.cloudCover;
                after += next.rain + next.snow > 0.1 ? 1.0 : 0.0;
                fromLand += next.windFromDeg > 225.0 || next.windFromDeg < 60.0 ? 1.0 : 0.0;
            }
            mm = 0.0;
        }
    }
    // Reference: the same count in LaGuardia's hourly reports of 12 winters. 14.5 such spells a winter, of 14.5 hours (half of
    // them 9 to 19); 30 hours later the dew point is lower by 9.4 K, the temperature by 2.6 K and the cloud cover by 0.38, it
    // rains in 4 % of the cases and the wind comes from the land in 86 %.
    BL_NEAR(count / 12.0, 14.5, 4.0);
    BL_NEAR(percentile(hours, 0.5), 14.5, 4.0);
    BL_NEAR(dry / count, 9.4, 2.5);
    BL_NEAR(colder / count, 2.6, 1.5);
    BL_NEAR(clearer / count, 0.38, 0.12);
    BL_NEAR(after / count, 0.04, 0.08);
    BL_NEAR(fromLand / count, 0.86, 0.12);
}

BL_TEST(weather_snow_needs_cold_air) {
    // Which part of the wet hours has snow, mixed or alone, by the temperature: LaGuardia's weather reports of 12 years
    struct Share {
        double celsius, reported;
    };
    const std::array<Share, 5> reported = {{{0.0, 0.85}, {1.0, 0.74}, {2.0, 0.43}, {3.0, 0.13}, {4.0, 0.02}}};
    std::array<double, 5> snow{}, all{};
    for (i32 y = kFirstYear; y < kFirstYear + 12; y++) {
        const double from = unixFromEastern({{y, 12, 1}, 0, 0, 0.0});
        for (const WeatherState& s : weatherRun(kSeed, City::NewYork, from, 1200.0, 90 * 72)) {
            if (s.rain + s.snow < 0.1) continue;
            for (std::size_t i = 0; i < reported.size(); i++) {
                if (std::fabs(s.temperature - reported[i].celsius) > 0.5) continue;
                all[i] += 1.0;
                snow[i] += s.snow > 0.3 * (s.rain + s.snow) ? 1.0 : 0.0;
            }
            // 1 mm/h of water leaves 1 to 1.5 km to see as snow and 10 km as rain (hourly reports)
            if (s.snow > 0.3 && s.snow > s.rain) BL_EXPECT(s.visibility < 5000.0);
        }
    }
    for (std::size_t i = 0; i < reported.size(); i++) {
        BL_EXPECT(all[i] > 80.0);
        BL_NEAR(snow[i] / all[i], reported[i].reported, 0.15);
    }
}

BL_TEST(weather_changes_without_jumps) {
    for (const City c : kCities) {
        // two whole days, and the days' borders, where one day's events hand over to the next one's
        expectSmooth(weatherRun(kSeed, c, unixFromEastern({{2027, 8, 14}, 0, 0, 0.0}), 1.0, 86400));
        expectSmooth(weatherRun(kSeed, c, unixFromEastern({{2027, 2, 3}, 0, 0, 0.0}), 1.0, 86400));
        for (i32 d = 0; d < 365; d++) expectSmooth(weatherRun(kSeed, c, midnightOf(d) - 2.0, 1.0, 5));
        // the wildest minutes: the first half hour of every shower and thunderstorm of a summer
        const double from = unixFromEastern({{2028, 6, 1}, 0, 0, 0.0});
        for (const WeatherSpell& s : weatherSpells(kSeed, c, from, from + 60.0 * kDay)) {
            if (s.kind == WeatherKind::Shower || s.kind == WeatherKind::Thunderstorm) expectSmooth(weatherRun(kSeed, c, s.from - 900.0, 1.0, 2700));
        }
    }
}

BL_TEST(weather_is_a_pure_function) {
    // forwards, backwards and at random, one by one or in a run: always the same
    Rng r(3);
    for (const City c : kCities) {
        const double from = unixFromEastern({{2029, 5, 3}, 0, 0, 0.0}), step = 5400.0;
        const std::vector<WeatherState> run = weatherRun(kSeed, c, from, step, 400);
        BL_EXPECT(run.size() == 400);
        bool equal = true;
        for (i32 i = 0; i < 400; i++) {
            const i32 k = static_cast<i32>(r.below(400));
            equal = equal && same(weatherAt(kSeed, c, from + step * k), run[static_cast<std::size_t>(k)]);
        }
        BL_EXPECT(equal);
        const WeatherDay a = weatherOfDay(kSeed, c, {2029, 5, 10}), b = weatherOfDay(kSeed, c, {2029, 5, 10});
        BL_EXPECT(a.high == b.high && a.waterMm == b.waterMm && a.gust == b.gust);
        BL_EXPECT(!same(weatherAt(kSeed, c, from), weatherAt(kSeed + 1, c, from)));   // another game, other weather
    }
    BL_EXPECT(weatherRun(kSeed, City::Miami, 0.0, 60.0, 0).empty() && weatherRun(kSeed, City::Miami, 0.0, 60.0, -3).empty());
    // long before and long after the story it still works
    BL_EXPECT(possible(weatherAt(kSeed, City::NewYork, unixFromUtc({{1890, 3, 12}, 12, 0, 0.0}))));
    BL_EXPECT(possible(weatherAt(kSeed, City::Miami, unixFromUtc({{2300, 9, 1}, 12, 0, 0.0}))));
}

BL_TEST(weather_day_is_the_sum_of_its_moments) {
    for (const City c : kCities) {
        double sums = 0.0, days = 0.0;
        for (i32 d = 150; d < 180; d++) {
            const WeatherDay w = weatherOfDay(kSeed, c, dateFromDays(daysFromDate({2027, 1, 1}) + d));
            double mm = 0.0, high = -99.0, low = 99.0;
            for (const WeatherState& s : weatherRun(kSeed, c, midnightOf(d), 30.0, 2880)) {
                mm += (s.rain + s.snow) * 30.0 / kHour;
                high = std::max(high, s.temperature);
                low = std::min(low, s.temperature);
            }
            BL_NEAR(w.waterMm, mm, 0.05 + 0.12 * mm);   // (gusts of rain come and go around the amount)
            BL_NEAR(w.high, high, 0.4);
            BL_NEAR(w.low, low, 0.4);
            sums += mm;
            days += w.waterMm;
        }
        BL_NEAR(sums / days, 1.0, 0.03);
        BL_EXPECT(days > 10.0);
    }
}

BL_TEST(weather_differs_between_the_cities) {
    // 1800 km apart: that one has rain says nothing about the other
    double one = 0.0, both = 0.0, ny = 0.0, miami = 0.0;
    i32 equal = 0;
    for (i32 d = 0; d < 730; d++) {
        const double t = midnightOf(d) + 12.0 * kHour;
        const WeatherState a = weatherAt(kSeed, City::NewYork, t), b = weatherAt(kSeed, City::Miami, t);
        equal += a.cloudCover == b.cloudCover && a.temperature == b.temperature ? 1 : 0;
        const Date date = dateFromDays(daysFromDate({2027, 1, 1}) + d);
        const bool wetNy = weatherOfDay(kSeed, City::NewYork, date).waterMm >= 0.254, wetMiami = weatherOfDay(kSeed, City::Miami, date).waterMm >= 0.254;
        ny += wetNy ? 1.0 / 730.0 : 0.0;
        miami += wetMiami ? 1.0 / 730.0 : 0.0;
        both += wetNy && wetMiami ? 1.0 / 730.0 : 0.0;
        one += wetNy != wetMiami ? 1.0 / 730.0 : 0.0;
    }
    BL_EXPECT(equal == 0);
    BL_EXPECT(one > 0.35);
    BL_NEAR(both, ny * miami, 0.05);
}

BL_TEST(weather_kinds_and_their_names) {
    WeatherState s;
    s.cloudCover = 0.1;
    BL_EXPECT(weatherKind(s) == WeatherKind::Clear && weatherTextKey(s) == "weather.clear");
    s.cloudCover = 0.5;
    BL_EXPECT(weatherKind(s) == WeatherKind::Fair && weatherId(weatherKind(s)) == "fair");
    s.cloudCover = 1.0;
    BL_EXPECT(weatherKind(s) == WeatherKind::Overcast);
    s.visibility = 5000.0;
    s.humidity = 0.5;
    BL_EXPECT(weatherKind(s) == WeatherKind::Haze && weatherTextKey(s) == "weather.haze");
    s.humidity = 0.97;
    BL_EXPECT(weatherTextKey(s) == "weather.mist");
    s.visibility = 300.0;
    BL_EXPECT(weatherKind(s) == WeatherKind::Fog && weatherTextKey(s) == "weather.fog.dense");
    // the weather service's limits: light up to 2.5 mm/h, heavy from 7.6 mm/h
    s.clouds = {0.0, 0.0, 1.0, 0.0};
    s.rain = 0.2;
    BL_EXPECT(weatherKind(s) == WeatherKind::Drizzle);
    s.rain = 2.0;
    BL_EXPECT(weatherKind(s) == WeatherKind::Rain && weatherTextKey(s) == "weather.rain.light");
    s.rain = 5.0;
    BL_EXPECT(weatherTextKey(s) == "weather.rain");
    s.rain = 9.0;
    BL_EXPECT(weatherTextKey(s) == "weather.rain.heavy");
    s.clouds = {0.0, 0.2, 0.0, 0.8};
    BL_EXPECT(weatherKind(s) == WeatherKind::Shower && weatherTextKey(s) == "weather.shower.heavy");
    s.lightning = 2.0;
    BL_EXPECT(weatherKind(s) == WeatherKind::Thunderstorm && weatherTextKey(s) == "weather.thunderstorm.heavy");
    s.lightning = 0.0;
    s.rain = 0.0;
    s.snow = 1.0;
    s.visibility = 1200.0;
    BL_EXPECT(weatherKind(s) == WeatherKind::Snow && weatherTextKey(s) == "weather.snow.light");
    s.visibility = 350.0;
    BL_EXPECT(weatherTextKey(s) == "weather.snow.heavy");
}

BL_TEST(weather_spells_cover_the_time) {
    for (const City c : kCities) {
        const double from = unixFromEastern({{2027, 3, 1}, 9, 0, 0.0}), until = from + 90.0 * kDay;
        const std::vector<WeatherSpell> spells = weatherSpells(kSeed, c, from, until);
        BL_EXPECT(spells.size() > 200);
        BL_EXPECT(spells.front().from == from && spells.back().until == until);
        for (std::size_t i = 0; i < spells.size(); i++) {
            BL_EXPECT(spells[i].until > spells[i].from);
            if (i > 0) BL_EXPECT(spells[i].from == spells[i - 1].until && spells[i].kind != spells[i - 1].kind);
        }
    }
    BL_EXPECT(weatherSpells(kSeed, City::Miami, 100.0, 100.0).empty());
}

BL_TEST(weather_to_order) {
    const double noon = unixFromEastern({{2027, 7, 6}, 13, 0, 0.0}), winter = unixFromEastern({{2027, 1, 20}, 13, 0, 0.0});
    for (const City c : kCities) {
        for (const WeatherKind kind : kWeatherKinds) {
            for (const double strength : {0.0, 0.5, 1.0}) {
                const WeatherState s = typicalWeather(kind, strength, c, kind == WeatherKind::Snow ? winter : noon);
                BL_EXPECT(weatherKind(s) == kind && possible(s));
            }
        }
        // stronger is more of it
        BL_EXPECT(typicalWeather(WeatherKind::Rain, 1.0, c, noon).rain > 7.6 && typicalWeather(WeatherKind::Rain, 0.0, c, noon).rain < 2.5);
        BL_EXPECT(typicalWeather(WeatherKind::Fog, 1.0, c, noon).visibility < 100.0);
        BL_EXPECT(typicalWeather(WeatherKind::Thunderstorm, 1.0, c, noon).gust > 17.0);   // m/s: a gale
        // the course of the day stays: a clear afternoon is warmer than the night before it
        BL_EXPECT(typicalWeather(WeatherKind::Clear, 1.0, c, noon).temperature > typicalWeather(WeatherKind::Clear, 1.0, c, noon - 8.0 * kHour).temperature + 4.0);
    }
}

BL_TEST(weather_forced_and_released) {
    ForcedWeather f;
    f.kind = WeatherKind::Rain;
    f.strength = 0.6;
    f.changeSeconds = 900.0;
    for (const City c : kCities) {
        for (i32 i = 0; i < 12; i++) {   // at any natural weather
            f.from = midnightOf(17 + 29 * i) + 1000.0 * i;
            f.until = f.from + 2.0 * kHour;
            BL_EXPECT(same(weatherAt(kSeed, c, f.from, f), weatherAt(kSeed, c, f.from)));
            BL_EXPECT(same(weatherAt(kSeed, c, f.from + 900.0, f), typicalWeather(f.kind, f.strength, c, f.from + 900.0)));
            BL_EXPECT(same(weatherAt(kSeed, c, f.until + 901.0, f), weatherAt(kSeed, c, f.until + 901.0)));
            std::vector<WeatherState> run;
            for (double t = -5.0; t <= 910.0; t += 1.0) run.push_back(weatherAt(kSeed, c, f.from + t, f));
            for (double t = -5.0; t <= 910.0; t += 1.0) run.push_back(weatherAt(kSeed, c, f.until + t, f));
            run.erase(run.begin() + 916);
            expectSmooth({run.begin(), run.begin() + 916});
            expectSmooth({run.begin() + 916, run.end()});
        }
        // at once, and for good
        f.changeSeconds = 0.0;
        f.until = std::numeric_limits<double>::infinity();
        BL_EXPECT(same(weatherAt(kSeed, c, f.from - 0.001, f), weatherAt(kSeed, c, f.from - 0.001)));
        BL_EXPECT(weatherKind(weatherAt(kSeed, c, f.from, f)) == WeatherKind::Rain);
        BL_EXPECT(weatherKind(weatherAt(kSeed, c, f.from + 400.0 * kDay, f)) == WeatherKind::Rain);
        f.changeSeconds = 900.0;
    }
    const WeatherState a = typicalWeather(WeatherKind::Clear, 1.0, City::Miami, 0.0), b = typicalWeather(WeatherKind::Fog, 1.0, City::Miami, 0.0);
    BL_EXPECT(same(mixWeather(a, b, 0.0), a) && same(mixWeather(a, b, 1.0), b));
    const WeatherState half = mixWeather(a, b, 0.5);
    BL_EXPECT(half.visibility < a.visibility && half.visibility > b.visibility && half.cloudCover > a.cloudCover && half.cloudCover < b.cloudCover);
}

BL_TEST(weather_of_the_first_two_places) {
    for (const WeatherPreset p : kWeatherPresets) BL_EXPECT(possible(weatherScene(p).state) && !weatherScene(p).id.empty());

    // steady rain at night in autumn, New York
    const WeatherScene rain = weatherScene(WeatherPreset::RainyAutumnNightNewYork);
    BL_EXPECT(rain.city == City::NewYork && seasonOf(easternFromUnix(rain.unix).date) == Season::Autumn);
    BL_EXPECT(skyState(rain.unix, rain.city, rain.state.cloudCover).night);
    BL_EXPECT(weatherTextKey(rain.state) == "weather.rain" && rain.state.lightning == 0.0);
    const Climate october = climateOf(City::NewYork, 10);
    BL_EXPECT(rain.state.temperature > october.low - october.deviation && rain.state.temperature < october.high);
    BL_EXPECT(rain.state.visibility > 3000.0 && rain.state.visibility < 8000.0);   // rain of 2 to 5 mm/h in the hourly reports

    // clear sunset with light sea breeze and some haze, Miami
    const WeatherScene sunset = weatherScene(WeatherPreset::HazySunsetMiami);
    BL_EXPECT(sunset.city == City::Miami);
    const SkyPosition sun = sunPosition(sunset.unix, placeOf(sunset.city));
    BL_EXPECT(sun.elevationDeg > 1.0 && sun.elevationDeg < 7.0 && sun.azimuthDeg > 250.0 && sun.azimuthDeg < 300.0);
    BL_EXPECT(weatherKind(sunset.state) == WeatherKind::Clear && sunset.state.rain == 0.0);
    BL_EXPECT(sunset.state.wind > 1.6 && sunset.state.wind < 5.5);                       // Beaufort 2 to 3
    BL_EXPECT(sunset.state.windFromDeg > 45.0 && sunset.state.windFromDeg < 160.0);   // the ocean lies in the east
    BL_EXPECT(sunset.state.visibility > 9656.0 && sunset.state.visibility < 20000.0);

    ForcedWeather f;
    f.preset = WeatherPreset::HazySunsetMiami;
    f.from = 5000.0;
    BL_EXPECT(same(weatherAt(1, City::Miami, 9000.0, f), sunset.state));
}

BL_TEST(weather_air_and_light) {
    // steam tables: 0.611, 1.228, 2.339 and 4.247 kPa at 0, 10, 20 and 30 degrees
    BL_NEAR(vapourPressure(0.0), 0.611, 0.002);
    BL_NEAR(vapourPressure(10.0), 1.228, 0.005);
    BL_NEAR(vapourPressure(20.0), 2.339, 0.01);
    BL_NEAR(vapourPressure(30.0), 4.247, 0.02);
    // Atlas (1953) measured 11.6 km for 1 mm/h of rain and the power -0.63, which gives 2.7 km for 10 and 1 km for 50
    BL_NEAR(visibilityFor(rainExtinction(1.0)) / 1000.0, 11.6, 1.5);
    BL_NEAR(visibilityFor(rainExtinction(10.0)) / 1000.0, 2.7, 0.35);
    BL_NEAR(visibilityFor(rainExtinction(50.0)) / 1000.0, 1.0, 0.15);
    BL_EXPECT(rainExtinction(0.0) == 0.0 && snowExtinction(0.0) == 0.0);
    // the same water as snow hides about ten times as much
    BL_NEAR(snowExtinction(1.0) / rainExtinction(1.0), 10.0, 4.0);
    // 10 cm of snow from 10 mm of water at -4 degrees, much less in wet snow (weather service: 1 to 10 on the average)
    WeatherState s;
    s.snow = 1.0;
    s.temperature = -4.0;
    s.dewPoint = -5.0;
    BL_NEAR(freshSnowCm(s), 1.15, 0.25);
    s.temperature = 1.5;
    s.dewPoint = 1.0;
    BL_EXPECT(freshSnowCm(s) < 0.1);
}
