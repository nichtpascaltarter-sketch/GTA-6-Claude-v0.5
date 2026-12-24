"""Reference values for Core's sky from PyEphem, an independent library (pip install ephem). Prints the tables that
Core/tests/sky_test.cpp holds; run it again only to add places or times."""
import calendar
import math

import ephem

PLACES = {"nyc": (40.7078, -74.0012), "miami": (25.7800, -80.1302)}


def observer(place, unix, refraction=True):
    o = ephem.Observer()
    o.lat, o.lon = str(PLACES[place][0]), str(PLACES[place][1])
    o.elevation = 0
    o.pressure = 1010 if refraction else 0
    o.temp = 10
    o.date = ephem.Date(unix / 86400.0 + 25567.5)  # days since 1899-12-31 12:00
    return o


def unix(y, mo, d, h=0, mi=0):
    return calendar.timegm((y, mo, d, h, mi, 0))


def from_ephem(d):
    return (float(d) - 25567.5) * 86400.0


TIMES = [(2026, 6, 21, 17, 0), (2026, 12, 21, 21, 20), (2026, 12, 24, 3, 30), (2027, 3, 14, 11, 0), (2027, 7, 4, 0, 15),
         (2027, 9, 23, 14, 45), (2028, 2, 29, 19, 5), (2030, 11, 3, 5, 30)]
print("// unix, place, sun elevation and azimuth, moon elevation and azimuth, moon lit part, moon distance in km")
for t in TIMES:
    u = unix(*t)
    for p in PLACES:
        o = observer(p, u)
        sun, moon = ephem.Sun(o), ephem.Moon(o)
        print("    {%.1f, City::%s, %.3f, %.3f, %.2f, %.2f, %.3f, %.0f}," % (
            u, "NewYork" if p == "nyc" else "Miami", math.degrees(sun.alt), math.degrees(sun.az), math.degrees(moon.alt),
            math.degrees(moon.az), moon.phase / 100.0, moon.earth_distance * 149597870.7))
print("// date, place, sunrise, sunset, civil dawn, civil dusk (unix)")
for d in [(2026, 6, 21), (2026, 12, 21), (2027, 3, 14), (2027, 11, 7)]:
    for p in PLACES:
        noonish = unix(*d, 17)
        o = observer(p, noonish, refraction=False)
        o.horizon = "-0:50"
        rise, sets = o.previous_rising(ephem.Sun(), use_center=True), o.next_setting(ephem.Sun(), use_center=True)
        o.horizon = "-6"
        dawn, dusk = o.previous_rising(ephem.Sun(), use_center=True), o.next_setting(ephem.Sun(), use_center=True)
        print("    {{%d, %d, %d}, City::%s, %.0f, %.0f, %.0f, %.0f}," % (
            *d, "NewYork" if p == "nyc" else "Miami", from_ephem(rise), from_ephem(sets), from_ephem(dawn), from_ephem(dusk)))
