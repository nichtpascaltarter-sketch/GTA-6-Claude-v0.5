#include "bl/car.h"

// One step of a car. Springs, tyres and drive train run at least 240 times a second inside a step of the physics engine, on
// a chassis that is only predicted here: the engine gets the mean of the forces, which brings the real one to the same speed.
//
// - Suspension: every wheel's mass moves on its strut between the car's spring, damper and stops and the tyre's own spring.
// - Tyre: its body is a spring (stretch) between the wheel and the footprint; the footprint sticks, creeps or slides on the
//   ground by a curve over the combined slip (the shape follows Rill's TMeasy model). Both are solved together with the
//   wheel's spin for the end of each small step, so a parked car stands still and nothing buzzes.
// - Drive: engine, torque converter with lock-up clutch, gearbox and a springy shaft; brakes hold a wheel exactly.
namespace bl {

namespace {
constexpr double kCarSubStep = 1.0 / 240.0;       // s
constexpr double kRpmPerRad = 30.0 / kPi;         // rpm per rad/s
constexpr double kCarcassDamping = 0.02;          // s: the tyre's body damps with stiffness times this
constexpr double kSlideSpeed = 1.5;               // m/s of sliding until a tyre that hardly rolls has lost its peak grip
constexpr double kStepLength = 0.13;              // m a wheel rolls to climb most of a kerb
constexpr double kStepTolerance = 0.004;          // m: smaller jumps of the ground are taken as they come

double signOf(double v) { return v < 0.0 ? -1.0 : 1.0; }

// ---- one tyre ---------------------------------------------------------------------------------------------------------
struct LoadedTyre {
    double peakX = 0.0, peakY = 0.0;       // N
    double slipX = 0.1, slipY = 0.1;       // where the peaks are
    double curveX = 2.0, curveY = 2.0;     // the slope at no slip, times slip / force of the peak
    double slide = 0.8, slideSlip = 5.0;
};
LoadedTyre loadedTyre(const TyreSpec& t, const TyreGrip& g, double load) {
    const double over = clampTo(load / t.nominalLoad, 0.0, 3.0) - 1.0;
    LoadedTyre r;
    r.peakX = load * g.along * (1.0 - t.loadLossLong * over);
    r.peakY = load * g.side * (1.0 - t.loadLossSide * over);
    r.slipX = g.slipAlong;
    r.slipY = g.slipSide * (1.0 + 0.13 * over);   // a heavily loaded tyre needs a larger slip angle
    r.curveX = std::max(1.2, t.stiffnessLong * t.slipLong / t.gripLong);
    r.curveY = std::max(1.2, t.stiffnessSide * t.slipSide / t.gripSide);
    r.slide = g.slide;
    r.slideSlip = std::max(1.5, t.slideSlip);
    return r;
}
// The curve below the peak, divided by the slip; both are 1 at the peak
double risingCurve(double slip, double curve) { return curve / (1.0 + slip * (slip + curve - 2.0)); }
// The curve beyond the peak; `past` runs from 0 at the peak to 1 where the tyre slides fully
double fallingCurve(double past, double slide) { return 1.0 - (1.0 - slide) * past * past * (3.0 - 2.0 * past); }

struct TyrePull {
    double x = 0.0, y = 0.0;         // N against the wheel's motion over the ground
    double use = 0.0, useX = 0.0;    // slip / slip at the peak, and its part along the wheel
};
// The force of a footprint that pulls with (gx, gy) if it sticks, and with less, ax and ay N per m/s, if it slides over the
// ground. roll: how fast the wheel rolls, m/s. Finds the slip at which that is the force of the tyre's curve.
TyrePull solveTyre(const LoadedTyre& t, double gx, double gy, double ax, double ay, double roll, double guess) {
    TyrePull r;
    const double sx = ax * t.slipX, sy = ay * t.slipY;    // N per unit of (sliding speed / slip at the peak)
    const double px = sx * roll, py = sy * roll;
    const double wx1 = gx / (px + t.peakX), wy1 = gy / (py + t.peakY);
    if (wx1 * wx1 + wy1 * wy1 <= 1.0) {   // below the peak
        double e = clampTo(guess, 0.0, 1.0), wx = 0.0, wy = 0.0;
        for (int i = 0; i < 8; i++) {
            const double qx = 1.0 + e * (e + t.curveX - 2.0), qy = 1.0 + e * (e + t.curveY - 2.0);
            const double fx = t.peakX * t.curveX / qx, fy = t.peakY * t.curveY / qy, nx = 1.0 / (px + fx), ny = 1.0 / (py + fy);
            wx = gx * nx;
            wy = gy * ny;
            const double w = std::sqrt(wx * wx + wy * wy), off = w - e;
            if (std::fabs(off) < 1e-4) break;
            const double dx = fx * (2.0 * e + t.curveX - 2.0) / qx * nx, dy = fy * (2.0 * e + t.curveY - 2.0) / qy * ny;
            const double slope = 1.0 - (wx * wx * dx + wy * wy * dy) / std::max(w, 1e-9);
            e = clampTo(e + off / std::max(slope, 1e-3), 0.0, 1.0);
        }
        r.x = gx - px * wx;
        r.y = gy - py * wy;
        r.use = e;
        r.useX = std::fabs(wx);
        return r;
    }
    // beyond it: q is the sliding speed / slip at the peak
    const double span = roll * (t.slideSlip - 1.0) + kSlideSpeed / t.slipY;
    const double nx0 = gx / t.peakX, ny0 = gy / t.peakY, n0 = nx0 * nx0 + ny0 * ny0;
    double q = std::max(roll, (std::sqrt(n0) - t.slide) * n0 / (sx / t.peakX * nx0 * nx0 + sy / t.peakY * ny0 * ny0)), wx = 0.0, wy = 0.0;
    for (int i = 0; i < 8; i++) {
        const double past = std::min(1.0, (q - roll) / span), part = fallingCurve(past, t.slide);
        const double df = past < 1.0 ? -(1.0 - t.slide) * 6.0 * past * (1.0 - past) / span : 0.0;
        const double nx = 1.0 / (sx * q + t.peakX * part), ny = 1.0 / (sy * q + t.peakY * part);
        wx = gx * nx;
        wy = gy * ny;
        const double w2 = wx * wx + wy * wy, w = std::sqrt(w2), off = 1.0 - 1.0 / w;
        wx /= w;
        wy /= w;
        if (std::fabs(off) < 1e-4) break;
        const double slope = (wx * wx * (sx + t.peakX * df) * nx + wy * wy * (sy + t.peakY * df) * ny) / w;
        const double least = 0.1 * (wx * wx * sx * nx + wy * wy * sy * ny) / w;
        q = std::max(roll, q + off / std::max(slope, least));
    }
    const double f = fallingCurve(std::min(1.0, (q - roll) / span), t.slide);
    r.x = t.peakX * f * wx;
    r.y = t.peakY * f * wy;
    r.use = 1.0 + (q - roll) / (roll + kSlideSpeed / t.slipY);
    r.useX = r.use * std::fabs(wx);
    return r;
}
}  // namespace

Vec2 tyreForce(const TyreSpec& t, const TyreGrip& g, double load, double slipRatio, double slipAngle) {
    if (load <= 0.0) return {};
    const LoadedTyre l = loadedTyre(t, g, load);
    // slip is the sliding speed of the footprint over the rolling speed of the wheel
    const double roll = std::max(1.0 + slipRatio, 1e-6), sx = slipRatio / roll / l.slipX, sy = -std::tan(slipAngle) / roll / l.slipY;
    const double s = std::sqrt(sx * sx + sy * sy);
    if (s <= 1.0) return {l.peakX * risingCurve(s, l.curveX) * sx, l.peakY * risingCurve(s, l.curveY) * sy};
    const double f = fallingCurve(std::min(1.0, (s - 1.0) / (l.slideSlip - 1.0)), l.slide) / s;
    return {l.peakX * f * sx, l.peakY * f * sy};
}

// ---- the car as a thing -----------------------------------------------------------------------------------------------
CarSpec withLoad(CarSpec s, double kg, Vec3 at) {
    const double all = s.mass + kg, share = s.mass * kg / all;
    const Vec3 d = at - s.centreOfMass;
    s.inertia += Vec3{d.y * d.y + d.z * d.z, d.x * d.x + d.z * d.z, d.x * d.x + d.y * d.y} * share;   // (parallel axes)
    s.centreOfMass += d * (kg / all);
    s.mass = all;
    return s;
}

Vec3 wheelTop(const CarSpec& s, int wheel) {
    const AxleSpec& a = axleOf(s, wheel);
    // at the design height the tyre is flattened by the weight on it
    const double middle = a.tyre.radius - a.suspension.designLoad / a.tyre.springRate;
    return Vec3{(wheel < 2 ? 0.5 : -0.5) * s.wheelbase, (wheel % 2 == 0 ? -0.5 : 0.5) * a.track, middle + a.suspension.bumpTravel} - s.centreOfMass;
}

CarState restingCar(const CarSpec& s, bool engineRunning) {
    CarState st;
    for (int i = 0; i < 4; i++) {
        WheelState& w = st.wheels[static_cast<std::size_t>(i)];
        const AxleSpec& a = axleOf(s, i);
        w.length = a.suspension.bumpTravel;
        w.groundLength = w.length - a.suspension.designLoad / a.tyre.springRate;
        w.grounded = true;
    }
    st.running = engineRunning;
    if (engineRunning && !s.engine.electric) st.engineSpeed = s.engine.idleRpm / kRpmPerRad;
    st.holding = s.aids.holdAtStop;
    return st;
}

namespace {
constexpr double kShaftRate = 12000.0, kShaftDamping = 120.0;   // Nm/rad and Nm s/rad between gearbox and wheels
constexpr double kInputInertia = 0.05;                          // kg m2 between converter and gearbox
constexpr double kLockupRate = 40.0;                            // Nm s/rad: the lock-up clutch while it slips a little
constexpr double kDiffRate = 80.0;                              // Nm s/rad: the plates of a limited slip differential
constexpr double kTyreDamping = 350.0;                          // N s/m, straight down
constexpr double kRimAt = 0.055, kRimRate = 1.2e6;              // m of flattening until the rim hits the road, N/m from there
constexpr double kMostLoad = 15.0;                              // times the nominal load: more than any landing, less than an explosion
constexpr double kLeastLength = -0.20;                          // m: ground higher than this is a bad trace, the floor would be in it
constexpr double kHighestStep = 0.45;                           // m of a kerb or hole that a wheel can still roll over
constexpr double kLeanFrom = 0.09, kLeanLoss = 3.0;             // sine of the angle to the road, share of the side grip per 1 of it
constexpr double kAirDensity = 1.20, kWaterDensity = 1000.0;    // kg/m3

double pullOf(const EngineSpec& e, double rpm) {   // Nm with an open throttle
    const i32 n = clampTo(e.points, 1, static_cast<i32>(e.curve.size()));
    if (rpm <= e.curve[0].rpm) return e.curve[0].torque;
    for (i32 i = 1; i < n; i++) {
        const EnginePoint &a = e.curve[static_cast<std::size_t>(i - 1)], &b = e.curve[static_cast<std::size_t>(i)];
        if (rpm < b.rpm) return lerp(a.torque, b.torque, (rpm - a.rpm) / (b.rpm - a.rpm));
    }
    return e.curve[static_cast<std::size_t>(n - 1)].torque;
}
double dragOf(const EngineSpec& e, double rpm) {   // Nm with a closed one
    const double k = rpm / 1000.0;
    return e.drag0 + k * (e.drag1 + k * e.drag2);
}
double peakTorque(const EngineSpec& e) {
    double most = 1.0;
    for (i32 i = 0; i < clampTo(e.points, 1, static_cast<i32>(e.curve.size())); i++) most = std::max(most, e.curve[static_cast<std::size_t>(i)].torque);
    return most;
}

// One wheel during one step. Vectors are in the frame that the car had when the step began.
struct WheelNow {
    Vec3 top;                  // of the strut, from the centre of mass
    Vec3 normal{0.0, 0.0, 1.0}, groundSpeed, stepDir;
    TyreGrip grip;
    bool ground = false;       // there is some below
    double side = 1.0;         // -1 left, 1 right
    double rollLink = 0.0, pitchLink = 0.0;   // how the links lean: m along the ground per m along the strut
    double resistance = 0.0;   // Nm per N of load against rolling
    double waterDrag = 0.0;    // N per m/s
    double drive = 0.0;        // Nm from the shaft
    double brakeMost = 0.0;    // Nm of the caliper with the pedal at the floor
    double extraBrake = 0.0;   // Nm from traction and stability control
    double along = 0.0, across = 0.0, slid = 0.0;   // m/s: the wheel over the ground, the footprint along the wheel
    double steer = 0.0, load = 0.0;                 // tangent of the steering angle, N
    Vec3 force;                // N on the wheel, sum over the small steps
};

struct CarRun {
    const CarSpec& s;
    CarState& st;
    const CarInput& in;
    double h = 0.0, perH = 0.0;                          // s, 1/s of a small step
    std::array<WheelNow, 4> now;
    Vec3 fwd{1.0, 0.0, 0.0}, right{0.0, 1.0, 0.0}, up{0.0, 0.0, 1.0};   // the car's axes, in the frame of the step's start
    Vec3 velocity, angular, gravity;                     // the chassis
    Vec3 groundMean;                                     // m/s
    double speed = 0.0, drift = 0.0, yaw = 0.0;          // m/s along and across the car, rad/s
    double throttle = 0.0, brake = 0.0;                  // what the pedals mean in the chosen direction
    bool wantReverse = false, wantNeutral = false;
    double shaftSpeed = 0.0, shaftTorque = 0.0;          // of the driven wheels together, rad/s and Nm
    double regen = 0.0;                                  // Nm that the electric motor takes over from the brakes, at the wheels
    double gripAccel = 0.0;                              // m/s2 that the tyres can turn the car with
    double peak = 1.0;                                   // Nm, the engine's best
    double engineJerk = 0.0;                             // Nm on the chassis when the engine changes its speed
    double cut = 0.0;                                    // 0 to 1: the engine's torque that the driver aids take away
    double tanSteer = 0.0;
    double easySpeed2 = 1000.0;                          // m2/s2: the speed at which a bend needs twice the steering, squared

