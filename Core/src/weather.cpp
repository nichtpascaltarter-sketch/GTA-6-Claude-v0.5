#include "bl/weather.h"

#include "bl/rng.h"
#include "bl/sky.h"

namespace bl {

namespace {
constexpr double kMinute = 60.0, kHour = 3600.0, kDay = 86400.0;
constexpr double kStandardTime = 18000.0;   // Eastern Standard Time lags UTC by this; the generator's days follow it
constexpr double kPerKm = 1e-3;

using Months = std::array<double, 12>;

// ---- the climate ------------------------------------------------------------------------------------------------------
// U.S. Climate Normals 1991-2020 (NOAA, National Centers for Environmental Information): monthly, daily and hourly normals.
// New York: Central Park; clouds, dew point, wind, thunder and fog from LaGuardia Airport, as the park does not record them.
// Miami: Miami International Airport. Days with thunder and with heavy fog are counted in the daily records (GHCN-Daily) of
// the same years.
struct ClimateTable {
    Months high, low, dewPoint, deviation, rainMm, rainDays, snowCm, snowDays;   // units and meanings: struct Climate
    Months thunderDays, fogDays, clear, partly, wind, windFromDeg;
};
constexpr std::array<ClimateTable, 2> kClimate = {{
    {
        {4.2, 5.7, 9.9, 16.6, 21.9, 26.5, 29.4, 28.5, 24.6, 18.1, 12.2, 6.8},
        {-2.3, -1.4, 2.1, 7.5, 12.8, 18.0, 21.2, 20.5, 16.8, 10.8, 5.6, 1.0},
        {-6.0, -5.9, -2.9, 2.5, 8.6, 14.4, 17.3, 17.0, 14.0, 7.8, 1.6, -2.7},
        {5.3, 5.0, 4.7, 4.2, 3.8, 3.2, 2.8, 2.7, 3.2, 3.7, 4.3, 4.8},
        {92.0, 81.0, 109.0, 104.0, 101.0, 115.0, 117.0, 116.0, 109.0, 111.0, 91.0, 111.0},
        {10.8, 10.0, 11.1, 11.4, 11.5, 11.2, 10.5, 10.0, 8.8, 9.5, 9.2, 11.4},
        {22.4, 25.7, 12.7, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.3, 1.3, 12.4},
        {3.7, 3.2, 2.0, 0.2, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.2, 2.1},
        {0.2, 0.2, 0.7, 1.9, 3.5, 5.0, 5.5, 4.8, 1.9, 0.9, 0.3, 0.3},
        {1.8, 1.7, 1.2, 1.4, 1.3, 0.9, 0.3, 0.2, 0.1, 0.6, 0.5, 1.0},
        {0.30, 0.33, 0.31, 0.30, 0.26, 0.29, 0.29, 0.32, 0.35, 0.37, 0.33, 0.31},
        {0.33, 0.33, 0.33, 0.35, 0.40, 0.45, 0.50, 0.47, 0.41, 0.35, 0.35, 0.32},
        {5.6, 5.6, 5.6, 5.2, 4.7, 4.4, 4.2, 4.1, 4.4, 4.8, 5.1, 5.4},
        {306.0, 309.0, 323.0, 332.0, 337.0, 245.0, 232.0, 218.0, 356.0, 309.0, 303.0, 306.0},
    },
    {
        {24.6, 25.7, 27.0, 28.7, 30.4, 31.8, 32.6, 32.6, 31.7, 29.9, 27.4, 25.7},
        {16.1, 17.3, 18.7, 21.0, 23.0, 24.6, 25.3, 25.4, 24.9, 23.4, 20.2, 17.9},
        {14.8, 15.5, 16.1, 17.9, 20.2, 22.7, 23.2, 23.5, 23.3, 21.2, 18.1, 16.4},
        {3.6, 3.3, 2.8, 2.1, 1.5, 1.3, 1.2, 1.1, 1.1, 1.7, 2.5, 3.4},
        {46.0, 55.0, 62.0, 85.0, 161.0, 267.0, 187.0, 243.0, 260.0, 194.0, 90.0, 62.0},
        {7.7, 6.5, 6.3, 6.9, 10.8, 17.6, 17.3, 19.4, 18.1, 13.8, 8.6, 8.0},
        {},
        {},
        {1.0, 1.0, 1.5, 2.8, 5.6, 13.0, 13.6, 14.9, 12.3, 4.1, 1.0, 0.5},
        {0.6, 0.4, 0.3, 0.2, 0.3, 0.4, 0.2, 0.5, 0.5, 0.2, 0.3, 0.5},
        {0.35, 0.38, 0.36, 0.34, 0.32, 0.18, 0.22, 0.22, 0.20, 0.27, 0.34, 0.34},
        {0.51, 0.49, 0.53, 0.56, 0.57, 0.65, 0.67, 0.67, 0.64, 0.58, 0.53, 0.52},
        {3.7, 3.8, 4.1, 4.3, 4.0, 3.2, 3.1, 3.0, 3.2, 3.6, 3.7, 3.6},
        {78.0, 100.0, 104.0, 107.0, 104.0, 119.0, 120.0, 115.0, 98.0, 74.0, 62.0, 74.0},
    },
}};

// How this generator makes that climate out of single events. The shares of the rain follow hourly records of 2009 to 2020
// (what falls in spells of up to 4 hours counts as showers).
struct Habits {
    Months frontRain;     // share of the rain that fronts and lows bring; the rest comes from showers
    Months rainHours;     // how long a front rains for 1 mm; the hours grow with the amount to the power 0.54
    Months frontal;       // 1: fronts change the air and turn the wind; 0: just waves in the trade wind
    Months coastal;       // share of the lows that pass offshore: wind and rain from the north-east, then north-west
    Months highNorth;     // share of the highs behind a front that pass to the north and turn the wind to the north-east
    Months afternoon;     // share of the showers that belong to the warm hours
    Months middayClear;   // clear skies at midday against the average of the day
    Months windByDay;     // how far the wind of the afternoon rises above the mean (share)
};
constexpr std::array<Habits, 2> kHabits = {{
    {
        {0.95, 0.95, 0.93, 0.85, 0.70, 0.55, 0.42, 0.45, 0.68, 0.82, 0.92, 0.96},
        {2.7, 2.6, 2.4, 2.2, 2.0, 1.9, 1.8, 1.8, 2.0, 2.2, 2.4, 2.6},
        {1.0, 1.0, 1.0, 1.0, 1.0, 0.9, 0.8, 0.8, 0.9, 1.0, 1.0, 1.0},
        {0.35, 0.38, 0.38, 0.30, 0.20, 0.10, 0.05, 0.08, 0.15, 0.25, 0.30, 0.35},
        {0.3, 0.35, 0.45, 0.45, 0.55, 0.55, 0.5, 0.5, 0.65, 0.45, 0.35, 0.3},
        {0.2, 0.2, 0.3, 0.5, 0.65, 0.7, 0.75, 0.7, 0.6, 0.4, 0.2, 0.2},
        {0.80, 0.82, 0.77, 0.80, 0.65, 0.52, 0.62, 0.69, 0.77, 0.76, 0.76, 0.68},
        {0.06, 0.07, 0.12, 0.16, 0.21, 0.23, 0.25, 0.22, 0.17, 0.14, 0.11, 0.08},
    },
    {
        {0.50, 0.55, 0.45, 0.35, 0.40, 0.25, 0.15, 0.20, 0.30, 0.50, 0.60, 0.60},
        {1.7, 1.7, 1.5, 1.5, 1.6, 1.7, 1.6, 1.6, 1.8, 2.0, 1.9, 1.8},
        {1.0, 1.0, 1.0, 0.7, 0.3, 0.0, 0.0, 0.0, 0.0, 0.5, 0.9, 1.0},
        {},
        {},
        {0.3, 0.3, 0.35, 0.5, 0.7, 0.75, 0.75, 0.75, 0.7, 0.5, 0.3, 0.3},
        {0.57, 0.55, 0.53, 0.50, 0.50, 0.22, 0.18, 0.14, 0.20, 0.37, 0.47, 0.53},
        {0.32, 0.35, 0.32, 0.30, 0.34, 0.45, 0.47, 0.48, 0.42, 0.38, 0.33, 0.33},
    },
}};

// The chances of the events, and the weather between them: fitted over runs of 200 years so that both together give the
// normals above. Whoever changes an event has to fit them again; the tests tell.
struct Between {
    Months frontWet;    // share of the fronts and lows that bring rain
    Months showerDay;   // share of the days with showers
    Months high, low, dewPoint, clear, cloudy, wind;
};
constexpr std::array<Between, 2> kBetween = {{
    {
        {0.90, 0.90, 0.87, 0.90, 0.77, 0.66, 0.43, 0.49, 0.56, 0.72, 0.75, 0.90},
        {0.03, 0.03, 0.05, 0.10, 0.18, 0.22, 0.25, 0.22, 0.12, 0.06, 0.04, 0.03},
        {3.5, 4.9, 9.5, 16.4, 21.8, 26.7, 29.7, 28.8, 24.8, 18.1, 11.7, 6.0},
        {-3.2, -2.5, 1.3, 7.0, 12.6, 18.1, 21.5, 20.7, 16.7, 10.5, 5.0, 0.2},
        {-8.4, -8.6, -5.2, 0.6, 7.5, 13.9, 17.1, 16.7, 13.5, 6.8, -0.0, -5.0},
        {0.49, 0.54, 0.50, 0.46, 0.37, 0.40, 0.37, 0.40, 0.45, 0.50, 0.47, 0.49},
        {0.20, 0.17, 0.20, 0.20, 0.23, 0.17, 0.14, 0.14, 0.15, 0.17, 0.19, 0.20},
        {5.3, 5.3, 5.3, 4.8, 4.3, 4.0, 3.8, 3.8, 4.1, 4.5, 4.8, 5.1},
    },
    {
        {0.65, 0.65, 0.60, 0.50, 0.50, 0.60, 0.40, 0.50, 0.65, 0.65, 0.60, 0.60},
        {0.16, 0.12, 0.10, 0.15, 0.28, 0.59, 0.58, 0.65, 0.59, 0.37, 0.19, 0.16},
        {25.0, 26.1, 27.3, 29.0, 30.6, 32.1, 32.8, 32.9, 32.0, 30.2, 27.7, 26.1},
        {16.6, 17.9, 19.1, 21.4, 23.2, 24.7, 25.4, 25.5, 25.0, 23.6, 20.6, 18.5},
        {14.9, 15.6, 16.0, 18.0, 20.2, 22.8, 23.4, 23.7, 23.5, 21.2, 18.1, 16.5},
        {0.36, 0.40, 0.38, 0.37, 0.36, 0.20, 0.24, 0.24, 0.22, 0.29, 0.36, 0.36},
        {0.09, 0.07, 0.06, 0.05, 0.04, 0.07, 0.03, 0.02, 0.05, 0.05, 0.06, 0.08},
        {3.6, 3.7, 4.0, 4.2, 3.8, 3.0, 2.9, 2.8, 3.1, 3.5, 3.6, 3.6},
    },
}};

constexpr std::size_t indexOf(City city) { return static_cast<std::size_t>(city); }

// Values for the middle of every month that give the months their means again when straight lines join them
constexpr Months knotsOf(const Months& mean) {
    Months k = mean;
    for (int round = 0; round < 12; round++) {
        Months next{};
        for (std::size_t i = 0; i < 12; i++) {
            const double neighbours = k[(i + 11) % 12] + k[(i + 1) % 12];
            next[i] = k[i] + mean[i] - 0.125 * neighbours - 0.75 * k[i];
        }
        k = next;
    }
    return k;
}
struct Course {   // of the mean values through the year
    Months high, low, dewPoint, clear, cloudy, wind, deviation;
};
constexpr Course courseOf(const Between& b, const ClimateTable& c) {
    return {knotsOf(b.high),   knotsOf(b.low),  knotsOf(b.dewPoint), knotsOf(b.clear),
            knotsOf(b.cloudy), knotsOf(b.wind), knotsOf(c.deviation)};
}
constexpr std::array<Course, 2> kCourse = {courseOf(kBetween[0], kClimate[0]), courseOf(kBetween[1], kClimate[1])};

// Between the middles of which two months a moment lies
struct YearSpot {
    std::size_t a = 0, b = 0;
    double t = 0.0;
    double of(const Months& v) const { return lerp(v[a], v[b], t); }
};
YearSpot yearSpot(const Date& date, double dayPart) {
    const std::size_t m = static_cast<std::size_t>(date.month - 1);
    const double x = (date.day - 1 + dayPart) / daysInMonth(date.year, date.month) - 0.5;
    return x < 0.0 ? YearSpot{(m + 11) % 12, m, 1.0 + x} : YearSpot{m, (m + 1) % 12, x};
}

i64 dayOf(double unix) { return static_cast<i64>(std::floor((unix - kStandardTime) / kDay)); }
double startOf(i64 day) { return static_cast<double>(day) * kDay + kStandardTime; }

// The day's sunrise and sunset to a minute or two (Spencer 1971): enough for the course of the temperature, and far
// cheaper than sky.h
struct SunHours {
    double rise = 0.0, set = 0.0;   // unix
};
SunHours sunHours(City city, i64 day) {
    const Place place = placeOf(city);
    const double b = 2.0 * kPi * (dayOfYear(dateFromDays(day)) - 1) / 365.0;
    // minutes that a sundial is ahead of the clock
    const double sundial = 229.18 * (0.000075 + 0.001868 * std::cos(b) - 0.032077 * std::sin(b) -
                                     0.014615 * std::cos(2.0 * b) - 0.040849 * std::sin(2.0 * b));
    const double tilt = 0.006918 - 0.399912 * std::cos(b) + 0.070257 * std::sin(b) - 0.006758 * std::cos(2.0 * b) +
                        0.000907 * std::sin(2.0 * b) - 0.002697 * std::cos(3.0 * b) + 0.00148 * std::sin(3.0 * b);
    const double lat = place.latDeg * kDegToRad, horizon = std::sin(-0.8333 * kDegToRad);
    const double half = std::acos((horizon - std::sin(lat) * std::sin(tilt)) / (std::cos(lat) * std::cos(tilt)));
    const double noon = (static_cast<double>(day) + 0.5) * kDay - (4.0 * place.lonDeg + sundial) * kMinute;
    return {noon - half * kRadToDeg * 4.0 * kMinute, noon + half * kRadToDeg * 4.0 * kMinute};
}

// ---- noise ------------------------------------------------------------------------------------------------------------
// The share of a normal distribution below x
double normalShare(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

// Smooth noise with a normal distribution (mean 0, deviation 1) at every moment. It keeps the knots that one day needs.
class Noise {
public:
    Noise() = default;
    Noise(u64 seed, std::string_view name, double step, double from, double until)
        : step_(step), first_(static_cast<i64>(std::floor(from / step))) {
        const u64 own = seedFor(seed, name);
        const std::size_t n = static_cast<std::size_t>(static_cast<i64>(std::floor(until / step)) - first_ + 2);
        for (std::size_t i = 0; i < std::min(n, knots_.size()); i++) {
            knots_[i] = Rng(mixBits(own ^ mixBits(static_cast<u64>(first_ + static_cast<i64>(i))))).normal();
        }
    }
    double at(double unix) const {
        const double x = unix / step_ - static_cast<double>(first_);
        const std::size_t i = static_cast<std::size_t>(clampTo(x, 0.0, static_cast<double>(knots_.size() - 2)));
        const double w = smoothstep(0.0, 1.0, x - static_cast<double>(i)), v = 1.0 - w;
        return (v * knots_[i] + w * knots_[i + 1]) / std::sqrt(v * v + w * w);
    }

private:
    double step_ = kDay;
    i64 first_ = 0;
    std::array<double, 28> knots_{};   // (for steps of an hour and more)
};
// What wanders by itself, and how fast: the time between two knots in hours
enum Wander : std::size_t {
    kAirSlow, kAirFast, kAloft, kMoisture, kCoverSlow, kCoverMiddle, kCoverFast, kVeil, kBase,
    kWindSlow, kWindMiddle, kWindFast, kTurnSlow, kTurnFast, kHaze, kWanders
};
struct WanderSpec {
    std::string_view name;
    double hours;
};
constexpr std::array<WanderSpec, kWanders> kWanderSpecs = {{
    {"air.slow", 168.0}, {"air.fast", 62.0}, {"aloft", 20.0}, {"moisture", 30.0}, {"cover.slow", 16.0}, {"cover.middle", 5.0},
    {"cover.fast", 1.5}, {"veil", 7.0}, {"base", 6.0}, {"wind.slow", 14.0}, {"wind.middle", 4.0}, {"wind.fast", 1.0},
    {"turn.slow", 18.0}, {"turn.fast", 3.0}, {"haze", 50.0},
}};

// Quick flutter between -1 and 1, for what changes within minutes
double flutter(u64 seed, double step, double unix) {
    const double x = unix / step, k = std::floor(x);
    const i64 i = static_cast<i64>(k);
    auto value = [seed](i64 n) {
        const u64 bits = mixBits(seed ^ mixBits(static_cast<u64>(n)));
        return static_cast<double>(bits >> 11) / 4503599627370496.0 - 1.0;   // 53 bits over 2^52
    };
    return lerp(value(i), value(i + 1), smoothstep(0.0, 1.0, x - k));
}

// Turns a normal number into a wind speed of mean 1: speeds follow a Weibull distribution, here with an exponent of k
double breeze(double normal, double k) { return std::pow(-std::log(normalShare(-normal)), 1.0 / k) / 0.887; }

// Gives a normal distribution a long tail to the cold side; mean 0 and deviation 1 stay
double skewed(double g, double k) {
    if (k < 0.01) return g;
    const double e = std::exp(k * k);
    return -(std::exp(-k * g) - std::sqrt(e)) / std::sqrt(e * (e - 1.0));
}

// ---- events -----------------------------------------------------------------------------------------------------------
// Something that comes, stays and goes
struct Swell {
    double from = 0.0, full = 0.0, fade = 0.0, gone = 0.0;   // unix
    double at(double unix) const {
        if (unix <= from || unix >= gone) return 0.0;
        return (unix < full ? smoothstep(from, full, unix) : 1.0) * (unix > fade ? 1.0 - smoothstep(fade, gone, unix) : 1.0);
    }
};

// A burst of rain
struct Burst {
    double middle = 0.0, half = kHour, mm = 0.0;   // unix, half of its length in s, amount
    // mm/h; spread: the same water over a longer time (s), as it falls somewhere within a few kilometres
    double rate(double unix, double spread = 0.0) const {
        const double x = (unix - middle) / (half + spread), u = 1.0 - x * x;
        return u <= 0.0 ? 0.0 : mm * (35.0 / 32.0) * u * u * u * kHour / (half + spread);
    }
    double fallenUntil(double unix) const {   // mm
        const double x = clampTo((unix - middle) / half, -1.0, 1.0), y = x * x;
        return mm * (0.5 + (35.0 / 32.0) * x * (1.0 - y * (1.0 - y * (3.0 / 5.0 - y / 7.0))));
    }
};

// A front or a low that crosses the city, with the change of air it brings
struct Front {
    double passes = 0.0;     // unix, when the wind turns
    double contrast = 0.0;   // how much warmer the air is ahead of it and how much colder behind it, in deviations
    double aheadDeg = 0.0, behindDeg = 0.0, laterDeg = 0.0;   // the wind on both sides, and under the high that follows
    double blow = 1.0;                                        // how much stronger the wind blows
    Swell veil, sheet, damp;                              // high clouds ahead of it, the closed low layer, moist air
    double cover = 0.0, base = 0.0;                       // of the low layer
    double moist = 0.0;                                   // how far it lifts the dew point, K
    double warm = 0.0;                                    // how much milder the air of a big low is, K
    Swell mild, wet;                                      // when it is; when the rain cools the air
    std::array<Burst, 7> bursts;
    std::size_t burstCount = 0;
};

// A shower or a thunderstorm, with what it leaves behind
struct Shower {
    std::array<Burst, 3> bursts;
    Swell cloud, cool, blow, thunder;
    double cover = 0.0;                           // of the sky, 0 to 1
    double cooling = 0.0;                         // how far it cools the air towards its dew point, 0 to 1
    double outflow = 0.0, outflowFromDeg = 0.0;   // the gust front, m/s
    double flashes = 0.0;                         // a minute, at its height
};

struct FogNight {
    Swell when;
    double extinction = 0.0;   // 1/m, at its thickest
};

constexpr double frontEvery(City city) { return (city == City::NewYork ? 3.2 : 4.6) * kDay; }

// Amounts scatter like the square of a normal number: hourly records of both cities follow that closely. The cap touches
// one event in 5000.
double amountFactor(double normal) { return std::min(normal * normal, 14.0); }

Front frontOf(u64 seed, City city, i64 index) {
    Rng r(seedFor(seed, "front", static_cast<u64>(index)));
    const Habits& habits = kHabits[indexOf(city)];
    const Between& between = kBetween[indexOf(city)];
    const ClimateTable& climate = kClimate[indexOf(city)];
    const bool ny = city == City::NewYork;
    Front f;
    f.passes = (static_cast<double>(index) + 0.5 + r.range(-0.28, 0.28)) * frontEvery(city);
    const Date date = dateFromDays(dayOf(f.passes));
    const std::size_t m = static_cast<std::size_t>(date.month - 1);
    const bool frontal = r.chance(habits.frontal[m]), coastal = r.chance(habits.coastal[m]);
    const bool wet = r.chance(between.frontWet[m]);
    const double z = r.normal(), stretch = std::exp(0.35 * r.normal());
    const double winter = 0.5 + 0.5 * std::cos(2.0 * kPi * (static_cast<double>(m) - 0.5) / 12.0);   // 1 early in January
    auto about = [&r](double deg, double scatter) { return deg + scatter * r.normal(); };
    f.contrast = frontal ? r.range(0.2, 0.7) + 0.55 * std::min(std::fabs(z), 2.5) : r.range(-0.2, 0.3);
    f.blow = r.range(0.9, 1.4);
    if (ny) {
        f.aheadDeg = coastal ? about(55.0, 20.0) : about(188.0, 20.0);
        f.behindDeg = coastal ? about(335.0, 15.0) : about(315.0, 16.0);
        f.laterDeg = r.chance(habits.highNorth[m]) ? about(45.0, 15.0) : about(lerp(205.0, 295.0, winter), 25.0);
    } else {
        f.aheadDeg = frontal ? about(170.0, 18.0) : about(climate.windFromDeg[m] - 12.0, 25.0);
        f.behindDeg = frontal ? about(340.0, 15.0) : about(climate.windFromDeg[m] + 12.0, 25.0);
        f.laterDeg = about(climate.windFromDeg[m], 25.0);
    }

    const double wetFronts = daysInMonth(date.year, date.month) * kDay / frontEvery(city) * between.frontWet[m];
    const double mm = wet ? climate.rainMm[m] * habits.frontRain[m] / wetFronts * amountFactor(z) : 0.0;
    const double hours = clampTo(habits.rainHours[m] * std::pow(std::max(mm, 0.3), 0.54) * stretch, 0.8, 36.0);
    const double end = f.passes + (coastal ? r.range(0.0, 3.0) : r.range(-0.5, 1.0)) * kHour, start = end - hours * kHour;
    if (wet) {
        const std::size_t steady = static_cast<std::size_t>(clampTo(2.0 + hours / 3.0, 2.0, 6.0));
        const double piece = (end - start) / static_cast<double>(steady);
        // some fronts of New York's cooler half of the year end in hours of drizzle
        const double drizzleHours = r.range(3.0, 9.0);
        const double drizzle = ny && r.chance(0.5 * winter) ? drizzleHours * r.range(0.08, 0.25) : 0.0;   // mm
        const double rest = mm > 3.0 * drizzle ? mm - drizzle : mm;
        double sum = 0.0;
        for (std::size_t i = 0; i < steady; i++) {
            Burst& b = f.bursts[i];
            b.middle = start + piece * (static_cast<double>(i) + 0.5 + r.range(-0.15, 0.15));
            b.half = piece * r.range(0.8, 1.25);
            b.mm = r.range(0.3, 1.3);
            sum += b.mm;
        }
        for (std::size_t i = 0; i < steady; i++) f.bursts[i].mm *= rest / sum;
        f.burstCount = steady;
        if (rest < mm) f.bursts[f.burstCount++] = {end + 0.3 * drizzleHours * kHour, 0.6 * drizzleHours * kHour, drizzle};
    }

    const double lead = (ny ? lerp(4.0, 12.0, winter) : 4.0) * r.range(0.6, 1.4) * kHour;
    const double clearing = (coastal ? r.range(4.0, 12.0) : r.range(1.0, 5.0)) * kHour;
    f.cover = wet ? 1.0 : r.range(0.0, 0.85);
    f.base = (ny ? 420.0 : 800.0) * std::exp(0.45 * r.normal());
    f.veil = {start - 2.0 * lead, start - 0.8 * lead, start - 0.4 * lead, start};
    f.sheet = {start - 0.7 * lead, start - 0.15 * lead, end + 0.3 * clearing, end + clearing};
    f.damp = {start - 2.0 * lead, start, end + 1.0 * kHour, end + 12.0 * kHour};
    f.wet = {start - 0.5 * kHour, start + 0.35 * (end - start) + 0.5 * kHour, end, end + 6.0 * kHour};
    f.moist = ny ? lerp(3.0, 4.5, winter) : lerp(0.0, 3.0, winter);
    // The more rain, the milder the air that brings it: that is why only a quarter of January's water falls as snow
    f.warm = ny && wet ? 2.4 * winter * std::min(std::fabs(z), 2.5) : 0.0;
    f.mild = {start - 20.0 * kHour, start - 3.0 * kHour, end + 15.0 * kHour, end + 60.0 * kHour};
    return f;
}

constexpr std::size_t kShowersPerDay = 4;
// The showers of one day; returns how many there are
std::size_t showersOf(u64 seed, City city, i64 day, std::array<Shower, kShowersPerDay>& all) {
    const Habits& habits = kHabits[indexOf(city)];
    const Between& between = kBetween[indexOf(city)];
    const ClimateTable& climate = kClimate[indexOf(city)];
    const Date date = dateFromDays(day);
    const std::size_t m = static_cast<std::size_t>(date.month - 1);
    const bool ny = city == City::NewYork;
    const double midnight = startOf(day), noon = midnight + 0.5 * kDay;
    Rng r(seedFor(seed, "showers", static_cast<u64>(day)));
    // unsettled and quiet spells of days; the chance over all days stays that of the month
    const double mood = 0.6 * Noise(seed, "unsettled", 4.0 * kDay, noon, noon).at(noon) + 0.8 * r.normal();
    if (normalShare(mood) >= between.showerDay[m]) return 0;

    const double days = daysInMonth(date.year, date.month) * between.showerDay[m];
    const double mm = climate.rainMm[m] * (1.0 - habits.frontRain[m]) / days * amountFactor(r.normal());
    const bool thunder = r.chance(climate.thunderDays[m] / days);
    // one to four in a day
    const std::array<double, kShowersPerDay> often = {0.45, 0.30, 0.17, 0.08}, seldom = {0.62, 0.27, 0.11, 0.0};
    const bool tropical = !ny && habits.afternoon[m] > 0.4;
    const std::size_t count = 1 + static_cast<std::size_t>(std::max(0, r.weighted(tropical ? often : seldom)));
    // the usual hour, standard time (thunder reports by hour, 2009-2020)
    const double peak = ny ? 17.3 : 14.0, scatter = ny ? 2.4 : 1.9;
    const bool warmHours = r.chance(habits.afternoon[m]);
    const double mainHour = warmHours ? clampTo(peak + scatter * r.normal(), 8.0, 23.0) : r.range(0.0, 24.0);

    std::array<double, kShowersPerDay> part{};
    double sum = 0.0;
    for (std::size_t i = 0; i < count; i++) sum += part[i] = i == 0 ? r.range(0.6, 1.0) : r.unit() * r.unit();
    for (std::size_t i = 0; i < count; i++) {
        Shower& s = all[i];
        s = Shower{};
        const double own = mm * part[i] / sum;
        const double hour = i == 0 ? mainHour : (r.chance(0.7) ? mainHour + r.range(-3.0, 3.0) : r.range(0.0, 24.0));
        const double start = midnight + hour * kHour;
        const double minutes = 17.0 * std::pow(std::max(own, 0.1), 0.2) * std::exp(0.3 * r.normal());
        const double heavy = clampTo(minutes, 8.0, 75.0) * kMinute;   // s of the core; light rain trails after it for twice as long
        s.bursts[0] = {start + 0.28 * heavy, 0.28 * heavy, 0.45 * own};
        s.bursts[1] = {start + 0.50 * heavy, 0.50 * heavy, 0.42 * own};
        s.bursts[2] = {start + 1.60 * heavy, 1.20 * heavy, 0.13 * own};
        s.cloud = {start - 40.0 * kMinute, start - 8.0 * kMinute, start + 1.3 * heavy, start + 2.8 * heavy + 40.0 * kMinute};
        s.cool = {start - 8.0 * kMinute, start + 0.6 * heavy, start + heavy, start + heavy + 5.0 * kHour};
        s.blow = {start - 8.0 * kMinute, start - 1.0 * kMinute, start + 0.5 * heavy, start + 1.5 * heavy + 20.0 * kMinute};
        const bool loud = thunder && (i == 0 || r.chance(0.5));
        s.cover = std::min(0.98, 0.72 + 0.07 * std::sqrt(own));
        s.cooling = std::min(0.9, 0.45 + 0.12 * std::sqrt(own));
        s.outflow = std::min(14.0, (loud ? 4.0 : 1.5) + 0.9 * std::sqrt(own) * std::exp(0.3 * r.normal()));
        s.outflowFromDeg = 360.0 * r.unit();
        if (loud) {
            s.thunder = {start - 20.0 * kMinute, start + 0.2 * heavy, start + 0.7 * heavy,
                         start + 1.6 * heavy + 10.0 * kMinute};
            s.flashes = clampTo(2.2 * std::exp(0.8 * r.normal()), 0.4, 15.0);
        }
    }
    return count;
}

// Fog of a night or a morning; it may begin before midnight
FogNight fogOf(u64 seed, City city, i64 day) {
    const Date date = dateFromDays(day);
    const std::size_t m = static_cast<std::size_t>(date.month - 1);
    Rng r(seedFor(seed, "fog", static_cast<u64>(day)));
    FogNight f;
    if (!r.chance(kClimate[indexOf(city)].fogDays[m] / daysInMonth(date.year, date.month))) return f;
    const double full = startOf(day) + r.range(0.5, 6.0) * kHour, fade = full + r.range(1.0, 5.0) * kHour;
    f.when = {full - r.range(1.0, 2.5) * kHour, full, fade, fade + r.range(1.0, 2.5) * kHour};
    f.extinction = 3.912 / (80.0 * std::exp(1.3 * r.unit()));   // 80 to 290 m
    return f;
}

// ---- one day ----------------------------------------------------------------------------------------------------------
// Everything that touches a day. Neighbouring days agree where they meet: an event is the same in every day it reaches.
class Day {
public:
    Day(u64 seed, City city, i64 day);
    double start() const { return start_; }
    double end() const { return start_ + kDay; }
    WeatherState at(double unix) const;
    WeatherState usual(double unix) const;   // the month's mean temperature, dew point and wind at this hour, without events
    double waterMm() const;                  // rain and melted snow of the whole day
    bool showery(double unix) const;         // a shower is near: things change within minutes

private:
    // what the events do to the sky and the air at a moment
    struct Events {
        double water = 0.0, waterAround = 0.0;             // mm/h, here and on the average of the next kilometres
        double sheet = 0.0, veil = 0.0, tower = 0.0;       // covers of the sky: low layer, high clouds, shower clouds
        double sheetBase = 0.0;                            // the logarithm of its height in m
        double warm = 0.0, moist = 0.0;                    // K more of both, and of the dew point alone
        double cooling = 0.0, showerCooling = 0.0;         // how far rain closes the gap to the dew point, 0 to 1
        double blow = 0.0;                                 // how much more wind, share
        Vec2 outflow;                                      // gust fronts: where from (east, north), m/s
        double flashes = 0.0, foggy = 0.0, fog = 0.0;      // a minute; 0 to 1; 1/m
    };
    Events events(double unix) const;
    double warmth(double unix) const;
    double airMass(double unix) const;
    double windFrom(double unix) const;

    City city_;
    double start_;
    Date date_;
    u64 flutter_;
    SunHours before_, today_, after_;
    std::array<Front, 9> fronts_;
    std::size_t frontCount_ = 0;
    std::array<Shower, 3 * kShowersPerDay> showers_;
    std::size_t showerCount_ = 0;
    std::array<FogNight, 2> fogs_;
    std::array<Noise, kWanders> wander_;
};

Day::Day(u64 worldSeed, City city, i64 day) : city_(city), start_(startOf(day)), date_(dateFromDays(day)) {
    const u64 seed = seedFor(worldSeed, cityId(city));
    flutter_ = seedFor(seed, "flutter");
    before_ = sunHours(city, day - 1);
    today_ = sunHours(city, day);
    after_ = sunHours(city, day + 1);
    // the fronts from the last one before the day to the first one after it, and those whose clouds reach into it
    const double every = frontEvery(city), reach = 2.2 * kDay;
    const i64 first = static_cast<i64>(std::floor((start_ - reach) / every)) - 1;
    const i64 last = static_cast<i64>(std::floor((end() + reach) / every)) + 1;
    for (i64 i = first; i <= last && frontCount_ < fronts_.size(); i++) fronts_[frontCount_++] = frontOf(seed, city, i);
    for (i64 d = day - 1; d <= day + 1; d++) {
        std::array<Shower, kShowersPerDay> some;
        const std::size_t n = showersOf(seed, city, d, some);
        for (std::size_t i = 0; i < n; i++) {
            if (some[i].cool.gone > start_ && some[i].cloud.from < end()) showers_[showerCount_++] = some[i];
        }
    }
    fogs_ = {fogOf(seed, city, day), fogOf(seed, city, day + 1)};
    for (std::size_t i = 0; i < kWanders; i++) {
        wander_[i] = Noise(seed, kWanderSpecs[i].name, kWanderSpecs[i].hours * kHour, start_, end());
    }
}

// How far the sun has warmed the air: 0 at sunrise, 1 at the warmest hour, falling fast after sunset (Parton and Logan 1981)
double Day::warmth(double unix) const {
    // hours that the warmest time lags the sun's highest (hourly normals; Miami's sea breeze ends the warming early)
    const double lag = (city_ == City::NewYork ? 2.6 : 1.1) * kHour;
    if (unix >= today_.rise && unix <= today_.set) {
        return std::sin(kPi * (unix - today_.rise) / (today_.set - today_.rise + 2.0 * lag));
    }
    const SunHours& evening = unix < today_.rise ? before_ : today_;
    const double morning = unix < today_.rise ? today_.rise : after_.rise, day = evening.set - evening.rise;
    constexpr double kFall = 2.2;
    const double left = std::exp(-kFall * (unix - evening.set) / (morning - evening.set)), rest = std::exp(-kFall);
    return std::sin(kPi * day / (day + 2.0 * lag)) * (left - rest) / (1.0 - rest);
}

// The saw tooth of the fronts: warmer than usual ahead of a front (up to 1.7), colder behind it
double Day::airMass(double unix) const {
    std::size_t i = 0;
    while (i + 2 < frontCount_ && fronts_[i + 1].passes <= unix) i++;
    const Front &a = fronts_[i], &b = fronts_[i + 1];
    const double gap = b.passes - a.passes, fall = std::min(26.0 * kHour, 0.55 * gap), since = unix - a.passes;
    if (since < fall) return lerp(a.contrast, -a.contrast, smoothstep(0.0, fall, since));
    return lerp(-a.contrast, b.contrast, smoothstep(fall, gap, since));
}

double Day::windFrom(double unix) const {
    std::size_t i = 0;
    while (i + 2 < frontCount_ && fronts_[i + 1].passes <= unix) i++;
    const Front &a = fronts_[i], &b = fronts_[i + 1];
    constexpr double kTurn = 5.0 * kHour, kHold = 12.0 * kHour;
    const double gap = b.passes - a.passes, since = unix - a.passes, high = std::min(42.0 * kHour, 0.6 * gap);
    return a.aheadDeg + angleBetweenDeg(a.aheadDeg, a.behindDeg) * smoothstep(-kTurn, kTurn, since) +
           angleBetweenDeg(a.behindDeg, a.laterDeg) * smoothstep(std::min(kHold, 0.3 * gap), high, since) +
           angleBetweenDeg(a.laterDeg, b.aheadDeg) * smoothstep(high, gap - kTurn, since) +
           angleBetweenDeg(b.aheadDeg, b.behindDeg) * smoothstep(gap - kTurn, gap + kTurn, since);
}

bool Day::showery(double unix) const {
    for (std::size_t i = 0; i < showerCount_; i++) {
        if (unix > showers_[i].cloud.from && unix < showers_[i].cloud.gone) return true;
    }
    return false;
}

double Day::waterMm() const {
    double mm = 0.0;
    auto add = [&](const Burst& b) { mm += b.fallenUntil(end()) - b.fallenUntil(start_); };
    for (std::size_t i = 0; i < frontCount_; i++) {
        for (std::size_t k = 0; k < fronts_[i].burstCount; k++) add(fronts_[i].bursts[k]);
    }
    for (std::size_t i = 0; i < showerCount_; i++) {
        for (const Burst& b : showers_[i].bursts) add(b);
    }
    return mm;
}

// Two layers that do not know of each other
double cover(double a, double b) { return 1.0 - (1.0 - a) * (1.0 - b); }
// Turns an angle towards another one, by up to 90 degrees for share 1: the sum of two winds, so it never jumps
double pullDeg(double fromDeg, double toDeg, double share) {
    const double d = angleBetweenDeg(fromDeg, toDeg) * kDegToRad;
    return fromDeg + std::atan2(share * std::sin(d), 1.0 + share * std::cos(d)) * kRadToDeg;
}
// Always above 0, and nearly x for x of a few K
double positive(double x) { return 0.5 * (x + std::sqrt(x * x + 4.0)); }
double humidityOf(double celsius, double dewPoint) { return saturate(vapourPressure(dewPoint) / vapourPressure(celsius)); }

// Finishes a state: what follows from the rest
void settle(WeatherState& s) {
    s.humidity = humidityOf(s.temperature, s.dewPoint);
    s.visibility = visibilityFor(s.haze + s.fog + s.curtain);
    s.windFromDeg = wrapDeg(s.windFromDeg);
}

Day::Events Day::events(double unix) const {
    constexpr double kAround = 5.0 * kMinute;   // what a shower needs for the next 3 km
    Events e;
    double weight = 0.0, sum = 0.0;
    for (std::size_t i = 0; i < frontCount_; i++) {
        const Front& f = fronts_[i];
        const double hours = (unix - f.passes) / kHour;
        e.blow += (f.blow - 1.0) * smoothstep(-12.0, 0.0, hours) * (1.0 - smoothstep(12.0, 36.0, hours));
        for (std::size_t k = 0; k < f.burstCount; k++) {
            e.water += f.bursts[k].rate(unix);
            e.waterAround += f.bursts[k].rate(unix, kAround);
        }
        const double low = f.cover * f.sheet.at(unix);
        e.sheet = cover(e.sheet, low);
        e.veil = cover(e.veil, f.cover * f.veil.at(unix));
        e.moist = std::max(e.moist, f.moist * f.cover * f.damp.at(unix));
        e.warm = std::max(e.warm, f.warm * f.mild.at(unix));
        if (f.burstCount > 0) e.cooling = std::max(e.cooling, 0.85 * f.wet.at(unix));
        weight += low;
        sum += low * std::log(f.base);
    }
    e.sheetBase = weight > 0.0 ? sum / weight : 0.0;
    for (std::size_t i = 0; i < showerCount_; i++) {
        const Shower& s = showers_[i];
        if (unix < s.cloud.from || unix > s.cool.gone) continue;
        for (const Burst& b : s.bursts) {
            e.water += b.rate(unix);
            e.waterAround += b.rate(unix, kAround);
        }
        e.tower = cover(e.tower, s.cover * s.cloud.at(unix));
        e.showerCooling = std::max(e.showerCooling, s.cooling * s.cool.at(unix));
        const double gusty = s.outflow * s.blow.at(unix), loud = s.thunder.at(unix);
        e.outflow = e.outflow + Vec2{std::sin(s.outflowFromDeg * kDegToRad), std::cos(s.outflowFromDeg * kDegToRad)} * gusty;
        e.flashes += s.flashes * loud * loud;
    }
    for (const FogNight& f : fogs_) {
        const double w = f.when.at(unix);
        e.foggy = std::max(e.foggy, w);
        e.fog += f.extinction * w * w * w;
    }
    return e;
}

WeatherState Day::usual(double unix) const {
    const ClimateTable& climate = kClimate[indexOf(city_)];
    const YearSpot spot = yearSpot(date_, (unix - start_) / kDay);
    const double warm = warmth(unix), high = spot.of(climate.high), low = spot.of(climate.low);
    WeatherState s;
    s.temperature = lerp(low, high, warm);
    s.dewPoint = s.temperature - positive(s.temperature - spot.of(climate.dewPoint));
    s.cloudBase = clampTo(125.0 * (s.temperature - s.dewPoint), 600.0, 2500.0);
    s.wind = spot.of(climate.wind) * (1.0 + 1.9 * spot.of(kHabits[indexOf(city_)].windByDay) * (warm - 0.45));
    s.windFromDeg = city_ == City::NewYork ? lerp(300.0, 200.0, smoothstep(12.0, 24.0, high)) : 105.0;
    s.haze = 0.09 * kPerKm;
    return s;
}

WeatherState Day::at(double unix) const {
    const bool ny = city_ == City::NewYork;
    const Course& normal = kCourse[indexOf(city_)];
    const Habits& habits = kHabits[indexOf(city_)];
    const YearSpot spot = yearSpot(date_, (unix - start_) / kDay);
    const Events e = events(unix);
    const double warm = warmth(unix), byDay = smoothstep(0.1, 0.8, warm), air = airMass(unix);
    auto wander = [&](Wander w) { return wander_[w].at(unix); };
    WeatherState s;

    // ---- how much cloud: what the normals leave between the events, and the events' own
    const double coverSlow = wander(kCoverSlow);
    const double luck = normalShare(0.75 * coverSlow + 0.5 * wander(kCoverMiddle) + 0.433 * wander(kCoverFast));
    const double midday = spot.of(habits.middayClear), clear = spot.of(normal.clear) * lerp(2.0 - midday, midday, byDay);
    const double grey = 1.0 - spot.of(normal.cloudy);
    // without any cloud: a third of the clear nights, hardly ever by day (hourly reports)
    const double empty = lerp(ny ? 0.38 : 0.18, 0.05, byDay);
    double sky = 0.0;
    if (luck < clear) sky = lerp(0.0, 0.25, smoothstep(empty, 1.0, luck / clear));
    else if (luck < grey) sky = lerp(0.25, 0.87, (luck - clear) / (grey - clear));
    else sky = lerp(0.87, 1.0, saturate((luck - grey) / (0.3 * (1.0 - grey))));
    s.cloudCover = cover(cover(cover(sky, e.sheet), 0.7 * e.veil), e.tower);
    s.cloudCover = cover(s.cloudCover, 0.9 * e.foggy * e.foggy);

    // ---- temperature and moisture of the air mass. Miami's winter has a long tail to the cold side.
    const double high = spot.of(normal.high), low = spot.of(normal.low), scatter = spot.of(normal.deviation);
    const double tail = ny ? 0.0 : clampTo(0.12 * (scatter - 1.0), 0.0, 0.35);
    const double drift = skewed(0.84 * wander(kAirFast) + 0.54 * wander(kAirSlow), tail);
    // Behind New York's fronts the air is above all drier; its warmth lasts for days with the rain of a big low (reports of
    // the 24 hours around 174 rains of 10 mm and more: 9 K less dew point, but only 3 K less temperature)
    const double anomaly = scatter * (0.92 * drift + (ny ? 0.30 : 0.80) * air) + e.warm;
    // clouds keep the days cool and the nights warm
    const double shade = lerp(normalShare(coverSlow), 1.0, e.sheet), swing = 1.0 - (ny ? 0.55 : 0.35) * (shade - 0.6);
    // The highs scatter more than the lows from spring to autumn in New York; less in Miami, where the sea takes the edge off
    const double lean = ny ? lerp(0.05, 0.5, smoothstep(6.0, 22.0, high)) : -0.25;
    double temperature = 0.5 * (high + low) + 0.5 * (high - low) * (1.0 - 0.027 * scatter) * swing * (2.0 * warm - 1.0) +
                         anomaly * (1.0 + lean * (warm - 0.5));
    const double moisture = anomaly + scatter * (0.62 * wander(kMoisture) + (ny ? 0.35 : 0.15) * air) + e.moist;
    double gap = positive(temperature - spot.of(normal.dewPoint) - moisture);   // between temperature and dew point

    // Rain cools the air towards its wet bulb temperature, where vapour and heat share the way. A shower brings cold air
    // down from its cloud besides, and the dew point stays (hourly reports of both cities).
    const double byHeat = lerp(0.4, 0.72, saturate(temperature / 22.0));
    double closing = std::max(0.0, gap - 1.6) * e.cooling;
    temperature -= byHeat * closing;
    gap -= closing;
    closing = std::max(0.0, gap - 1.6) * e.showerCooling;
    temperature -= closing;
    gap -= closing;
    gap = lerp(gap, 0.2, e.foggy);
    s.temperature = temperature;
    s.dewPoint = temperature - gap;

    // ---- rain or snow, by the wet bulb temperature: half and half at 0.7 degrees, give or take what the air above is like
    // (weather reports of LaGuardia 2009-2020)
    const double gusts = 0.2 * flutter(flutter_, 90.0, unix) + 0.2 * flutter(flutter_ ^ 1u, 200.0, unix);
    const double wetBulb = temperature - 0.4 * gap;   // (near freezing)
    const double water = e.water * (1.0 + gusts), frozen = 1.0 - smoothstep(-0.8, 2.2, wetBulb - 0.9 * wander(kAloft));
    s.rain = water * (1.0 - frozen);
    s.snow = water * frozen;
    s.curtain = rainExtinction(e.waterAround * (1.0 - frozen)) + snowExtinction(e.waterAround * frozen);

    // ---- kinds of clouds, by how much of the sky each covers. In Miami the thick covers are high ones (3 of 4 overcast
    // summer hours have their ceiling above 3 km), in New York mostly low ones.
    const double overcast = smoothstep(0.8, 1.0, sky);
    const double height = ny ? 0.8 * smoothstep(0.3, 0.7, sky) - overcast : 1.2 * smoothstep(0.3, 0.8, sky);
    const double highPart = smoothstep(-1.2, 1.8, wander(kVeil) + height);
    const double heaped = lerp(ny ? 0.5 : 0.8, 1.0, byDay) * (1.0 - 0.95 * smoothstep(0.7, 1.0, sky));
    const double own = sky + 0.06, below = own * (1.0 - highPart);
    const double thin = own * highPart + 0.7 * e.veil, cumulus = below * heaped, layers = below * (1.0 - heaped);
    const double sheet = 1.5 * e.sheet, ground = 1.5 * e.foggy, tower = 3.0 * e.tower;
    const double sum = thin + cumulus + layers + sheet + ground + tower;
    s.clouds = {thin / sum, cumulus / sum, (layers + sheet + ground) / sum, tower / sum};
    // Rising air reaches its dew point after 125 m for each K of the gap. Layers: ceilings of dry overcast hours.
    const double heapBase = std::log(clampTo(125.0 * gap + 300.0 * (1.0 - byDay), 250.0, 2500.0));
    const double layerBase = std::log(1300.0) + 0.7 * std::min(wander(kBase), 2.2);
    const double bases = (cumulus + 0.02) * heapBase + layers * layerBase + sheet * e.sheetBase + ground * std::log(60.0) +
                         tower * std::log(ny ? 900.0 : 750.0);
    s.cloudBase = std::exp(bases / (cumulus + 0.02 + layers + sheet + ground + tower));

    // ---- what one sees through: dust, smoke and salt, which swell in moist air (Kasten 1969), and droplets
    const double humid = std::min(humidityOf(temperature, s.dewPoint), 0.95), swell = std::pow((1.0 - humid) / 0.4, -0.5);
    s.haze = (0.012 + (ny ? 0.055 : 0.065) * std::exp(0.45 * wander(kHaze) + 0.3 * air) * swell) * kPerKm;
    // Mist in nearly saturated air: half of New York's dry hours with a gap of 1.5 K have less than 10 km, one in seven at
    // 2.5 K, hardly any above 4 K, and Miami's far cleaner air hardly any at all. Rain washes it out.
    const double damp = ny ? 2.0 * std::exp(-1.25 * gap) : 0.05 * std::exp(-0.5 * gap);
    const double mist = damp * std::exp(-1.2 * wander(kBase)) / (1.0 + 3.0 * s.curtain / kPerKm);
    s.fog = e.fog + mist / (1.0 + mist / 3.0) * kPerKm;

    // ---- wind
    const double luckOfWind = 0.75 * wander(kWindSlow) + 0.5 * wander(kWindMiddle) + 0.433 * wander(kWindFast);
    const double ofTheHour = 1.0 + 1.9 * spot.of(habits.windByDay) * (warm - 0.45);
    const double usualWind = spot.of(normal.wind) * ofTheHour * (1.0 + e.blow) * (1.0 - 0.65 * e.foggy);
    const double steady = usualWind * breeze(luckOfWind, 2.5);
    const double gustFront = length(e.outflow);
    s.wind = std::sqrt(steady * steady + gustFront * gustFront);
    s.gust = steady * (ny ? 1.45 : 1.55) + 1.75 * (s.wind - steady);
    // the land is warmer than the sea: a breeze from the harbour and the ocean, in New York only in the warm season
    const double seaBreeze = 0.6 * (ny ? smoothstep(12.0, 24.0, high) : 1.0) * byDay * (1.0 - e.sheet);
    const double from = windFrom(unix) + 20.0 * wander(kTurnSlow) + lerp(30.0, 14.0, byDay) * wander(kTurnFast);
    const double gustFrontDeg = std::atan2(e.outflow.x, e.outflow.y) * kRadToDeg;
    s.windFromDeg = pullDeg(pullDeg(from, ny ? 170.0 : 110.0, seaBreeze), gustFrontDeg, 0.85 * saturate(gustFront / 4.0));

    s.lightning = e.flashes;
    settle(s);
    return s;
}
}  // namespace

// ---- moist air --------------------------------------------------------------------------------------------------------
double vapourPressure(double celsius) { return 0.61094 * std::exp(17.625 * celsius / (celsius + 243.04)); }

// Marshall and Palmer's drops with an extinction efficiency of 2: see RainDrops in wetness.h
double rainExtinction(double rain) { return rain <= 0.0 ? 0.0 : 0.365 * kPerKm * std::pow(rain, 0.63); }

// A fit to visibility and melted snow in LaGuardia's hourly reports 2009-2020: 2.4 km at 0.25 mm/h, 1.1 km at 1.2, 0.8 km
// at 4. Snow of the same rate differs by a factor of 3 and more with its crystals (Rasmussen and others 1999).
double snowExtinction(double snow) { return snow <= 0.0 ? 0.0 : 3.26 * kPerKm * std::pow(snow, 0.45); }

double freshSnowCm(const WeatherState& s) {
    const double density = 67.9 + 51.3 * std::exp(std::min(s.temperature, 0.0) / 2.6);   // kg/m3
    const double wetBulb = s.temperature - 0.4 * (s.temperature - s.dewPoint);
    return s.snow * 100.0 / density * (1.0 - smoothstep(-1.2, 0.4, wetBulb));
}

Climate climateOf(City city, i32 month) {
    const ClimateTable& t = kClimate[indexOf(city)];
    const std::size_t m = static_cast<std::size_t>(clampTo(month, 1, 12) - 1);
    Climate c;
    c.high = t.high[m];
    c.low = t.low[m];
    c.dewPoint = t.dewPoint[m];
    c.deviation = t.deviation[m];
    c.rainMm = t.rainMm[m];
    c.rainDays = t.rainDays[m];
    c.snowCm = t.snowCm[m];
    c.snowDays = t.snowDays[m];
    c.thunderDays = t.thunderDays[m];
    c.fogDays = t.fogDays[m];
    c.clear = t.clear[m];
    c.partly = t.partly[m];
    c.cloudy = 1.0 - c.clear - c.partly;
    c.wind = t.wind[m];
    c.windFromDeg = t.windFromDeg[m];
    return c;
}

WeatherState weatherAt(u64 seed, City city, double unix) { return Day(seed, city, dayOf(unix)).at(unix); }

std::vector<WeatherState> weatherRun(u64 seed, City city, double from, double stepSeconds, i32 count) {
    std::vector<WeatherState> run;
    if (count <= 0) return run;
    run.reserve(static_cast<std::size_t>(count));
    i64 current = dayOf(from);
    Day day(seed, city, current);
    for (i32 i = 0; i < count; i++) {
        const double unix = from + stepSeconds * i;
        if (const i64 d = dayOf(unix); d != current) {
            current = d;
            day = Day(seed, city, d);
        }
        run.push_back(day.at(unix));
    }
    return run;
}

WeatherDay weatherOfDay(u64 seed, City city, const Date& date) {
    const Day day(seed, city, daysFromDate(date));
    WeatherDay d;
    d.high = -100.0;
    d.low = 100.0;
    d.visibility = 1e6;
    double steps = 0.0;
    auto look = [&d](const WeatherState& s) {
        d.high = std::max(d.high, s.temperature);
        d.low = std::min(d.low, s.temperature);
        d.gust = std::max(d.gust, s.gust);
        d.visibility = std::min(d.visibility, s.visibility);
    };
    look(day.at(day.end() - 1.0));
    for (double t = day.start(); t < day.end();) {
        const double step = day.showery(t) || day.showery(t + 30.0 * kMinute) ? 5.0 * kMinute : 30.0 * kMinute;
        const WeatherState s = day.at(t);
        look(s);
        d.cloudCover += s.cloudCover * step;
        d.thunder = d.thunder || s.lightning > 0.1;
        d.fog = d.fog || visibilityFor(s.fog + s.haze) <= 402.0;
        d.snowCm += freshSnowCm(s) * step / kHour;
        steps += step;
        t += step;
    }
    d.cloudCover /= steps;
    d.waterMm = day.waterMm();
    return d;
}

// ---- kinds ------------------------------------------------------------------------------------------------------------
namespace {
constexpr std::array<std::string_view, kWeatherKinds.size()> kKindIds = {
    "clear", "fair", "overcast", "haze", "fog", "drizzle", "rain", "shower", "thunderstorm", "snow"};
// As the National Weather Service reports them. Fog: one sees less than 5/8 of a mile, mist and haze: up to 6 miles.
constexpr double kFogBelow = 1000.0, kDenseFogBelow = 402.0, kHazeBelow = 9656.0;   // m
// Rain is light up to 0.10 inch an hour and heavy above 0.30
constexpr double kLightRain = 2.54, kHeavyRain = 7.62;   // mm/h
// Snow is light when one sees more than half a mile, and heavy at a quarter or less
constexpr double kLightSnowAbove = 805.0, kHeavySnowBelow = 402.0;   // m
// The key for light, moderate or heavy rain of this kind
struct Strengths {
    std::string_view light, moderate, heavy;
};
std::string_view byRate(double rain, const Strengths& keys) {
    return rain <= kLightRain ? keys.light : (rain <= kHeavyRain ? keys.moderate : keys.heavy);
}
}  // namespace

std::string_view weatherId(WeatherKind kind) { return kKindIds[static_cast<std::size_t>(kind)]; }

WeatherKind weatherKind(const WeatherState& s) {
    if (s.lightning > 0.1) return WeatherKind::Thunderstorm;
    if (s.rain + s.snow >= 0.05) {
        if (s.snow > s.rain) return WeatherKind::Snow;
        if (s.clouds.cumulus + s.clouds.storm > 0.5) return WeatherKind::Shower;
        return s.rain < 0.4 ? WeatherKind::Drizzle : WeatherKind::Rain;
    }
    if (s.visibility < kFogBelow) return WeatherKind::Fog;
    if (s.visibility < kHazeBelow) return WeatherKind::Haze;
    if (s.cloudCover >= 0.87) return WeatherKind::Overcast;
    return s.cloudCover > 0.25 ? WeatherKind::Fair : WeatherKind::Clear;
}

std::string_view weatherTextKey(const WeatherState& s) {
    switch (weatherKind(s)) {
        case WeatherKind::Clear: return "weather.clear";
        case WeatherKind::Fair: return "weather.fair";
        case WeatherKind::Overcast: return "weather.overcast";
        case WeatherKind::Haze: return s.humidity > 0.9 ? "weather.mist" : "weather.haze";
        case WeatherKind::Fog: return s.visibility <= kDenseFogBelow ? "weather.fog.dense" : "weather.fog";
        case WeatherKind::Drizzle: return "weather.drizzle";
        case WeatherKind::Rain: return byRate(s.rain, {"weather.rain.light", "weather.rain", "weather.rain.heavy"});
        case WeatherKind::Shower: return byRate(s.rain, {"weather.shower.light", "weather.shower", "weather.shower.heavy"});
        case WeatherKind::Thunderstorm:
            if (s.rain + s.snow < 0.05) return "weather.thunder";
            return byRate(s.rain, {"weather.thunderstorm", "weather.thunderstorm", "weather.thunderstorm.heavy"});
        case WeatherKind::Snow:
            if (s.visibility > kLightSnowAbove) return "weather.snow.light";
            return s.visibility > kHeavySnowBelow ? "weather.snow" : "weather.snow.heavy";
    }
    return "weather.clear";
}

std::vector<WeatherSpell> weatherSpells(u64 seed, City city, double from, double until) {
    constexpr double kStep = 5.0 * kMinute, kWorthTelling = 20.0 * kMinute;
    const i32 count = static_cast<i32>(std::ceil(std::max(0.0, until - from) / kStep));
    const std::vector<WeatherState> run = weatherRun(seed, city, from, kStep, count);
    std::vector<WeatherSpell> all, told;
    auto add = [](std::vector<WeatherSpell>& to, const WeatherSpell& s) {
        if (to.empty() || to.back().kind != s.kind) to.push_back(s);
        to.back().until = s.until;
    };
    for (std::size_t i = 0; i < run.size(); i++) {
        const double t = from + kStep * static_cast<double>(i);
        add(all, {weatherKind(run[i]), t, std::min(until, t + kStep)});
    }
    for (WeatherSpell s : all) {
        const bool sudden = s.kind == WeatherKind::Shower || s.kind == WeatherKind::Thunderstorm;
        if (!told.empty() && !sudden && s.until - s.from < kWorthTelling) s.kind = told.back().kind;
        add(told, s);
    }
    return told;
}

// ---- weather to order -------------------------------------------------------------------------------------------------
namespace {
// From a (share 0) to b (share 1) in equal ratios
double grow(double a, double b, double share) { return a * std::pow(b / a, share); }
}  // namespace

WeatherState typicalWeather(WeatherKind kind, double strength, City city, double unix) {
    const double k = saturate(strength);
    const Day day(0, city, dayOf(unix));
    WeatherState s = day.usual(unix);
    double gap = s.temperature - s.dewPoint;
    auto rainy = [&](double rate) {   // rain cools the air towards its dew point
        s.rain = rate;
        const double closed = std::max(0.0, gap - 1.6) * 0.8;
        s.temperature -= 0.6 * closed;
        gap -= closed;
    };
    switch (kind) {
        case WeatherKind::Clear:
            s.cloudCover = 0.2 * (1.0 - k);
            s.clouds = {0.5, 0.5, 0.0, 0.0};
            break;
        case WeatherKind::Fair:
            s.cloudCover = lerp(0.3, 0.7, k);
            s.clouds = {0.1, 0.9, 0.0, 0.0};
            break;
        case WeatherKind::Overcast:
            s.cloudCover = lerp(0.9, 1.0, k);
            s.clouds = {0.1, 0.0, 0.9, 0.0};
            s.cloudBase = grow(1500.0, 400.0, k);
            break;
        case WeatherKind::Haze:
            s.cloudCover = 0.15;
            s.clouds = {0.8, 0.2, 0.0, 0.0};
            s.haze = 3.912 / grow(9000.0, 2500.0, k);
            s.wind *= 0.6;
            break;
        case WeatherKind::Fog:
            s.cloudCover = 0.95;
            s.clouds = {0.0, 0.0, 1.0, 0.0};
            s.cloudBase = 60.0;
            s.fog = 3.912 / grow(800.0, 60.0, k);
            s.wind *= 0.3;
            gap = 0.2;
            break;
        case WeatherKind::Drizzle:
            rainy(lerp(0.1, 0.38, k));
            s.cloudCover = 1.0;
            s.clouds = {0.0, 0.0, 1.0, 0.0};
            s.cloudBase = grow(400.0, 150.0, k);
            s.fog = lerp(0.2, 0.9, k) * kPerKm;
            break;
        case WeatherKind::Rain:
            rainy(grow(0.8, 12.0, k));
            s.cloudCover = 1.0;
            s.clouds = {0.0, 0.0, 1.0, 0.0};
            s.cloudBase = grow(700.0, 250.0, k);
            s.wind *= lerp(1.0, 1.6, k);
            break;
        case WeatherKind::Shower:
            rainy(grow(3.0, 60.0, k));
            s.cloudCover = lerp(0.75, 0.95, k);
            s.clouds = {0.05, 0.45, 0.05, 0.45};
            s.cloudBase = 800.0;
            s.wind += lerp(1.0, 5.0, k);
            break;
        case WeatherKind::Thunderstorm:
            rainy(grow(8.0, 110.0, k));
            s.cloudCover = lerp(0.9, 1.0, k);
            s.clouds = {0.0, 0.05, 0.05, 0.9};
            s.cloudBase = 800.0;
            s.wind += lerp(2.0, 10.0, k);
            s.lightning = grow(1.0, 15.0, k);
            break;
        case WeatherKind::Snow:
            s.snow = grow(0.2, 4.0, k);
            s.cloudCover = 1.0;
            s.clouds = {0.0, 0.0, 1.0, 0.0};
            s.cloudBase = grow(700.0, 250.0, k);
            s.temperature = std::min(s.temperature, -1.5);
            gap = 1.0;
            break;
    }
    s.dewPoint = s.temperature - gap;
    s.curtain = rainExtinction(s.rain) + snowExtinction(s.snow);
    const bool gusty = kind == WeatherKind::Shower || kind == WeatherKind::Thunderstorm;
    s.gust = s.wind * (gusty ? 1.8 : 1.5);
    settle(s);
    return s;
}

namespace {
// b, seen from a's side of the circle: turns the shorter way when like is 0, and keeps to a turn near like otherwise
double turnDeg(double a, double b, double like) { return like + angleBetweenDeg(like, b - a); }

WeatherState mixTurning(const WeatherState& a, const WeatherState& b, double t, double turn) {
    if (t <= 0.0) return a;
    if (t >= 1.0) return b;
    // what the eye judges by ratios changes by equal ratios: how far one sees, how high the clouds are
    auto ratio = [t](double x, double y, double floor) { return grow(x + floor, y + floor, t) - floor; };
    WeatherState s;
    s.cloudCover = lerp(a.cloudCover, b.cloudCover, t);
    s.cloudBase = ratio(a.cloudBase, b.cloudBase, 0.0);
    s.clouds = {lerp(a.clouds.thin, b.clouds.thin, t), lerp(a.clouds.cumulus, b.clouds.cumulus, t),
                lerp(a.clouds.stratus, b.clouds.stratus, t), lerp(a.clouds.storm, b.clouds.storm, t)};
    s.rain = lerp(a.rain, b.rain, t);
    s.snow = lerp(a.snow, b.snow, t);
    s.haze = ratio(a.haze, b.haze, 0.0);
    s.fog = std::max(0.0, ratio(a.fog, b.fog, 0.02 * kPerKm));
    s.curtain = std::max(0.0, ratio(a.curtain, b.curtain, 0.02 * kPerKm));
    s.windFromDeg = a.windFromDeg + t * turn;
    s.wind = lerp(a.wind, b.wind, t);
    s.gust = lerp(a.gust, b.gust, t);
    s.temperature = lerp(a.temperature, b.temperature, t);
    s.dewPoint = lerp(a.dewPoint, b.dewPoint, t);
    s.lightning = lerp(a.lightning, b.lightning, t);
    settle(s);
    return s;
}
}  // namespace

WeatherState mixWeather(const WeatherState& a, const WeatherState& b, double t) {
    return mixTurning(a, b, t, angleBetweenDeg(a.windFromDeg, b.windFromDeg));
}

WeatherScene weatherScene(WeatherPreset preset) {
    WeatherScene scene;
    WeatherState& s = scene.state;
    switch (preset) {
        case WeatherPreset::None: break;
        case WeatherPreset::RainyAutumnNightNewYork:   // the warm side of a low offshore, late in October
            scene.id = "nyc.rain_autumn_night";
            scene.city = City::NewYork;
            scene.unix = unixFromEastern({{2026, 10, 24}, 22, 30, 0.0});
            s.cloudCover = 1.0;
            s.cloudBase = 350.0;
            s.clouds = {0.0, 0.0, 1.0, 0.0};
            s.rain = 4.0;
            s.haze = 0.08 * kPerKm;
            s.fog = 0.10 * kPerKm;
            s.windFromDeg = 60.0;
            s.wind = 4.5;
            s.gust = 7.5;
            s.temperature = 11.5;
            s.dewPoint = 10.0;
            break;
        case WeatherPreset::HazySunsetMiami:   // the trade wind season, a quarter of an hour before the sun sets
            scene.id = "miami.haze_sunset";
            scene.city = City::Miami;
            scene.unix = unixFromEastern({{2026, 4, 18}, 19, 28, 0.0});
            s.cloudCover = 0.12;
            s.cloudBase = 900.0;
            s.clouds = {0.55, 0.45, 0.0, 0.0};
            s.haze = 3.912 / 15000.0;
            s.windFromDeg = 110.0;
            s.wind = 3.5;
            s.gust = 5.2;
            s.temperature = 25.5;
            s.dewPoint = 19.0;
            break;
    }
    s.curtain = rainExtinction(s.rain) + snowExtinction(s.snow);
    settle(s);
    return scene;
}

WeatherState weatherAt(u64 seed, City city, double unix, const ForcedWeather& forced) {
    const double change = forced.changeSeconds;
    auto done = [change](double since) {
        if (change <= 0.0) return since >= 0.0 ? 1.0 : 0.0;
        return smoothstep(0.0, change, since);
    };
    const double share = done(unix - forced.from) * (1.0 - done(unix - forced.until));
    auto target = [&](double t) {
        if (forced.preset != WeatherPreset::None) return weatherScene(forced.preset).state;
        return typicalWeather(forced.kind, forced.strength, city, t);
    };
    if (share <= 0.0) return weatherAt(seed, city, unix);
    if (share >= 1.0) return target(unix);
    // The wind turns the way that was shorter when the change began, whatever the natural wind does meanwhile
    const double began = unix < forced.until ? forced.from : forced.until;
    const double like = angleBetweenDeg(weatherAt(seed, city, began).windFromDeg, target(began).windFromDeg);
    const WeatherState a = weatherAt(seed, city, unix), b = target(unix);
    return mixTurning(a, b, share, turnDeg(a.windFromDeg, b.windFromDeg, like));
}

}  // namespace bl
