#include "bl/sky.h"

namespace bl {

namespace {
constexpr double kDay = 86400.0;
constexpr double kMeanMoonKm = 384400.0;

double sinDeg(double d) { return std::sin(d * kDegToRad); }
double cosDeg(double d) { return std::cos(d * kDegToRad); }

struct Equatorial {
    double raDeg = 0.0, decDeg = 0.0;
};
struct Horizontal {
    double elevationDeg = 0.0, azimuthDeg = 0.0, hourAngleDeg = 0.0;   // geometric, without refraction
};

// Days since the epoch J2000 (2000-01-01 12:00), in the even time of the orbits: 69 s ahead of UTC these years
double daysJ2000(double unix) { return (unix - 946728000.0) / kDay; }
double centuries(double unix) { return (daysJ2000(unix) + 69.0 / kDay) / 36525.0; }

double obliquityDeg(double t) { return 23.4392911 - 0.0130042 * t + 0.00256 * cosDeg(125.04 - 1934.136 * t); }

Equatorial fromEcliptic(double lonDeg, double latDeg, double t) {
    const double e = obliquityDeg(t);
    Equatorial q;
    q.raDeg = std::atan2(sinDeg(lonDeg) * cosDeg(e) - std::tan(latDeg * kDegToRad) * sinDeg(e), cosDeg(lonDeg)) * kRadToDeg;
    q.decDeg = std::asin(clampTo(sinDeg(latDeg) * cosDeg(e) + cosDeg(latDeg) * sinDeg(e) * sinDeg(lonDeg), -1.0, 1.0)) * kRadToDeg;
    return q;
}

Horizontal fromEquatorial(const Equatorial& q, double unix, const Place& place) {
    const double sidereal = 280.46061837 + 360.98564736629 * daysJ2000(unix) + place.lonDeg;
    const double h = angleBetweenDeg(0.0, wrapDeg(sidereal - q.raDeg));
    Horizontal r;
    r.hourAngleDeg = h;
    const double s = sinDeg(place.latDeg) * sinDeg(q.decDeg) + cosDeg(place.latDeg) * cosDeg(q.decDeg) * cosDeg(h);
    r.elevationDeg = std::asin(clampTo(s, -1.0, 1.0)) * kRadToDeg;
    r.azimuthDeg = wrapDeg(std::atan2(-sinDeg(h), std::tan(q.decDeg * kDegToRad) * cosDeg(place.latDeg) - sinDeg(place.latDeg) * cosDeg(h)) * kRadToDeg);
    return r;
}

Horizontal sunGeometric(double unix, const Place& place) {
    const double t = centuries(unix);
    const double l0 = 280.46646 + t * (36000.76983 + t * 0.0003032), m = 357.52911 + t * (35999.05029 - t * 0.0001537);
    const double c = (1.914602 - t * (0.004817 + t * 0.000014)) * sinDeg(m) + (0.019993 - 0.000101 * t) * sinDeg(2.0 * m) + 0.000289 * sinDeg(3.0 * m);
    const double lon = l0 + c - 0.00569 - 0.00478 * sinDeg(125.04 - 1934.136 * t);
    return fromEquatorial(fromEcliptic(lon, 0.0, t), unix, place);
}

// How far the air lifts something at this true elevation (Saemundsson), fading out below the horizon
double refractionDeg(double elevationDeg) {
    if (elevationDeg < -2.0) return 0.0;
    const double h = std::max(elevationDeg, -1.0);
    const double r = 1.02 / std::tan((h + 10.3 / (h + 5.11)) * kDegToRad) / 60.0;
    return std::max(0.0, r) * (elevationDeg < -1.0 ? elevationDeg + 2.0 : 1.0);
}

// Air masses the light passes on its way down (Kasten and Young 1989)
double airMass(double elevationDeg) {
    const double a = std::max(elevationDeg, 0.0);
    return 1.0 / (sinDeg(a) + 0.50572 * std::pow(a + 6.07995, -1.6364));
}

// Clear twilight on level ground in lux by the sun's elevation (Explanatory Supplement to the Astronomical Almanac)
struct Twilight {
    double elevationDeg, lux;
};
constexpr std::array<Twilight, 6> kTwilight = {{{-18.0, 0.000651}, {-12.0, 0.00831}, {-6.0, 3.40}, {-5.0, 10.8}, {-0.8, 453.0}, {0.0, 800.0}}};
}  // namespace

SkyPosition sunPosition(double unix, const Place& place) {
    const Horizontal h = sunGeometric(unix, place);
    return {h.elevationDeg + refractionDeg(h.elevationDeg), h.azimuthDeg};
}

MoonState moonState(double unix, const Place& place) {
    const double t = centuries(unix);
    const double lp = 218.3164477 + 481267.88123421 * t, d = 297.8501921 + 445267.1114034 * t, m = 357.5291092 + 35999.0502909 * t;
    const double mp = 134.9633964 + 477198.8675055 * t, f = 93.2720950 + 483202.0175233 * t;
    const double lon = lp + 6.288774 * sinDeg(mp) + 1.274027 * sinDeg(2 * d - mp) + 0.658314 * sinDeg(2 * d) + 0.213618 * sinDeg(2 * mp) -
                       0.185116 * sinDeg(m) - 0.114332 * sinDeg(2 * f) + 0.058793 * sinDeg(2 * d - 2 * mp) + 0.057066 * sinDeg(2 * d - m - mp) +
                       0.053322 * sinDeg(2 * d + mp) + 0.045758 * sinDeg(2 * d - m) - 0.040923 * sinDeg(m - mp) - 0.034720 * sinDeg(d) -
                       0.030383 * sinDeg(m + mp);
    const double lat = 5.128122 * sinDeg(f) + 0.280602 * sinDeg(mp + f) + 0.277693 * sinDeg(mp - f) + 0.173237 * sinDeg(2 * d - f) +
                       0.055413 * sinDeg(2 * d - mp + f) + 0.046271 * sinDeg(2 * d - mp - f) + 0.032573 * sinDeg(2 * d + f) + 0.017198 * sinDeg(2 * mp + f);
    MoonState s;
    s.distanceKm = 385000.56 - 20905.355 * cosDeg(mp) - 3699.111 * cosDeg(2 * d - mp) - 2955.968 * cosDeg(2 * d) - 569.925 * cosDeg(2 * mp);
    const Horizontal h = fromEquatorial(fromEcliptic(lon, lat, t), unix, place);
    // seen from the ground, not from the earth's centre: up to a degree lower
    const double parallax = std::asin(6378.14 / s.distanceKm) * kRadToDeg * cosDeg(h.elevationDeg);
    const double el = h.elevationDeg - parallax;
    s.position = {el + refractionDeg(el), h.azimuthDeg};
    const double i = 180.0 - d - 6.289 * sinDeg(mp) + 2.100 * sinDeg(m) - 1.274 * sinDeg(2 * d - mp) - 0.658 * sinDeg(2 * d) - 0.214 * sinDeg(2 * mp) -
                     0.110 * sinDeg(d);
    s.phaseAngleDeg = std::fabs(angleBetweenDeg(0.0, wrapDeg(i)));
    s.illuminated = 0.5 * (1.0 + cosDeg(s.phaseAngleDeg));
    s.waxing = wrapDeg(d) < 180.0;
    return s;
}

SunTimes sunTimes(const Date& easternDate, const Place& place) {
    SunTimes r;
    r.noon = unixFromEastern({easternDate, 12, 0, 0.0});
    for (int i = 0; i < 4; i++) r.noon -= sunGeometric(r.noon, place).hourAngleDeg * 240.0;
    // the moment between a night's deepest point and noon when the sun's centre passes this elevation
    auto crossing = [&](double elevationDeg, double direction) {
        double below = r.noon + direction * kDay * 0.5, above = r.noon;
        for (int i = 0; i < 40; i++) {
            const double mid = 0.5 * (below + above);
            (sunGeometric(mid, place).elevationDeg < elevationDeg ? below : above) = mid;
        }
        return 0.5 * (below + above);
    };
    constexpr double kUpperEdge = -0.8333, kCivil = -6.0;
    r.sunrise = crossing(kUpperEdge, -1.0);
    r.sunset = crossing(kUpperEdge, 1.0);
    r.dawn = crossing(kCivil, -1.0);
    r.dusk = crossing(kCivil, 1.0);
    return r;
}

double sunLuxAboveAir(i32 day) { return 127500.0 * (1.0 + 0.034 * std::cos(2.0 * kPi * (day - 2) / 365.0)); }

double sunLuxAtGround(double elevationDeg, i32 day, double extinction) {
    // the disc is half a degree wide: it goes down over that much
    const double disc = saturate((elevationDeg + 0.27) / 0.54);
    return disc <= 0.0 ? 0.0 : disc * sunLuxAboveAir(day) * std::exp(-extinction * airMass(elevationDeg));
}

double skyLux(double el, double cloudCover) {
    const double cover = saturate(cloudCover);
    // IES: clear, half covered, overcast. The clear sky's root law is infinitely steep at the horizon, which would switch
    // the light off at sunset: its start is rounded.
    const double s = std::max(0.0, sinDeg(el)), start = std::sqrt(0.02);
    const double root = (std::sqrt(s + 0.02) - start) / (std::sqrt(1.02) - start);
    const double clear = 800.0 + 15500.0 * root, partly = 300.0 + 45000.0 * s, overcast = 300.0 + 21000.0 * s;
    const double day = cover < 0.5 ? lerp(clear, partly, cover * 2.0) : lerp(partly, overcast, cover * 2.0 - 1.0);
    if (el >= 0.0) return day;
    if (el <= kTwilight[0].elevationDeg) return kTwilight[0].lux * day / 800.0;
    double lux = kTwilight.back().lux;
    for (std::size_t i = 1; i < kTwilight.size(); i++) {
        if (el > kTwilight[i].elevationDeg) continue;
        const Twilight &a = kTwilight[i - 1], &b = kTwilight[i];
        lux = std::exp(lerp(std::log(a.lux), std::log(b.lux), inverseLerp(a.elevationDeg, b.elevationDeg, el)));
        break;
    }
    return lux * day / 800.0;   // (at the horizon `day` is 800 for a clear sky and 300 under clouds)
}

double moonLux(const MoonState& moon) {
    if (moon.position.elevationDeg <= -0.3) return 0.0;
    // Allen, "Astrophysical Quantities": the moon's magnitude by its phase; -14.18 is the magnitude of one lux
    const double p = moon.phaseAngleDeg, magnitude = -12.73 + 0.026 * p + 4e-9 * p * p * p * p;
    const double near = kMeanMoonKm / moon.distanceKm, up = saturate((moon.position.elevationDeg + 0.3) / 0.6);
    return up * std::pow(10.0, -0.4 * (magnitude + 14.18)) * near * near * std::exp(-0.21 * airMass(moon.position.elevationDeg));
}

double cityGlowLux(City city, double cloudCover) {
    // Estimates from maps of the night sky's brightness: about 20 mcd/m2 overhead in Lower Manhattan and half of that over
    // Miami Beach on clear nights, brighter near the horizon; low clouds send back six to eight times as much
    const double clear = city == City::NewYork ? 0.10 : 0.05, overcast = city == City::NewYork ? 0.80 : 0.32;
    return lerp(clear, overcast, saturate(cloudCover));
}

double ev100ForLux(double lux) { return std::log2(std::max(lux, 1e-9) * 0.18 / kPi / 0.125); }

SkyState skyState(double unix, City city, double cloudCover) {
    const Place place = placeOf(city);
    const double cover = saturate(cloudCover);
    const i32 day = dayOfYear(easternFromUnix(unix).date);
    SkyState s;
    s.sun = sunPosition(unix, place);
    s.moon = moonState(unix, place);
    s.sunLuxAboveAir = sunLuxAboveAir(day);
    // direct light: hazier with more clouds, gone under a closed sky
    const double through = 1.0 - smoothstep(0.55, 0.95, cover), extinction = lerp(0.21, 0.80, std::min(1.0, cover * 2.0));
    const double sun = through * sunLuxAtGround(s.sun.elevationDeg, day, extinction) * std::max(0.0, sinDeg(s.sun.elevationDeg));
    const double moon = through * moonLux(s.moon) * std::max(0.0, sinDeg(s.moon.position.elevationDeg));
    s.groundLux = sun + skyLux(s.sun.elevationDeg, cover) + moon + cityGlowLux(city, cover);
    s.exposureEv100 = ev100ForLux(s.groundLux);
    s.night = s.groundLux < 15.0;
    return s;
}

}  // namespace bl
