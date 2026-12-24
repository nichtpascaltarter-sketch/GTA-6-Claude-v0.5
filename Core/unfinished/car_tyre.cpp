#include "bl/car.h"

// Tyres on the ground. Sources:
// - peak and sliding friction by ground and water: Wong, "Theory of Ground Vehicles"; the Bosch automotive handbook's table
//   by speed and water; a German thesis on tyres on wet roads (2004) with peak friction by speed, tread and pavement
// - paint: British pendulum values of wet markings (18 to 52, a wet road has 60 and more)
// - aquaplaning: NASA TN D-2056 (Horne 1963): 6.35 sqrt(pressure in kPa) km/h in deep water; how it depends on tread and
//   depth is fitted to the thesis above, with Gengenbach's root law and Gallaway's formula (FHWA-RD-79-31) as a guide
namespace bl {

namespace {
constexpr std::array<SurfaceSpec, kSurfaceCount> kGround = {{
    // grip, rolling, wet loss, more of it at 100 km/h, slip scale, slide
    {1.00, 0.012, 0.17, 0.25, 1.0, 1.00},    // asphalt
    {0.93, 0.014, 0.26, 0.28, 1.0, 0.97},    // worn asphalt: polished stones, bleeding tar
    {0.95, 0.012, 0.21, 0.27, 1.0, 1.00},    // concrete
    {0.85, 0.020, 0.45, 0.15, 1.0, 0.92},    // brick and stone sett
    {0.70, 0.012, 0.50, 0.20, 1.0, 0.90},    // steel plate and grating (new plates must have 0.35 wet; worn ones have less)
    {0.88, 0.012, 0.50, 0.12, 1.0, 0.92},    // painted marking
    {0.45, 0.060, 0.45, 0.10, 1.8, 1.15},    // grass
    {0.42, 0.180, 0.00, 0.00, 2.5, 1.28},    // sand
    {0.66, 0.040, 0.32, 0.08, 1.6, 1.18},    // dirt
    {0.26, 0.030, 0.20, 0.05, 1.5, 1.08},    // packed snow
    {0.11, 0.012, 0.50, 0.00, 0.6, 0.80},    // ice
}};
// A film this deep takes half of what a deep one takes, mm: the road's roughness
constexpr double kFilmMm = 0.15;
// Afloat, the water itself still drags at the tyre a little
constexpr double kAfloatGrip = 0.04;
}  // namespace

const SurfaceSpec& surfaceSpec(Surface s) {
    const std::size_t i = static_cast<std::size_t>(s);
    return kGround[i < kGround.size() ? i : 0];
}

double aquaplaningKmh(const TyreSpec& t, double waterMm) {
    if (waterMm < 0.05) return 1000.0;
    const double deep = 6.35 * std::sqrt(std::max(t.pressureKpa, 50.0)) * (0.93 + 0.055 * clampTo(t.treadMm, 0.0, 10.0));
    return std::min(1000.0, deep * std::pow(3.0 / waterMm, 0.4));
}

TyreGrip tyreGrip(const TyreSpec& t, Surface s, double waterMm, double speed) {
    const SurfaceSpec& ground = surfaceSpec(s);
    const double water = std::max(0.0, waterMm), v = std::fabs(speed);
    TyreGrip g;
    double film = 1.0;   // what a film leaves of the grip
    g.slide = t.slide;
    if (water > 0.0) {
        const double wet = water / (water + kFilmMm);
        film = std::max(0.08, 1.0 - wet * (ground.wetLoss + ground.wetSpeedLoss * std::min(v * 3.6 / 100.0, 2.0)));
        // the wedge of water grows with the square of the speed and more: hardly any at 60 % of the aquaplaning speed
        const double r = v * 3.6 / aquaplaningKmh(t, water), r2 = r * r;
        g.contact = clampTo(1.0 - r2 * r2 * r2 * r, 0.0, 1.0);
        // sliding rubber wipes no water away: a locked wheel on a wet road keeps about 60 % of the peak
        g.slide *= lerp(1.0, 0.78, wet);
    }
    g.slide = clampTo(g.slide * ground.slide, 0.3, 1.0);
    const double grip = ground.grip * film * std::max(kAfloatGrip, g.contact);
    g.along = t.gripLong * grip;
    g.side = t.gripSide * grip;
    // on hard slippery ground the peak comes at a smaller slip: the tyre is as stiff as before
    const double scale = ground.slipScale * (0.4 + 0.6 * film * (ground.slipScale > 1.0 ? 1.0 : ground.grip));
    g.slipAlong = t.slipLong * scale;
    g.slipSide = t.slipSide * scale;
    return g;
}

}  // namespace bl
