// Where the sun and the moon stand and how much light they and the sky give, for a real place, date and time.
// Positions follow Meeus, "Astronomical Algorithms" (sun within 0.02 degrees, moon within 0.3 degrees); the light of the
// day follows the IES daylight equations, the light of the night measured values, named in sky.cpp.
#pragma once
#include "bl/base.h"
#include "bl/time.h"

namespace bl {

struct Place {
    double latDeg = 0.0, lonDeg = 0.0;   // north and east are positive
};
// The two first corners: Lower Manhattan by the Brooklyn Bridge, and Ocean Drive
constexpr Place placeOf(City c) { return c == City::NewYork ? Place{40.7078, -74.0012} : Place{25.7800, -80.1302}; }

struct SkyPosition {
    double elevationDeg = 0.0;   // above the horizon, with the air's refraction
    double azimuthDeg = 0.0;     // clockwise from north
};
SkyPosition sunPosition(double unix, const Place& place);

struct MoonState {
    SkyPosition position;
    double illuminated = 0.0;       // the lit part of its disc, 0 to 1
    double phaseAngleDeg = 180.0;   // 0 full moon, 180 new moon
    bool waxing = true;
    double distanceKm = 384400.0;
};
MoonState moonState(double unix, const Place& place);

// The day's times for the date on the wall in Eastern time. Neither city has a day without sunrise.
struct SunTimes {
    double sunrise = 0.0, noon = 0.0, sunset = 0.0;   // unix; the sun's upper edge at the horizon, its highest point
    double dawn = 0.0, dusk = 0.0;                    // civil twilight: the sun 6 degrees below the horizon
};
SunTimes sunTimes(const Date& easternDate, const Place& place);

// ---- light, in lux ----------------------------------------------------------------------------------------------------
// The sun above the air on this day, on a surface that faces it: what Unreal's directional light needs when the sky
// atmosphere takes care of the way through the air
double sunLuxAboveAir(i32 dayOfYear);
// The same at the ground. extinction: 0.21 for clear air, more in haze (0.8 for a partly cloudy sky).
double sunLuxAtGround(double elevationDeg, i32 dayOfYear, double extinction = 0.21);
// The sky alone on level ground, by day and in twilight. cloudCover 0 to 1.
double skyLux(double sunElevationDeg, double cloudCover);
// The moon on a surface that faces it, at the ground in clear air
double moonLux(const MoonState& moon);
// The city's own light that comes back from the sky onto level ground at night: more under low clouds
double cityGlowLux(City city, double cloudCover);

// Everything the sky needs at a moment
struct SkyState {
    SkyPosition sun;
    MoonState moon;
    double sunLuxAboveAir = 0.0;
    double groundLux = 0.0;       // sun, sky, moon and city glow on level, open ground under these clouds
    double exposureEv100 = 0.0;   // for a camera that meters that ground as middle grey
    bool night = false;           // street lamps are on: they switch at about 15 lux, a little after sunset
};
SkyState skyState(double unix, City city, double cloudCover);

// The exposure that shows a surface of this illuminance and a reflectance of 18 % as middle grey (ISO 100, K = 12.5)
double ev100ForLux(double lux);

}  // namespace bl
