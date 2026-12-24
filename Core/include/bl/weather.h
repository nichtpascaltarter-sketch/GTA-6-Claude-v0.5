// The weather of both cities at any moment: a pure function of the game's seed, the city and the time. Nothing has to run
// and nothing but the seed has to be saved, and time may jump in both directions. Fronts, lows, showers, thunderstorms and
// fog are drawn from each month's published climate (sources in weather.cpp); between them everything changes smoothly.
#pragma once
#include "bl/base.h"
#include "bl/time.h"

namespace bl {

// ---- the climate ------------------------------------------------------------------------------------------------------
// What a month is like, on the average of the years 1991 to 2020
struct Climate {
    double high = 0.0, low = 0.0;   // the mean day's highest and lowest temperature, degrees Celsius
    double dewPoint = 0.0;          // degrees Celsius
    double deviation = 0.0;         // how far the days' mean temperatures scatter around the normal (standard deviation), K
    double rainMm = 0.0;            // rain and melted snow
    double rainDays = 0.0;          // days with 0.25 mm (0.01 inch) or more
    double snowCm = 0.0;            // fresh snow
    double snowDays = 0.0;          // days with 0.25 cm (0.1 inch) of it or more
    double thunderDays = 0.0;       // days on which thunder is heard
    double fogDays = 0.0;           // days on which one sees 400 m (a quarter mile) or less at some time
    double clear = 0.0, partly = 0.0, cloudy = 0.0;   // shares of the time with 0 to 2, 3 to 7 and 8 eighths of cloud
    double wind = 0.0;              // m/s, 10 m above open ground
    double windFromDeg = 0.0;       // the direction of the mean wind
};
Climate climateOf(City city, i32 month);   // month 1 to 12

// ---- the state --------------------------------------------------------------------------------------------------------
// What the clouds are: shares that add up to 1
struct CloudMix {
    double thin = 0.0;      // high veils
    double cumulus = 1.0;   // heaps with flat bases
    double stratus = 0.0;   // a grey sheet, also the one that rains for hours
    double storm = 0.0;     // towers that bring showers and thunder
};

struct WeatherState {
    double cloudCover = 0.0;     // 0 to 1
    double cloudBase = 1500.0;   // m above the ground, of the lowest clouds (thin ones do not count, they are high up)
    CloudMix clouds;
    double rain = 0.0;           // mm/h
    double snow = 0.0;           // mm/h of water (about 1 cm/h of fresh snow for each mm/h)
    double haze = 6e-5;          // extinction of the hazy air, 1/m
    double fog = 0.0;            // extinction of fog, mist and drizzle droplets, 1/m
    double curtain = 0.0;        // extinction of the rain and snow in the next kilometres, 1/m: seen before the first drops
    double visibility = 60000.0; // m: what haze, fog and the curtain leave together
    double windFromDeg = 0.0;    // where the wind comes from
    double wind = 0.0;           // m/s, 10 m above open ground; between houses about half
    double gust = 0.0;           // m/s, the strongest gusts of these minutes
    double temperature = 15.0;   // degrees Celsius, in the shade
    double dewPoint = 7.0;       // degrees Celsius, never above the temperature
    double humidity = 0.6;       // relative, 0 to 1
    double lightning = 0.0;      // flashes a minute within about 10 km, as far as thunder is heard
};

WeatherState weatherAt(u64 seed, City city, double unix);
// The same for count moments in a row, much cheaper than one by one
std::vector<WeatherState> weatherRun(u64 seed, City city, double from, double stepSeconds, i32 count);

// The most that a value changes from one game second to the next
struct WeatherPace {
    static constexpr double cloudCover = 0.004;
    static constexpr double cloudBase = 0.02;     // share of itself
    static constexpr double cloudShare = 0.01;    // of a kind of cloud
    static constexpr double rain = 1.0;           // mm/h, at the edge of a cloudburst
    static constexpr double snow = 0.05;          // mm/h
    static constexpr double visibility = 0.05;    // share of itself
    static constexpr double wind = 0.15;          // m/s
    static constexpr double windFromDeg = 2.0;    // when a gust front arrives
    static constexpr double temperature = 0.02;   // K
    static constexpr double humidity = 0.002;
    static constexpr double lightning = 0.05;     // flashes a minute
};

// ---- kinds ------------------------------------------------------------------------------------------------------------
enum class WeatherKind : u8 { Clear = 0, Fair, Overcast, Haze, Fog, Drizzle, Rain, Shower, Thunderstorm, Snow };
inline constexpr std::array<WeatherKind, 10> kWeatherKinds = {
    WeatherKind::Clear, WeatherKind::Fair, WeatherKind::Overcast, WeatherKind::Haze, WeatherKind::Fog,
    WeatherKind::Drizzle, WeatherKind::Rain, WeatherKind::Shower, WeatherKind::Thunderstorm, WeatherKind::Snow};
std::string_view weatherId(WeatherKind kind);   // "clear", "thunderstorm"
// What a person would call this weather
WeatherKind weatherKind(const WeatherState& s);
// The string table key for it, with its strength: "weather.rain.light"
std::string_view weatherTextKey(const WeatherState& s);

// Weather of one kind, for the radio, the phone and people's plans. What lasts less than 20 minutes counts with what was
// before it, except showers and thunderstorms.
struct WeatherSpell {
    WeatherKind kind = WeatherKind::Clear;
    double from = 0.0, until = 0.0;   // unix, to within 5 minutes
};
std::vector<WeatherSpell> weatherSpells(u64 seed, City city, double from, double until);

// A day at a glance, for newspapers and for the comparison with the climate. As in the records of the weather service it
// lasts from midnight to midnight Eastern Standard Time, in summer too.
struct WeatherDay {
    double high = 0.0, low = 0.0;   // degrees Celsius
    double waterMm = 0.0;           // rain and melted snow
    double snowCm = 0.0;            // fresh snow
    double gust = 0.0;              // m/s, the strongest
    double visibility = 0.0;        // m, the worst
    double cloudCover = 0.0;        // the mean
    bool thunder = false, fog = false;   // fog: 400 m or less in fog, not in rain or snow
};
WeatherDay weatherOfDay(u64 seed, City city, const Date& day);

// ---- weather to order -------------------------------------------------------------------------------------------------
// A typical state of this kind for the city, the season and the hour. strength 0 (just about) to 1 (as strong as people
// there remember it).
WeatherState typicalWeather(WeatherKind kind, double strength, City city, double unix);
// From a (t = 0) to b (t = 1); the wind turns the shorter way
WeatherState mixWeather(const WeatherState& a, const WeatherState& b, double t);

enum class WeatherPreset : u8 { None = 0, RainyAutumnNightNewYork, HazySunsetMiami };
inline constexpr std::array<WeatherPreset, 2> kWeatherPresets = {WeatherPreset::RainyAutumnNightNewYork,
                                                                 WeatherPreset::HazySunsetMiami};
struct WeatherScene {
    std::string_view id;   // "nyc.rain_autumn_night"
    City city = City::NewYork;
    double unix = 0.0;     // a moment that goes with it
    WeatherState state;
};
WeatherScene weatherScene(WeatherPreset preset);

// Missions, tests and the photo mode put this over the natural weather. Plain data: a save can keep it.
struct ForcedWeather {
    WeatherKind kind = WeatherKind::Clear;
    double strength = 0.5;
    WeatherPreset preset = WeatherPreset::None;   // counts instead of kind and strength when set
    double from = 0.0;                            // unix, when the change begins
    double changeSeconds = 600.0;                 // how long it takes, in and out; 0 switches at once
    double until = std::numeric_limits<double>::infinity();   // unix, when the way back to the natural weather begins
};
WeatherState weatherAt(u64 seed, City city, double unix, const ForcedWeather& forced);

// ---- moist air --------------------------------------------------------------------------------------------------------
// The most water vapour that air holds over water, kPa (Magnus formula, Alduchov and Eskridge 1996)
double vapourPressure(double celsius);
// The visibility for an extinction in 1/m: where a black thing keeps 2 % of its contrast with the sky (Koschmieder)
constexpr double visibilityFor(double extinction) { return 3.912 / extinction; }
// Extinction of falling rain and snow in 1/m, for mm/h of water
double rainExtinction(double rain);
double snowExtinction(double snow);
// How fast fresh snow grows on cold ground, cm/h: its density by the temperature (Hedstrom and Pomeroy 1998); it melts
// above about 0.5 degrees
double freshSnowCm(const WeatherState& s);

}  // namespace bl
