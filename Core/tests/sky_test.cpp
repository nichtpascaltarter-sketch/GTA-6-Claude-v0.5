#include "bl/sky.h"
#include "test.h"

using namespace bl;

// Reference values from PyEphem, an independent library (Tools/tests/make_sky_reference.py)
struct SkyReference {
    double unix;
    City city;
    double sunEl, sunAz, moonEl, moonAz, moonLit, moonKm;
};
static constexpr SkyReference kSky[] = {
    // sun elevation and azimuth, moon elevation and azimuth, the moon's lit part, its distance
    {1782061200.0, City::NewYork, 72.728, 181.647, 1.43, 93.34, 0.480, 387090},
    {1782061200.0, City::Miami, 84.401, 113.538, -2.24, 90.04, 0.480, 387616},
    {1797888000.0, City::NewYork, 1.420, 237.259, 22.75, 76.66, 0.929, 360021},
    {1797888000.0, City::Miami, 13.730, 235.108, 13.36, 68.87, 0.929, 361011},
    {1798083000.0, City::NewYork, -65.108, 307.486, 66.49, 118.66, 0.999, 350841},
    {1798083000.0, City::Miami, -64.954, 269.488, 63.70, 80.35, 0.999, 350971},
    {1805022000.0, City::NewYork, -1.551, 91.058, -21.71, 16.98, 0.365, 377158},
    {1805022000.0, City::Miami, -7.791, 89.039, -37.31, 12.98, 0.365, 378672},
    {1814660100.0, City::NewYork, 2.039, 299.183, 2.02, 302.22, 0.001, 358742},
    {1814660100.0, City::Miami, -0.041, 295.946, -0.72, 299.13, 0.001, 359095},
    {1821710700.0, City::NewYork, 40.497, 137.611, 41.07, 271.24, 0.481, 368698},
    {1821710700.0, City::Miami, 45.926, 120.169, 44.46, 282.61, 0.481, 368423},
    {1835463900.0, City::NewYork, 34.812, 216.032, 62.13, 151.18, 0.167, 392441},
    {1835463900.0, City::Miami, 49.865, 216.986, 68.95, 114.91, 0.167, 392133},
    {1919914200.0, City::NewYork, -62.120, 26.796, -7.56, 262.45, 0.581, 379909},
    {1919914200.0, City::Miami, -77.698, 30.769, 0.47, 258.37, 0.581, 379067},
};
struct TimesReference {
    Date date;
    City city;
    double sunrise, sunset, dawn, dusk;
};
static constexpr TimesReference kTimes[] = {
    {{2026, 6, 21}, City::NewYork, 1782033901, 1782088242, 1782031896, 1782090248},
    {{2026, 6, 21}, City::Miami, 1782037791, 1782087295, 1782036229, 1782088857},
    {{2026, 12, 21}, City::NewYork, 1797855393, 1797888708, 1797853533, 1797890568},
    {{2026, 12, 21}, City::Miami, 1797854569, 1797892474, 1797853056, 1797893987},
    {{2027, 3, 14}, City::NewYork, 1805022574, 1805065290, 1805020940, 1805066927},
    {{2027, 3, 14}, City::Miami, 1805023857, 1805066931, 1805022481, 1805068309},
    {{2027, 11, 7}, City::NewYork, 1825587191, 1825623942, 1825585463, 1825625669},
    {{2027, 11, 7}, City::Miami, 1825587165, 1825626922, 1825585728, 1825628358},
};

BL_TEST(sky_positions) {
    for (const SkyReference& r : kSky) {
        const Place p = placeOf(r.city);
        const SkyPosition sun = sunPosition(r.unix, p);
        // (the reference bends the light by a degree far below the horizon too; here that fades out, as nobody sees it)
        BL_NEAR(sun.elevationDeg, r.sunEl, r.sunEl > 5.0 ? 0.03 : (r.sunEl > -1.0 ? 0.12 : 1.5));
        BL_NEAR(angleBetweenDeg(sun.azimuthDeg, r.sunAz) * std::cos(r.sunEl * kDegToRad), 0.0, 0.03);
        const MoonState moon = moonState(r.unix, p);
        BL_NEAR(moon.position.elevationDeg, r.moonEl, r.moonEl > 5.0 ? 0.35 : (r.moonEl > -1.0 ? 0.6 : 1.7));
        BL_NEAR(angleBetweenDeg(moon.position.azimuthDeg, r.moonAz) * std::cos(r.moonEl * kDegToRad), 0.0, 0.35);
        BL_NEAR(moon.illuminated, r.moonLit, 0.01);
        BL_NEAR(moon.distanceKm, r.moonKm, 7500.0);   // (the reference counts from the ground, this one from the earth's centre)
    }
}