    CarRun(const CarSpec& spec, CarState& state, const CarInput& input) : s(spec), st(state), in(input) {}
    double wheelSpeed(int a, int b) const { return 0.5 * (st.wheels[static_cast<std::size_t>(a)].spin + st.wheels[static_cast<std::size_t>(b)].spin); }
    double ratioOf(i32 gear) const {
        if (gear == 0) return 0.0;
        if (gear < 0) return -(s.engine.electric ? s.gearbox.ratios[0] : s.gearbox.reverseRatio) * s.gearbox.finalDrive;
        return s.gearbox.ratios[static_cast<std::size_t>(std::min(gear, s.gearbox.gears) - 1)] * s.gearbox.finalDrive;
    }

    void steer();
    void pedals();
    void gears();
    void shiftTo(i32 gear) {
        st.gear = st.nextGear = gear;
        st.shifting = true;
        st.sinceShift = 0.0;
    }
    void engine();
    void motor();
    void shareTorque();
    void stability();
    void brakes();
    void wheel(int i, const std::array<double, 4>& lengths, Vec3& force, Vec3& torque);
};

// ---- the driver's wishes ----------------------------------------------------------------------------------------------
void CarRun::steer() {
    const SteeringSpec& c = s.steering;
    const double lock = c.lockDeg * kDegToRad, ask = clampTo(in.steer, -1.0, 1.0);
    double target = ask * lock, rate = c.wheelRate * kDegToRad;
    if (!in.directSteer) {
        const double fast = std::fabs(speed), way = saturate((speed - 1.0) / 2.0);
        // where the front axle goes, seen from the car: wheels turned by this much roll freely
        const double t = way > 0.0 ? clampTo((drift + yaw * (0.5 * s.wheelbase - s.centreOfMass.x)) / std::max(speed, 1.0), -1.0, 1.0) : 0.0;
        const double free = way * t / (1.0 + 0.28 * t * t);
        // full input asks for the slip angle of the peak on top of the angle that the bend needs anyway
        const double use = c.gripUse * lerp(1.0, 0.45, saturate((fast - 17.0) / 38.0));   // calmer from 60 to 200 km/h
        const double slip = 0.5 * (now[0].grip.slipSide + now[1].grip.slipSide) * use, bend = s.wheelbase * gripAccel / std::max(speed * speed, 0.25);
        const double most = std::min(lock, slip + std::max(bend, ask * free > 0.0 ? std::fabs(free) : 0.0));
        target = clampTo(ask * most + c.caster * (1.0 - std::fabs(ask)) * free, -lock, lock);
        const bool back = target * st.steer <= 0.0 || std::fabs(target) < std::fabs(st.steer);
        rate = lerp(c.turnRate, c.fastTurnRate, saturate(fast / 33.3)) * (back ? c.returnRate : 1.0) * kDegToRad;
    }
    st.steer = clampTo(target, st.steer - rate * h, st.steer + rate * h);
    tanSteer = std::tan(st.steer);
}

void CarRun::pedals() {
    throttle = saturate(in.throttle);
    brake = saturate(in.brake);
    const bool standing = std::fabs(speed) < 0.35 && std::fabs(shaftSpeed) < 2.0;
    wantNeutral = in.selector == Selector::Neutral;
    if (in.selector == Selector::Auto) {
        const double on = st.reverse ? brake : throttle, back = st.reverse ? throttle : brake;
        st.pedalHeld = standing && back > 0.1 && on < 0.1 ? st.pedalHeld + h : 0.0;
        if (st.pedalHeld > (st.reverse ? 0.08 : 0.35)) {
            st.reverse = !st.reverse;
            st.pedalHeld = 0.0;
        }
        if (st.reverse) std::swap(throttle, brake);
    } else {
        st.reverse = in.selector == Selector::Reverse;
        st.pedalHeld = 0.0;
    }
    wantReverse = st.reverse;
    // the brakes keep a stopped car until the engine pulls enough to go
    if (!s.aids.holdAtStop || wantNeutral) st.holding = false;
    else if (st.holding) {
        const double way = wantReverse ? -1.0 : 1.0, slope = way * dot(gravity, fwd) * s.mass, pull = way * shaftTorque / s.rear.tyre.radius;
        if (std::fabs(speed) > 0.5 || (throttle > 0.02 && pull + slope > 0.01 * s.mass)) st.holding = false;
    } else if (std::fabs(speed) < 0.08 && throttle < 0.02 && brake > 0.02) st.holding = true;
    const double asked = std::max(brake, st.holding ? 0.4 : 0.0);
    st.brakePedal += (asked - st.brakePedal) * std::min(1.0, h / (0.4 * std::max(s.brakes.response, 0.01)));
    if (asked == 0.0 && st.brakePedal < 1e-3) st.brakePedal = 0.0;
}

// ---- engine, converter and gearbox ------------------------------------------------------------------------------------
void CarRun::gears() {
    const GearboxSpec& b = s.gearbox;
    st.sinceShift += h;
    // a gearbox takes a pressed pedal at once and forgets a released one slowly
    st.pedal += (throttle - st.pedal) * std::min(1.0, h / (throttle > st.pedal ? 0.06 : 0.8));
    const bool slow = std::fabs(speed) < 1.9;
    if (wantNeutral) {
        st.gear = st.nextGear = 0;
        return;
    }
    if (wantReverse) {
        if (st.gear != -1 && (slow || speed < 0.0)) shiftTo(-1);
        return;
    }
    const double shaftRpm = std::fabs(shaftSpeed) * b.finalDrive * kRpmPerRad;
    const auto rpmIn = [&](i32 g) { return shaftRpm * b.ratios[static_cast<std::size_t>(g - 1)]; };
    const i32 gears = s.engine.electric ? 1 : clampTo(b.gears, 1, static_cast<i32>(b.ratios.size()));
    if (st.gear < 1) {
        if (!slow && speed < 0.0) return;
        i32 g = 1;
        while (g < gears && rpmIn(g) > 0.7 * b.upRpmFull) g++;
        shiftTo(g);
        return;
    }
    if (st.nextGear != st.gear) {   // a shift down with the throttle open: the old gear slips until the engine is fast enough
        if (st.inputShaft >= 0.98 * ratioOf(st.nextGear) * shaftSpeed || st.sinceShift > 4.0 * b.shiftTime) {
            shiftTo(st.nextGear);
        }
        return;
    }
    if (gears == 1 || st.shifting || st.sinceShift < b.shiftTime + 0.15) return;
    i32 g = st.gear;
    if (in.manualGear > 0) {
        const i32 asked = std::min(in.manualGear, gears);
        if (asked > g) g++;
        else if (asked < g && rpmIn(g - 1) < 0.97 * s.engine.limiterRpm) g--;
    } else {
        const double upRpm = lerp(b.upRpmEasy, b.upRpmFull, st.pedal * std::sqrt(st.pedal));
        const double downRpm = lerp(b.downRpmEasy, b.downRpmFull, st.pedal * st.pedal) + 300.0 * brake;
        const double rpm = st.pedal > 0.7 ? std::max(rpmIn(g), st.engineSpeed * kRpmPerRad) : rpmIn(g);
        // keeps the gear in a fast bend and while braking
        const bool busy = std::fabs(yaw * speed) > 4.0 || brake > 0.1;
        if (g < gears && rpm > upRpm && (!busy || rpm > 0.97 * b.upRpmFull)) g++;
        else while (g > 1 && rpmIn(g) < downRpm && rpmIn(g - 1) < 0.92 * upRpm) g--;
    }
    if (g > st.gear || (g < st.gear && throttle < 0.25)) shiftTo(g);
    else if (g < st.gear) {
        st.nextGear = g;
        st.sinceShift = 0.0;
    }
}

void CarRun::engine() {
    const EngineSpec& e = s.engine;
    const GearboxSpec& b = s.gearbox;
    const double we = st.engineSpeed, wt = st.inputShaft, rpm = we * kRpmPerRad;
    // ignition and starter
    if (!in.engineOn) {
        st.running = false;
        st.starter = 0.0;
    } else if (!st.running) {
        st.starter += h;
        if (st.starter > 0.7) {
            st.running = true;
            st.starter = 0.0;
        }
    }
    // the torque: throttle, idle, turbo, limiter, traction control
    const double drag = dragOf(e, rpm), open = pullOf(e, rpm) * (1.0 - e.boostShare * (1.0 - st.boost));
    if (rpm > e.limiterRpm) st.limiting = true;
    else if (rpm < e.limiterRpm - 150.0) st.limiting = false;
    // a throttle flap lets nearly all the air in early at low revs, and in proportion to its opening at high ones
    const double early = 2.0 * (1.0 - saturate(rpm / e.limiterRpm));
    double load = st.running && !st.limiting ? throttle * (1.0 + early) / (1.0 + early * throttle) : 0.0;
    if (s.topSpeedKmh > 0.0) load *= saturate(s.topSpeedKmh / 3.6 - std::fabs(speed) + 0.5);
    if (st.shifting && st.gear > 1) load *= 1.0 - 0.5 * saturate(4.0 * wt / std::max(ratioOf(st.gear) * shaftSpeed, 1.0) - 4.3);   // eases the shift up
    load *= 1.0 - cut;
    st.engineLoad += (load - st.engineLoad) * std::min(1.0, h / std::max(e.throttleLag, 1e-3));
    double idle = st.running ? saturate((drag + 5.0 * (e.idleRpm / kRpmPerRad - we)) / (open + drag)) : 0.0;
    if (st.running && throttle <= 0.02) idle = std::max(idle, cut * drag / (open + drag));
    st.boost += (st.engineLoad - st.boost) * std::min(1.0, h / std::max(e.boostTime * clampTo(2500.0 / std::max(rpm, 1.0), 0.6, 2.5), 0.02));
    double make = std::max(st.engineLoad, idle) * (open + drag) - drag;
    if (!st.running) make = st.starter > 0.0 ? 4.0 * (220.0 / kRpmPerRad - we) : (we > 1.0 ? -drag : -we * e.inertia * perH);

    // the converter: pump and turbine torque, and how fast they change with the slip
    const double stall = b.stallRpm / kRpmPerRad, capacity = b.stallTorque / (stall * stall);
    const auto fill = [](double r) { return r < 0.6 ? 1.0 : 1.0 - (r - 0.6) * (r - 0.6) / 0.16; };   // (constant K up to 0.6)
    double pump = 0.0, turbine = 0.0, slope = 0.0;
    if (we >= wt) {
        const double r = we > 1.0 ? std::max(0.0, wt / we) : 0.0;
        pump = capacity * we * we * fill(r);
        turbine = pump * (r < b.couplingRatio ? lerp(b.stallTorqueRatio, 1.0, r / b.couplingRatio) : 1.0);
        if (r > 0.6) slope = 5.0 * capacity * we;
    } else {
        pump = turbine = -0.6 * capacity * wt * wt * fill(std::max(0.0, we / wt));
        slope = 3.0 * capacity * wt;
    }
    const double ratio = ratioOf(st.gear), turning = std::max(we, 1.0);
    const bool canLock = st.gear > 0 && wt * kRpmPerRad > b.lockupRpm * (st.lockup > 0.0 ? 0.85 : 1.0) && wt > 0.82 * turning &&
                         (st.gear > 1 || wt * kRpmPerRad > 1.8 * b.lockupRpm);
    st.lockup = clampTo(st.lockup + (canLock ? h / 0.35 : -h / 0.10), 0.0, 1.0);
    const double lockCap = 1.6 * peak * st.lockup * st.lockup;

    // how much the gearbox's clutches hold, Nm at its input: driving and braking. After a shift they slip until the speeds
    // match, a shift down first lets the engine rev up in the old gear.
    double hold = 3.0 * peak * b.stallTorqueRatio;
    if (st.nextGear != st.gear) hold = 0.55 * std::max(st.engineLoad, 0.2) * peak;
    else if (st.shifting) {
        const double t = st.sinceShift / std::max(b.shiftTime, 0.05);
        hold = peak * (0.15 + 0.95 * throttle) * (0.45 + 0.55 * std::min(1.0, 2.5 * t) + std::max(0.0, t - 1.5));
    }
    double holdDrive = hold;
    if (throttle < 0.05 && ratio != 0.0) {   // an idling engine only creeps
        const double creep = b.creepForce * s.rear.tyre.radius / std::fabs(ratio) * (st.holding || brake > 0.3 ? 0.3 : 1.0);
        holdDrive = std::min(hold, lerp(creep, hold, throttle / 0.05));
    }

    // both shafts at the end of this small step; clutches that would have to hold more than they can slip
    const double shaftRate = kShaftRate * h + kShaftDamping, twisted = kShaftRate * st.twist - shaftRate * shaftSpeed;
    bool lockSlips = lockCap <= 0.0, gearSlips = ratio == 0.0;
    double lockTorque = 0.0, gearTorque = 0.0, we1 = we, wt1 = wt;
    for (int i = 0; i < 3; i++) {
        const double couple = slope + (lockSlips ? 0.0 : kLockupRate);
        const double a1 = e.inertia * perH + couple, a2 = kInputInertia * perH + couple + (gearSlips ? 0.0 : shaftRate / (ratio * ratio));
        const double b1 = e.inertia * perH * we + make - pump + slope * (we - wt) - lockTorque;
        const double b2 = kInputInertia * perH * wt + turbine - slope * (we - wt) + lockTorque - (gearSlips ? gearTorque : twisted / ratio);
        const double det = a1 * a2 - couple * couple;
        we1 = (b1 * a2 + couple * b2) / det;
        wt1 = (a1 * b2 + couple * b1) / det;
        bool again = false;
        if (!lockSlips) {
            const double t = kLockupRate * (we1 - wt1);
            if (std::fabs(t) > lockCap) {
                lockSlips = again = true;
                lockTorque = signOf(t) * lockCap;
            }
        }
        if (!gearSlips) {
            gearTorque = (twisted + shaftRate * wt1 / ratio) / ratio;
            if (gearTorque > holdDrive || gearTorque < -hold) {
                gearSlips = again = true;
                gearTorque = clampTo(gearTorque, -hold, holdDrive);
            }
        }
        if (!again) break;
    }
    if (!gearSlips && st.sinceShift > 0.3 * b.shiftTime) st.shifting = false;
    st.engineSpeed = std::max(0.0, we1);
    st.inputShaft = wt1;
    engineJerk = -e.inertia * (st.engineSpeed - we) * perH;
    const double atWheels = gearTorque * ratio;
    st.twist = atWheels / kShaftRate - (gearSlips ? 0.0 : kShaftDamping * (wt1 / ratio - shaftSpeed) / kShaftRate);
    // losses take from the drive and add to the engine's braking
    shaftTorque = atWheels * (1.0 - (1.0 - b.efficiency) * clampTo(0.5 * shaftSpeed * signOf(atWheels), -1.0, 1.0));
}

void CarRun::motor() {   // an electric car: one gear, no converter
    const EngineSpec& e = s.engine;
    const double wm = st.inputShaft, rpm = std::fabs(wm) * kRpmPerRad, ratio = ratioOf(st.gear);
    st.running = in.engineOn;
    double load = st.running && rpm < e.limiterRpm ? throttle : 0.0;
    if (s.topSpeedKmh > 0.0) load *= saturate(s.topSpeedKmh / 3.6 - std::fabs(speed) + 0.5);
    st.engineLoad += (load * (1.0 - cut) - st.engineLoad) * std::min(1.0, h / std::max(e.throttleLag, 1e-3));
    const double open = pullOf(e, rpm), rolling = saturate((std::fabs(speed) - 0.8) / 2.0);
    regen = 0.0;
    double back = 0.0;   // Nm of braking by the motor
    if (ratio != 0.0 && st.running) {
        back = e.liftRegen * open * (1.0 - saturate(throttle / 0.08)) * (throttle > 0.02 ? 1.0 : 1.0 - cut);
        const double share = s.drive.frontShare * s.brakes.frontShare + (1.0 - s.drive.frontShare) * (1.0 - s.brakes.frontShare);
        const double asked = std::min(e.brakeRegen * open, st.brakePedal * s.brakes.torque * share / std::fabs(ratio));
        const bool slips = std::min({st.wheels[0].absTime, st.wheels[1].absTime, st.wheels[2].absTime, st.wheels[3].absTime}) < 0.5;
        if (!slips) back += asked;
        back *= rolling;
        regen = (slips ? 0.0 : asked) * rolling * std::fabs(ratio);
    }
    const double make = st.engineLoad * open - signOf(wm) * (back + (rpm > 1.0 ? dragOf(e, rpm) : 0.0));
    double wm1 = wm;
    if (ratio != 0.0) {
        const double shaftRate = kShaftRate * h + kShaftDamping, twisted = kShaftRate * st.twist - shaftRate * shaftSpeed;
        wm1 = (e.inertia * perH * wm + make - twisted / ratio) / (e.inertia * perH + shaftRate / (ratio * ratio));
        const double atWheels = twisted + shaftRate * wm1 / ratio;
        st.twist += h * (wm1 / ratio - shaftSpeed);
        shaftTorque = atWheels * (1.0 - (1.0 - s.gearbox.efficiency) * clampTo(0.5 * shaftSpeed * signOf(atWheels), -1.0, 1.0));
    } else {
        wm1 = wm + h / e.inertia * make;
        shaftTorque = st.twist = 0.0;
    }
    engineJerk = -e.inertia * (wm1 - wm) * perH;
    st.inputShaft = wm1;
    st.engineSpeed = std::fabs(wm1);
}

// From the shaft to the wheels, through the differentials
void CarRun::shareTorque() {
    const DriveSpec& d = s.drive;
    const double front = saturate(d.frontShare);
    double toFront = front * shaftTorque, toRear = (1.0 - front) * shaftTorque;
    if (d.centreLock > 0.0 && front > 0.0 && front < 1.0) {
        const double across = clampTo(kDiffRate * (wheelSpeed(0, 1) - wheelSpeed(2, 3)), -d.centreLock, d.centreLock);
        toFront -= across;
        toRear += across;
    }
    for (int axle = 0; axle < 2; axle++) {
        const std::size_t l = axle == 0 ? 0 : 2, r = l + 1;
        const double t = axle == 0 ? toFront : toRear;
        const bool driven = axle == 0 ? front > 0.0 : front < 1.0;
        const double most = driven ? 15.0 + d.lockPreload + d.lockRamp * std::fabs(t) : 0.0;
        const double across = clampTo(kDiffRate * (st.wheels[l].spin - st.wheels[r].spin), -most, most);
        now[l].drive = 0.5 * t - across;
        now[r].drive = 0.5 * t + across;
    }
}

// ---- driver aids and brakes -------------------------------------------------------------------------------------------
void CarRun::stability() {
    st.tractionTime += h;
    st.stabilityTime += h;
    for (WheelNow& n : now) n.extraBrake = 0.0;
    // traction control: less engine when a driven wheel spins, and at low speed a brake on the wheel that spins alone; with
    // the pedal released, less engine braking when it drags a wheel into a slide
    const bool pulls = throttle > 0.02, guards = s.aids.traction && (pulls || brake < 0.02);
    const double way = signOf(shaftTorque), front = saturate(s.drive.frontShare), wrong = pulls ? way : -signOf(speed);
    double most = 0.0;
    for (std::size_t i = 0; i < 4; i++) {
        if ((i < 2 ? front : 1.0 - front) > 0.0) most = std::max(most, wrong * st.wheels[i].useLong);
    }
    const double over = most - (pulls ? 1.0 : 0.6);
    st.tractionCut = guards ? clampTo(st.tractionCut + (pulls ? 3.0 : 8.0) * clampTo(over, -0.5, 1.0) * h, 0.0, pulls ? 0.85 : 1.0) : 0.0;
    cut = guards ? std::min(pulls ? 0.9 : 1.0, st.tractionCut + 0.4 * clampTo(over, 0.0, 1.5)) : 0.0;
    if (guards && over > 0.0) st.tractionTime = 0.0;
    if (guards && pulls && std::fabs(speed) < 22.0) {
        for (std::size_t l = 0; l < 4; l += 2) {
            if ((l == 0 ? front : 1.0 - front) <= 0.0) continue;
            const double apart = way * (st.wheels[l].spin - st.wheels[l + 1].spin);
            WheelNow& n = apart > 0.0 ? now[l] : now[l + 1];
            const WheelState& wheel = st.wheels[apart > 0.0 ? l : l + 1];
            if (way * wheel.useLong > 1.0) n.extraBrake = std::min(60.0 * std::max(0.0, std::fabs(apart) - 1.0), 0.35 * n.brakeMost);
        }
    }

    // stability control: compares the turning that the steering asks for with the car's
    const double v = std::max(std::fabs(speed), 1.0), limit = 0.9 * gripAccel / v;
    const double steady = speed * tanSteer / (s.wheelbase * (1.0 + v * v / easySpeed2));
    st.yawWanted += (clampTo(steady, -limit, limit) - st.yawWanted) * std::min(1.0, h / 0.08);
    if (!s.aids.stability || speed < 4.0 || in.handbrake > 0.1) return;
    const double turn = signOf(yaw), side = drift / v;
    const double tooMuch = std::fabs(yaw) - std::max(0.0, turn * st.yawWanted) - 0.06 - 0.10 * std::fabs(st.yawWanted);
    double moment = tooMuch > 0.0 ? -turn * 14.0 * tooMuch : 0.0;   // rad/s2 that the car should be turned with
    if (std::fabs(side) > 0.09) moment += signOf(side) * 25.0 * (std::fabs(side) - 0.09);
    double less = 0.0;
    if (moment != 0.0) {   // the tail comes round: brakes the outer front wheel, then the one behind it
        const std::size_t outer = moment < 0.0 ? 0 : 1;
        const double torque = std::fabs(moment) * s.inertia.z * s.front.tyre.radius / (0.5 * s.front.track);
        now[outer].extraBrake += torque;
        now[outer + 2].extraBrake += 0.35 * std::max(0.0, torque - 0.3 * now[outer].brakeMost);
        less = saturate(0.4 * std::fabs(moment));
    } else {               // the front pushes outwards: brakes the inner rear wheel
        const double way2 = signOf(st.yawWanted), missing = std::fabs(st.yawWanted) - way2 * yaw - 0.05 - 0.10 * std::fabs(st.yawWanted);
        if (missing > 0.0 && std::max(st.wheels[0].use, st.wheels[1].use) > 1.0) {
            now[way2 > 0.0 ? 3 : 2].extraBrake += 5.0 * missing * s.inertia.z * s.rear.tyre.radius / (0.5 * s.rear.track);
            less = saturate(4.0 * missing);
        }
    }
    if (less > 0.05) {
        st.stabilityTime = 0.0;
        cut = std::max(cut, std::min(0.95, less));
    }
}

void CarRun::brakes() {
    const double front = s.drive.frontShare, moving = signOf(speed);
    for (std::size_t i = 0; i < 4; i++) {
        WheelNow& n = now[i];
        WheelState& wheel = st.wheels[i];
        const double motorPart = regen * 0.5 * (i < 2 ? front : 1.0 - front);
        const double want = std::max(0.0, n.brakeMost * st.brakePedal - motorPart) + n.extraBrake;
        wheel.absTime += h;
        // the pump lets go when the wheel slows down past the slip of the best grip, earlier in a bend
        const double slip = -moving * wheel.useLong, across = wheel.use * wheel.use - wheel.useLong * wheel.useLong;
        const double limit = 1.0 - 0.4 * saturate(across);
        double rise = n.brakeMost / std::max(s.brakes.response, 0.01);
        if (s.aids.abs && std::fabs(speed) > 1.7 && want > 0.0) {
            if (slip > limit) {
                wheel.brakeTorque -= std::min(wheel.brakeTorque, (wheel.brakeTorque + 0.03 * n.brakeMost) * h / 0.05);
                wheel.absTime = 0.0;
                continue;
            }
            if (wheel.absTime < 0.6) rise *= slip > 0.8 * limit ? 0.0 : 0.30;
        }
        wheel.brakeTorque = clampTo(want, wheel.brakeTorque - 1.5 * n.brakeMost / std::max(s.brakes.response, 0.01) * h, wheel.brakeTorque + rise * h);
    }
}

// ---- one wheel: spring, tyre, spin ------------------------------------------------------------------------------------
void CarRun::wheel(int index, const std::array<double, 4>& lengths, Vec3& force, Vec3& torque) {
    const std::size_t i = static_cast<std::size_t>(index);
    const AxleSpec& a = axleOf(s, index);
    const TyreSpec& t = a.tyre;
    const SuspensionSpec& u = a.suspension;
    WheelNow& n = now[i];
    WheelState& me = st.wheels[i];
    const Vec3 top = fwd * n.top.x + right * n.top.y + up * n.top.z;

    // where the wheel points; the inner front wheel turns further
    Vec3 heading = fwd, axis = right;
    n.steer = 0.0;
    if (index < 2) {
        const double own = tanSteer / (1.0 - n.side * s.steering.ackermann * tanSteer * 0.5 * a.track / s.wheelbase);
        const double cos = 1.0 / std::sqrt(1.0 + own * own), sin = own * cos;
        heading = fwd * cos + right * sin;
        axis = right * cos - fwd * sin;
        n.steer = own;
    }

    // the ground below, steeper while the wheel climbs a kerb
    Vec3 normal = n.normal, along = heading, across = axis;
    double upright = 1.0, away = 0.0, climb = 0.0;
    if (n.ground) {
        climb = clampTo(me.step / kStepLength, -1.4, 1.4);
        if (climb != 0.0) normal = normalized(normal - n.stepDir * climb);
        upright = std::max(0.3, dot(up, normal));
        along = normalized(heading - normal * dot(heading, normal), fwd);
        across = cross(normal, along);
        away = dot(velocity + cross(angular, top) - n.groundSpeed, normal);
    }

    // the strut: spring, bump and droop stops, damper, anti-roll bar, links; positive pushes the wheel down
    double push = u.designLoad + u.springRate * (u.bumpTravel - me.length), rate = u.springRate, damping = 0.0;
    const double rubber = (u.bumpStopLength - me.length) / u.bumpStopLength, hang = me.length - u.bumpTravel - u.reboundTravel;
    if (rubber > 0.0) {
        const double in01 = std::min(rubber, 1.0), flat = std::max(0.0, rubber - 1.0) * u.bumpStopLength;
        push += u.bumpStopLoad * in01 * in01 + (2.0 * u.bumpStopLoad / u.bumpStopLength + 1.5e6) * flat;
        rate += 2.0 * u.bumpStopLoad * in01 / u.bumpStopLength + (flat > 0.0 ? 1.5e6 : 0.0);
        damping += 3000.0 * in01;
    }
    if (hang > 0.0) {
        push -= 4.0e5 * hang;
        rate += 4.0e5;
        damping += 2500.0;
    }
    const double moving = std::fabs(me.lengthRate), soft = me.lengthRate < 0.0 ? u.bumpDamping : u.reboundDamping;
    const bool quick = moving > u.dampingKnee;
    push -= damping * me.lengthRate + signOf(me.lengthRate) * soft * (quick ? u.dampingKnee + u.fastDamping * (moving - u.dampingKnee) : moving);
    damping += soft * (quick ? u.fastDamping : 1.0);
    push += u.antiRollRate * (lengths[i ^ 1] - lengths[i]) - n.rollLink * me.forceSide - n.pitchLink * me.forceLong;

    // the wheel's own mass between the strut and the tyre, for the end of this small step
    const double tangent = me.forceLong * dot(along, up) + me.forceSide * dot(across, up);
    const double inertia = u.unsprungMass * perH + rate * h + damping, drive = u.unsprungMass * perH * me.lengthRate + push + damping * me.lengthRate;
    double speedDown = drive / inertia, load = 0.0, flat = 0.0;
    if (n.ground) {
        flat = (me.length - me.groundLength) * upright;
        const double rim = std::max(0.0, flat - kRimAt), tyreRate = t.springRate + (rim > 0.0 ? kRimRate : 0.0), base = t.springRate * flat + kRimRate * rim;
        const double soften = tyreRate * h + kTyreDamping;
        double with = (drive - tangent - upright * (base - soften * away)) / (inertia + upright * upright * soften);
        double pressed = base + soften * (with * upright - away);
        if (pressed > kMostLoad * t.nominalLoad) {
            pressed = kMostLoad * t.nominalLoad;
            with = (drive - tangent - upright * pressed) / inertia;
        }
        flat += h * (with * upright - away);
        if (pressed > 0.0 && flat > 0.0) {
            speedDown = with;
            load = pressed;
        }
        me.groundLength += h * away / upright;
    }
    const double strongest = 2.0 * kMostLoad * t.nominalLoad, strut = clampTo(push - rate * h * speedDown - damping * (speedDown - me.lengthRate), -strongest, strongest);
    me.length += h * speedDown;
    me.lengthRate = speedDown;
    me.grounded = load > 0.0;

    // the tyre and the wheel's spin
    const double spinBefore = me.spin, hand = index < 2 ? 0.0 : saturate(in.handbrake) * s.brakes.handbrakeTorque;
    const double inertiaPerH = a.wheelInertia * perH;
    double brakeTorque = me.brakeTorque + hand;
    Vec3 point = top - up * me.length, onWheel;
    n.load = load;
    if (load > 0.0) {
        flat = std::min(flat, 0.5 * t.radius);
        const double lever = t.radius - flat / 3.0;   // the rolling radius of a flattened tyre
        point -= normal * (t.radius - flat);
        const Vec3 over = velocity + cross(angular, point) - n.groundSpeed - (up + right * n.rollLink + fwd * n.pitchLink) * speedDown;
        const double vx = dot(over, along), vy = dot(over, across);
        if (climb != 0.0) {
            me.step -= climb * dot(over, n.stepDir) * h;
            const double sink = clampTo(-me.step, 0.0, 0.6 * h);   // (a hole opens under a standing wheel too)
            me.step += sink;
            me.groundLength += sink;
        }
        LoadedTyre tyre = loadedTyre(t, n.grip, load);
        // A tyre that leans outwards with the car stands on its shoulder and holds less: it slides before the car tips over
        const double lean = -n.side * dot(axis, normal);
        if (lean > kLeanFrom) tyre.peakY *= std::max(0.35, 1.0 - kLeanLoss * (lean - kLeanFrom));
        const double kx = tyre.curveX * tyre.peakX / tyre.slipX / t.relaxLong, ky = tyre.curveY * tyre.peakY / tyre.slipY / t.relaxSide;
        const double ax = kx * (h + kCarcassDamping), ay = ky * (h + kCarcassDamping);
        const double twist = dot(angular, normal) * h, ex = me.stretchLong + twist * me.stretchSide, ey = me.stretchSide - twist * me.stretchLong;
        const double gy = ky * ey + ay * vy;
        brakeTorque += n.resistance * load;
        TyrePull pull;
        bool locked = false;
        double turn = signOf(me.spin);
        if (std::fabs(me.spin) * inertiaPerH < brakeTorque + std::fabs(n.drive) + 1.2 * lever * tyre.peakX) {
            pull = solveTyre(tyre, kx * ex + ax * vx, gy, ax, ay, 0.0, me.use);
            const double left = me.spin * inertiaPerH + n.drive + lever * pull.x;   // what turns the wheel if nothing holds it
            locked = std::fabs(left) <= brakeTorque;
            turn = signOf(left);
        }
        if (locked) me.spin = 0.0;
        else {
            const double free = me.spin + (n.drive - turn * brakeTorque) / inertiaPerH, back = 1.0 / (1.0 + ax * lever * lever / inertiaPerH);
            pull = solveTyre(tyre, (kx * ex + ax * (vx - lever * free)) * back, gy, ax * back, ay, lever * std::fabs(me.spin), me.use);
            me.spin = free + lever * pull.x / inertiaPerH;
            if (me.spin * turn < 0.0) me.spin = 0.0;
        }
        me.stretchLong = ex + h * (pull.x - kx * ex) / ax;
        me.stretchSide = ey + h * (pull.y - ky * ey) / ay;
        me.forceLong = -pull.x;
        me.forceSide = -pull.y;
        me.use = pull.use;
        n.along = vx;
        n.across = vy;
        n.slid = vx - lever * me.spin;
        me.useLong = -signOf(n.slid) * pull.useX;
        onWheel = normal * load + along * me.forceLong + across * me.forceSide - (over - normal * dot(over, normal)) * n.waterDrag;
    } else {
        const double free = me.spin + n.drive / inertiaPerH, stop = brakeTorque / inertiaPerH;
        me.spin = std::fabs(free) <= stop ? 0.0 : free - signOf(free) * stop;
        me.stretchLong = me.stretchSide = me.forceLong = me.forceSide = me.use = me.useLong = 0.0;
        me.step = 0.0;
        n.along = n.across = n.slid = 0.0;
    }
    me.spinAngle += me.spin * h;
    n.force += onWheel;

    // the links pass on what goes along the road, the strut what goes up; a wheel that changes its spin turns the car back
    const Vec3 onCar = onWheel + up * (strut - dot(onWheel, up));
    force += onCar;
    torque += cross(point, onCar) - axis * ((me.spin - spinBefore) * inertiaPerH);
}
}  // namespace

// ---- the step ---------------------------------------------------------------------------------------------------------
CarStep stepCar(const CarSpec& s, CarState& st, const CarBody& body, const CarInput& in, const std::array<WheelContact, 4>& contacts, double dt) {
    CarStep out;
    if (!(dt > 0.0)) return out;
    const int steps = clampTo(static_cast<int>(std::ceil(dt / kCarSubStep - 0.02)), 1, 48);
    CarRun run(s, st, in);
    run.h = dt / steps;
    run.perH = steps / dt;
    run.velocity = unrotate(body.rotation, body.velocity);
    run.angular = unrotate(body.rotation, body.angularVelocity);
    run.gravity = unrotate(body.rotation, body.gravity);
    run.peak = peakTorque(s.engine);
    run.shaftTorque = kShaftRate * st.twist;
    // the front needs a larger slip angle than the rear, and a little more because it takes more of the load transfer
    run.easySpeed2 = kGravity * s.wheelbase / std::max(0.012, 1.0 / s.front.tyre.stiffnessSide - 1.0 / s.rear.tyre.stiffnessSide + 0.008);
    const Vec3 upWorld = unrotate(body.rotation, {0.0, 0.0, 1.0});

    // the ground under every wheel
    double gripSum = 0.0;
    int onGround = 0;
    for (int index = 0; index < 4; index++) {
        const std::size_t i = static_cast<std::size_t>(index);
        const WheelContact& c = contacts[i];
        const AxleSpec& a = axleOf(s, index);
        WheelNow& n = run.now[i];
        WheelState& me = st.wheels[i];
        n.side = index % 2 == 0 ? -1.0 : 1.0;
        n.top = wheelTop(s, index);
        n.rollLink = n.side * a.suspension.rollCentre / (0.5 * a.track);
        n.pitchLink = (index < 2 ? 1.0 : -1.0) * a.suspension.antiPitch;
        n.brakeMost = 0.5 * s.brakes.torque * (index < 2 ? s.brakes.frontShare : 1.0 - s.brakes.frontShare);
        n.normal = normalized(unrotate(body.rotation, c.normal));
        n.ground = c.touching && n.normal.z > 0.2;
        if (!n.ground) {
            me.grounded = false;
            me.step = 0.0;
            n.grip = tyreGrip(a.tyre, Surface::Asphalt, 0.0, 0.0);
            continue;
        }
        n.groundSpeed = unrotate(body.rotation, c.groundVelocity);
        run.groundMean += n.groundSpeed;
        onGround++;
        const Vec3 over = run.velocity + cross(run.angular, n.top - Vec3{0.0, 0.0, me.length + a.tyre.radius}) - n.groundSpeed;
        // Ground that jumps up or falls away under the wheel is a kerb or a hole: the wheel takes the rest of the way to it
        // while it rolls on, on a slope that costs as much speed as the height is worth.
        const double flat = me.grounded ? std::max(0.0, me.length - me.groundLength) : 0.0;
        const double here = std::max(c.length, kLeastLength);
        double length = here + (me.grounded ? me.step : 0.0);
        if (me.length - length > flat + kStepTolerance) length = me.length - flat - kStepTolerance;
        else if (me.grounded && length > me.groundLength + kStepTolerance) length = me.groundLength + kStepTolerance;
        const double step = std::fabs(length - here) < 1e-5 ? 0.0 : clampTo(length - here, -kHighestStep, kHighestStep);
        const Vec3 way = over - upWorld * dot(over, upWorld);
        if (step != 0.0 && std::fabs(step) > 1.05 * std::fabs(me.step) + 1e-3) {
            const Vec3 to = rotate(body.rotation, normalized(way, {1.0, 0.0, 0.0}));
            me.stepDir = {to.x, to.y};
        }
        me.step = step;
        me.groundLength = here + step;
        n.stepDir = unrotate(body.rotation, {me.stepDir.x, me.stepDir.y, 0.0});
        // the water: the rear tyres follow in the lane that the front ones have wiped
        const double travel = bl::length(way);
        const bool follows = index > 1 && run.velocity.x > 5.0 && std::fabs(over.y) < 0.05 * run.velocity.x;
        const double water = std::max(0.0, c.waterMm) * (follows ? 0.7 : 1.0);
        n.grip = tyreGrip(a.tyre, c.surface, water, travel);
        // rolling resistance grows a little with the speed; a tyre afloat is slowed down by the wedge of water before it
        n.resistance = a.tyre.radius * (surfaceSpec(c.surface).rolling * (1.0 + 0.3 * travel * travel / 2500.0) + 0.05 * (1.0 - n.grip.contact));
        n.waterDrag = 0.5 * kWaterDensity * a.tyre.width * std::min(water, 150.0) * 1e-3 * travel;
        gripSum += n.grip.side;
    }
    if (onGround > 0) run.groundMean = run.groundMean * (1.0 / onGround);
    run.gripAccel = onGround > 0 ? kGravity * gripSum / onGround : 0.0;

    // the air: drag, side wind, lift
    const Vec3 air = run.velocity - unrotate(body.rotation, body.wind);
    const double pressure = 0.5 * kAirDensity * length(air), ram = 0.5 * kAirDensity * air.x * std::fabs(air.x) * (air.x > 0.0 ? 1.0 : 0.0);
    const Vec3 drag{-pressure * air.x * s.aero.dragArea, -pressure * air.y * s.aero.sideArea, -pressure * air.z * 4.0};
    const double front = 0.5 * s.wheelbase - s.centreOfMass.x, rear = front - s.wheelbase;
    const double liftFront = ram * s.aero.liftFront, liftRear = ram * s.aero.liftRear;
    const Vec3 airForce = drag + Vec3{0.0, 0.0, liftFront + liftRear};
    const Vec3 airTorque = Vec3{0.0, -(front * liftFront + rear * liftRear), (0.1 * s.wheelbase - s.centreOfMass.x) * drag.y};

    Vec3 forceSum, torqueSum;
    for (int k = 0; k < steps; k++) {
        const Vec3 going = run.velocity - run.groundMean;
        run.speed = dot(going, run.fwd);
        run.drift = dot(going, run.right);
        run.yaw = dot(run.angular, run.up);
        const double share = saturate(s.drive.frontShare);
        run.shaftSpeed = share * run.wheelSpeed(0, 1) + (1.0 - share) * run.wheelSpeed(2, 3);
        run.steer();
        run.pedals();
        run.gears();
        run.stability();
        if (s.engine.electric) run.motor();
        else run.engine();
        run.shareTorque();
        run.brakes();

        Vec3 force = run.fwd * airForce.x + run.right * airForce.y + run.up * airForce.z;
        Vec3 torque = run.right * airTorque.y + run.up * airTorque.z + (s.engine.transverse ? run.right : run.fwd) * run.engineJerk;
        const std::array<double, 4> lengths = {st.wheels[0].length, st.wheels[1].length, st.wheels[2].length, st.wheels[3].length};
        for (int i = 0; i < 4; i++) run.wheel(i, lengths, force, torque);
        forceSum += force;
        torqueSum += torque;

        // the chassis as it will move
        run.velocity += (force * (1.0 / s.mass) + run.gravity) * run.h;
        run.angular += Vec3{torque.x / s.inertia.x, torque.y / s.inertia.y, torque.z / s.inertia.z} * run.h;
        run.fwd += cross(run.angular, run.fwd) * run.h;
        run.right += cross(run.angular, run.right) * run.h;
        run.up += cross(run.angular, run.up) * run.h;
    }
    const double mean = 1.0 / steps;
    out.force = rotate(body.rotation, forceSum * mean);
    out.torque = rotate(body.rotation, torqueSum * mean);

    for (std::size_t i = 0; i < 4; i++) {
        const WheelNow& n = run.now[i];
        const WheelState& me = st.wheels[i];
        const TyreSpec& t = i < 2 ? s.front.tyre : s.rear.tyre;
        WheelStep& w = out.wheels[i];
        const double forward = std::max(std::fabs(n.along), 0.5), sliding = me.use > 1.0 ? std::sqrt(n.slid * n.slid + n.across * n.across) : 0.0;
        w.spin = me.spin;
        w.spinAngle = me.spinAngle;
        w.steerAngle = std::atan(n.steer);
        w.suspensionLength = me.length;
        w.load = n.load;
        w.slipRatio = clampTo(-n.slid * signOf(n.along) / forward, -1.0, 10.0);
        w.slipAngle = std::atan2(n.across, forward);
        w.skid = smoothstep(0.8, 2.2, me.use) * saturate(sliding / 2.0) * saturate(3.0 * n.load / t.nominalLoad);
        w.force = rotate(body.rotation, n.force * mean);
        w.grounded = me.grounded;
        if (me.grounded && contacts[i].waterMm > 0.0) {
            const double rolling = std::max(std::fabs(me.spin) * t.radius, sliding);
            w.spray = saturate(contacts[i].waterMm / 1.5) * saturate((rolling - 3.0) / 25.0);
        }
    }
    out.engineRpm = st.engineSpeed * kRpmPerRad;
    out.engineLoad = st.engineLoad;
    out.gear = st.gear;
    out.shifting = st.nextGear != st.gear || st.shifting;
    out.speedometerKmh = std::fabs(run.shaftSpeed) * (s.drive.frontShare > 0.5 ? s.front.tyre.radius : s.rear.tyre.radius) * 3.6;
    out.absWorking = std::min({st.wheels[0].absTime, st.wheels[1].absTime, st.wheels[2].absTime, st.wheels[3].absTime}) < 0.3;
    out.tractionWorking = st.tractionTime < 0.3;
    out.stabilityWorking = st.stabilityTime < 0.3;
    out.brakeLights = run.brake > 0.02 || st.holding || run.regen > 1.3 * s.mass * s.rear.tyre.radius;
    out.reverseLights = st.gear == -1;
    return out;
}

}  // namespace bl