BL_TEST(sky_times_of_the_day) {
    for (const TimesReference& r : kTimes) {
        const SunTimes t = sunTimes(r.date, placeOf(r.city));
        BL_NEAR(t.sunrise, r.sunrise, 20.0);
        BL_NEAR(t.sunset, r.sunset, 20.0);
        BL_NEAR(t.dawn, r.dawn, 20.0);
        BL_NEAR(t.dusk, r.dusk, 20.0);
        BL_EXPECT(easternFromUnix(t.sunrise).date == r.date && easternFromUnix(t.sunset).date == r.date);
        BL_EXPECT(t.dawn < t.sunrise && t.sunrise < t.noon && t.noon < t.sunset && t.sunset < t.dusk);
    }
}

BL_TEST(sky_light_of_the_day) {
    // noon in June: about 100,000 lux from the sun in both cities, as the brief asks
    for (const City c : kCities) {
        const double noon = sunTimes({2027, 6, 21}, placeOf(c)).noon;
        BL_NEAR(sunLuxAtGround(sunPosition(noon, placeOf(c)).elevationDeg, 172), 100000.0, 3000.0);
        const SkyState s = skyState(noon, c, 0.0);
        BL_EXPECT(s.groundLux > 105000.0 && s.groundLux < 120000.0 && !s.night);
        BL_NEAR(s.exposureEv100, 15.6, 0.4);   // the photographer's "sunny 16" is 15
        // under a closed sky a day is five times darker, and has no direct sun
        BL_NEAR(skyState(noon, c, 1.0).groundLux, 20000.0, 3000.0);
    }
    BL_EXPECT(sunLuxAboveAir(3) > 131000.0 && sunLuxAboveAir(185) < 123500.0);
    BL_EXPECT(sunLuxAtGround(-1.0, 100) == 0.0 && sunLuxAtGround(5.0, 100, 0.8) < sunLuxAtGround(5.0, 100));
}

BL_TEST(sky_light_goes_down_without_steps) {
    // from noon to midnight in one-minute steps: never a jump, and street lamps switch on once, after sunset
    for (const City c : kCities) {
        for (const double cover : {0.0, 0.4, 1.0}) {
            const SunTimes t = sunTimes({2026, 11, 9}, placeOf(c));   // new moon
            double before = skyState(t.noon, c, cover).groundLux;
            int switches = 0;
            bool night = false;
            for (double u = t.noon + 60.0; u < t.noon + 43200.0; u += 60.0) {
                const SkyState s = skyState(u, c, cover);
                BL_EXPECT(s.groundLux <= before * 1.0001 && s.groundLux > before * 0.70);
                if (s.night != night) {
                    switches++;
                    BL_EXPECT(u > t.sunset && u < t.dusk + 300.0);
                }
                night = s.night;
                before = s.groundLux;
            }
            BL_EXPECT(switches == 1 && night);
        }
    }
}

BL_TEST(sky_moonlight) {
    MoonState m;
    m.position = {80.0, 180.0};
    m.phaseAngleDeg = 0.0;
    const double full = moonLux(m);
    BL_NEAR(full, 0.215, 0.03);
    m.phaseAngleDeg = 90.0;
    BL_EXPECT(moonLux(m) < full * 0.12);   // half a moon gives far less than half the light
    m.position.elevationDeg = -1.0;
    BL_EXPECT(moonLux(m) == 0.0);
    // Christmas Eve 2026 has a full moon close to the earth
    const MoonState now = moonState(1798083000.0, placeOf(City::NewYork));
    BL_EXPECT(now.illuminated > 0.99 && now.distanceKm < 362000.0);
    BL_EXPECT(cityGlowLux(City::NewYork, 1.0) > cityGlowLux(City::NewYork, 0.0) && cityGlowLux(City::Miami, 0.5) < cityGlowLux(City::NewYork, 0.5));
    BL_NEAR(ev100ForLux(2.18), 0.0, 0.01);
}
