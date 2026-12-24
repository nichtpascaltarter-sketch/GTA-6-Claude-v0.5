// How every car drives: suspension, tyres on dry, wet and loose ground, engine, gearbox, differentials, brakes, steering,
// driver aids and air. The chassis itself is a rigid body that the physics engine moves; this never moves it.
//
// Use, once per physics step (60 to 240 Hz):
//   1. look under each wheel: trace from wheelTop() down along the car's -z (see wheelReach()) and fill a WheelContact
//   2. CarStep r = stepCar(spec, state, body, input, contacts, dt);
//   3. add r.force and r.torque to the body for this step; the engine adds gravity itself. The body has the spec's mass,
//      centre of mass and inertia, and no damping of its own.
//
// Frame: x forward, y right, z up (see math3.h). Wheels: 0 front left, 1 front right, 2 rear left, 3 rear right.
// Inside, a step is cut into steps of 1/240 s or less, so 60, 120 and 240 Hz give nearly the same drive.
#pragma once
#include "bl/base.h"
#include "bl/math3.h"

namespace bl {

// ---- the ground -------------------------------------------------------------------------------------------------------
enum class Surface : u8 { Asphalt, WornAsphalt, Concrete, Sett, Steel, Paint, Grass, Sand, Dirt, Snow, Ice };
inline constexpr int kSurfaceCount = 11;

struct SurfaceSpec {
    double grip = 1.0;        // of the grip the same tyre has on dry asphalt
    double rolling = 0.012;   // rolling resistance: force / load
    double wetLoss = 0.17;    // the share of the grip that a film of water takes at walking pace ...
    double wetSpeedLoss = 0.25;   // ... and what comes on top of it at 100 km/h
    double slipScale = 1.0;   // loose ground: the grip comes later, at a larger slip
    double slide = 1.0;       // times the tyre's own share of grip that is left when it slides
};
const SurfaceSpec& surfaceSpec(Surface s);

// ---- the car's parts --------------------------------------------------------------------------------------------------
struct TyreSpec {
    double radius = 0.33, width = 0.215;            // m, not loaded
    double springRate = 240000.0;                   // N/m, straight down
    double nominalLoad = 4500.0;                    // N: the numbers below are measured at this load
    double gripLong = 1.10, gripSide = 1.00;        // peak friction on dry asphalt, along and across the wheel
    double loadLossLong = 0.05, loadLossSide = 0.09;   // the share of it that is lost at twice the load
    double stiffnessLong = 22.0, stiffnessSide = 18.0;   // the slope at small slip: force / load per slip, per radian
    double slipLong = 0.10, slipSide = 0.13;        // slip (ratio, tangent of the slip angle) at the peak
    double slide = 0.78;                            // what is left of the peak when the tyre slides, dry
    double slideSlip = 5.0;                         // it slides fully at this many times the slip of the peak
    double relaxLong = 0.20, relaxSide = 0.45;      // m the wheel rolls until the force has built up
    double treadMm = 6.0, pressureKpa = 230.0;      // new tyres have 8 mm, 1.6 mm is the legal limit
};

struct SuspensionSpec {                              // all rates at the wheel, and for the whole car's weight on it
    double springRate = 32000.0;                     // N/m
    double designLoad = 4500.0;                      // N per wheel at the design height: restOnSprings() sets it
    double bumpTravel = 0.085, reboundTravel = 0.10; // m up and down from the design height
    double bumpDamping = 1500.0, reboundDamping = 3400.0;   // N s/m for slow movements
    double dampingKnee = 0.14, fastDamping = 0.35;   // above this speed (m/s) the dampers' slope falls to this share
    double bumpStopLength = 0.045, bumpStopLoad = 14000.0;   // m of rubber at the end of the way up, N to squeeze it flat
    double antiRollRate = 12000.0;                   // N per metre between the two wheels
    double rollCentre = 0.07;                        // m above the ground
    double antiPitch = 0.12;                         // N along the strut per N of brake or drive force: less dive and squat
    double unsprungMass = 42.0;                      // kg per wheel (part of the car's mass)
};

struct AxleSpec {
    double track = 1.55;          // m between the wheels' middles
    double wheelInertia = 1.2;    // kg m2 about the wheel's axis, with tyre, disc and half shaft
    TyreSpec tyre;
    SuspensionSpec suspension;
};

struct EnginePoint {
    double rpm = 0.0, torque = 0.0;   // Nm at the crankshaft with an open throttle
};
struct EngineSpec {
    bool electric = false;
    std::array<EnginePoint, 10> curve = {{{800.0, 160.0}, {2000.0, 200.0}, {4000.0, 210.0}, {6000.0, 180.0}, {6800.0, 120.0}}};
    i32 points = 5;                     // how many of them are used
    double idleRpm = 750.0;             // 0 for an electric car
    double limiterRpm = 6500.0;
    double inertia = 0.18;              // kg m2 with flywheel and the converter's outer half
    double drag0 = 18.0, drag1 = 3.0, drag2 = 0.8;   // Nm of braking with a closed throttle: drag0 + drag1 k + drag2 k^2, k = rpm / 1000
    double throttleLag = 0.07;          // s until the torque follows the pedal
    double boostShare = 0.0, boostTime = 0.6;   // turbo: the share of the torque that comes with the boost, s until it is there
    double liftRegen = 0.0;             // electric: share of the full torque that brakes when the pedal is released
    double brakeRegen = 0.0;            // electric: share of the full torque that the brake pedal may use before the discs
    bool transverse = false;            // how the crankshaft lies: the engine's jerk rolls the car, or pitches it
};

struct GearboxSpec {
    i32 gears = 6;
    std::array<double, 10> ratios = {4.0, 2.35, 1.53, 1.15, 0.86, 0.69};
    double reverseRatio = 3.3, finalDrive = 3.5;
    double efficiency = 0.93;            // from the crankshaft to the wheels
    double shiftTime = 0.30;             // s
    double upRpmEasy = 2000.0, upRpmFull = 6200.0;     // shifts up at: light and full throttle
    double downRpmEasy = 1100.0, downRpmFull = 3600.0; // shifts down below
    // the torque converter (not used by electric cars)
    double stallTorqueRatio = 1.9;       // how much it multiplies the torque at standstill
    double stallRpm = 2300.0, stallTorque = 200.0;     // with the car held, the engine makes this torque at this speed
    double couplingRatio = 0.87;         // from this speed ratio on it does not multiply any more
    double lockupRpm = 1250.0;           // the lock-up clutch closes above
    double creepForce = 700.0;           // N at the wheels with an idling engine
};

struct DriveSpec {
    double frontShare = 0.0;             // of the torque: 0 rear drive, 1 front drive, between: all four
    double lockPreload = 0.0;            // Nm between the two wheels of an axle that a limited slip differential holds ...
    double lockRamp = 0.0;               // ... and the share of the axle's torque on top (0: open)
    double centreLock = 0.0;             // Nm the coupling between the axles holds (all-wheel drive)
};

struct BrakeSpec {
    double torque = 9000.0;              // Nm, all four wheels, pedal at the floor
    double frontShare = 0.70;
    double handbrakeTorque = 1600.0;     // Nm on each rear wheel
    double response = 0.10;              // s until the pressure is there
};

struct SteeringSpec {
    double lockDeg = 34.0;               // the wheels' largest angle, mean of left and right
    double ackermann = 0.8;              // 1: the inner wheel turns exactly as much further as the smaller circle needs
    // for players with keys or a stick: full input asks for the angle that uses the tyres' grip, not for the lock
    double gripUse = 1.0;                // share of that angle
    double turnRate = 80.0, fastTurnRate = 26.0;     // degrees/s of the road wheels: standing, and at 120 km/h and more
    double returnRate = 1.7;             // times faster on the way back to straight
    double caster = 0.6;                 // released, the wheels turn into a slide by themselves, by this share
    double wheelRate = 75.0;             // degrees/s with a real wheel or a scripted driver (CarInput::directSteer)
};

struct AeroSpec {
    double dragArea = 0.70;              // m2: drag coefficient times frontal area
    double sideArea = 2.2;               // m2, the same for wind from the side
    double liftFront = 0.10, liftRear = 0.08;        // m2, lift coefficient times area on each axle (negative presses down)
};

struct AidsSpec {
    bool abs = true;
    bool traction = true;
    bool stability = true;
    bool holdAtStop = true;              // the brakes keep a stopped car until the driver wants to go; without it an automatic creeps
};

struct CarSpec {
    double mass = 1500.0;                    // kg, ready to drive with a driver
    Vec3 inertia{560.0, 2450.0, 2600.0};     // kg m2 about the centre of mass: roll, pitch, yaw
    // from the point on the ground in the middle between the four wheels, at the design height
    Vec3 centreOfMass{0.10, 0.0, 0.54};
    double wheelbase = 2.65;
    AxleSpec front, rear;
    EngineSpec engine;
    GearboxSpec gearbox;
    DriveSpec drive;
    BrakeSpec brakes;
    SteeringSpec steering;
    AeroSpec aero;
    AidsSpec aids;
    double topSpeedKmh = 0.0;                // where the electronics stop it; 0: nothing does
};

// The two first cars. Invented, with the measures of their class.
CarSpec longEstateSpec();    // long, heavy, rear-drive, V8 petrol, automatic: a person can lie down in the back
CarSpec openCompactSpec();   // light open two-door, front-drive, turbo petrol, automatic

constexpr const AxleSpec& axleOf(const CarSpec& s, int wheel) { return wheel < 2 ? s.front : s.rear; }
// The weight on one wheel of the car at rest on level ground, N
constexpr double staticLoad(const CarSpec& s, int wheel) {
    const double along = 0.5 + (wheel < 2 ? 1.0 : -1.0) * s.centreOfMass.x / s.wheelbase;
    return s.mass * kGravity * along * (0.5 + (wheel % 2 == 0 ? -1.0 : 1.0) * s.centreOfMass.y / axleOf(s, wheel).track);
}
// Sets the springs so that the car as it is now stands at its design height. For a new spec, not for a loaded car.
constexpr void restOnSprings(CarSpec& s) {
    s.front.suspension.designLoad = 0.5 * (staticLoad(s, 0) + staticLoad(s, 1));
    s.rear.suspension.designLoad = 0.5 * (staticLoad(s, 2) + staticLoad(s, 3));
}
// The same car with people or cargo in it: more mass, another centre of mass, the same springs (so it sits lower). `at`
// is in the same frame as centreOfMass. The body in the physics engine needs the new values too.
CarSpec withLoad(CarSpec s, double kg, Vec3 at);

// The highest place of a wheel's middle (spring fully compressed), from the centre of mass, in the car's axes: here the
// trace starts, and from here the suspension length is measured
Vec3 wheelTop(const CarSpec& s, int wheel);
// The suspension length with the wheel hanging free, and how far a ray from wheelTop() should look down
constexpr double wheelTravel(const CarSpec& s, int wheel) {
    return axleOf(s, wheel).suspension.bumpTravel + axleOf(s, wheel).suspension.reboundTravel;
}
constexpr double wheelReach(const CarSpec& s, int wheel) { return wheelTravel(s, wheel) + axleOf(s, wheel).tyre.radius + 0.35; }
// A ray from wheelTop() hit the ground at this distance: the suspension length at which the tyre touches it. normalUp is
// the ground normal's part along the car's up axis. (A sphere of the tyre's radius swept from wheelTop() gives that length
// directly, as the way it went; its normal points from the ground to the sphere's middle.)
constexpr double lengthFromRay(const CarSpec& s, int wheel, double distance, double normalUp) {
    return distance - axleOf(s, wheel).tyre.radius / (normalUp < 0.3 ? 0.3 : normalUp);
}

// ---- tyres and water --------------------------------------------------------------------------------------------------
// The speed at which a tyre loses the ground on this much water, km/h; huge on a film too thin for it
double aquaplaningKmh(const TyreSpec& t, double waterMm);

// What a tyre can do at its nominal load on this ground, at this speed (m/s)
struct TyreGrip {
    double along = 1.0, side = 1.0;          // peak friction coefficients
    double slipAlong = 0.1, slipSide = 0.1;  // where they are reached
    double slide = 0.8;                      // what is left of them when it slides
    double contact = 1.0;                    // the share of the footprint that still touches the ground: 0 afloat
};
TyreGrip tyreGrip(const TyreSpec& t, Surface s, double waterMm, double speed);
// The force of a tyre that has rolled at this slip for a while: x forward, y to the wheel's right, N. slipRatio: positive
// drives, -1 is a locked wheel; slipAngle: positive when the wheel drifts to its right (the force then points left).
Vec2 tyreForce(const TyreSpec& t, const TyreGrip& g, double load, double slipRatio, double slipAngle);

// ---- driving ----------------------------------------------------------------------------------------------------------
enum class Selector : u8 {
    Auto,     // the usual game logic: the brake pedal held at standstill goes backwards, the throttle forwards
    Drive, Reverse, Neutral
};
struct CarInput {
    double throttle = 0.0, brake = 0.0;   // 0 to 1
    double steer = 0.0;                   // -1 left to 1 right
    double handbrake = 0.0;               // 0 to 1, on the rear wheels
    Selector selector = Selector::Auto;
    i32 manualGear = 0;                   // 1 and up: the driver picks the forward gear; 0: the gearbox does
    bool directSteer = false;             // steer is a share of the lock, without the help for keys and sticks
    bool engineOn = true;
};

struct CarBody {
    Quat rotation;
    Vec3 velocity;           // m/s, of the centre of mass
    Vec3 angularVelocity;    // rad/s, world axes
    Vec3 gravity{0.0, 0.0, -kGravity};
    Vec3 wind;               // m/s, where the air goes
};

struct WheelContact {
    bool touching = false;           // there is ground within reach
    double length = 0.0;             // m: the suspension length at which the tyre just touches it (lengthFromRay)
    Vec3 normal{0.0, 0.0, 1.0};      // world, away from the ground
    Vec3 groundVelocity;             // m/s, when the ground itself moves
    Surface surface = Surface::Asphalt;
    double waterMm = 0.0;            // the depth of the water on it
};

// Everything the car remembers from step to step. Plain data: copy it to save it.
struct WheelState {
    double spin = 0.0, spinAngle = 0.0;              // rad/s and rad, positive forward
    double length = 0.0, lengthRate = 0.0;           // suspension, m and m/s
    double stretchLong = 0.0, stretchSide = 0.0;     // m that the tyre's body is bent against the road
    double forceLong = 0.0, forceSide = 0.0;         // N, the last tyre force on the car: forward and right
    double use = 0.0, useLong = 0.0;                 // slip / slip at the peak; its part along the wheel, positive: spins
    double brakeTorque = 0.0;                        // Nm that the caliper gives now
    double groundLength = 0.0;                       // where the ground should be if it goes on as it was
    double step = 0.0;                               // m of a kerb or a hole that the wheel has not climbed yet ...
    Vec2 stepDir;                                    // ... and the way it was going (world)
    double absTime = 10.0;                           // s since the ABS last let go
    bool grounded = false;
    friend constexpr bool operator==(const WheelState&, const WheelState&) = default;
};
struct CarState {
    std::array<WheelState, 4> wheels;
    double steer = 0.0;                   // rad, mean angle of the front wheels
    double engineSpeed = 0.0;             // rad/s
    double engineLoad = 0.0;              // 0 to 1, what the throttle gives now
    double boost = 0.0;                   // 0 to 1
    double inputShaft = 0.0;              // rad/s behind the torque converter
    double lockup = 0.0;                  // 0 to 1
    double twist = 0.0;                   // rad between gearbox and wheels
    i32 gear = 1;                         // -1 reverse, 0 neutral
    i32 nextGear = 1;                     // differs from gear while a shift down waits for the engine
    bool shifting = false;                // its clutches still slip after a shift
    double sinceShift = 10.0;             // s
    double pedal = 0.0;                   // the throttle pedal, smoothed for the choice of gears
    double brakePedal = 0.0;              // the brakes' pressure, 0 to 1
    double pedalHeld = 0.0;               // s that a pedal asks for the other direction at standstill
    double starter = 0.0;                 // s that the starter has turned
    double tractionCut = 0.0;             // 0 to 1
    double yawWanted = 0.0;               // rad/s, what the driver steers, for the stability control
    double tractionTime = 10.0, stabilityTime = 10.0;   // s since they last worked
    bool reverse = false;                 // the direction that Selector::Auto has chosen
    bool holding = false;                 // the brakes hold the stopped car
    bool running = false;                 // the engine
    bool limiting = false;                // the rev limiter has cut the fuel
    friend constexpr bool operator==(const CarState&, const CarState&) = default;
};
// A car that stands still at its design height. Also for a car that was moved by hand.
CarState restingCar(const CarSpec& s, bool engineRunning);

struct WheelStep {
    double spinAngle = 0.0, spin = 0.0;      // rad (positive: rolled forward), rad/s
    double steerAngle = 0.0;                 // rad, positive to the right
    double suspensionLength = 0.0;           // m below wheelTop()
    double load = 0.0;                       // N on the ground
    double slipRatio = 0.0, slipAngle = 0.0; // as in tyreForce()
    double skid = 0.0;                       // 0 to 1: squeal, smoke and marks
    double spray = 0.0;                      // 0 to 1: water thrown up
    Vec3 force;                              // N, what the ground does to the wheel (world); the ground gets the opposite
    bool grounded = false;
};
struct CarStep {
    Vec3 force, torque;                      // N, Nm about the centre of mass, world axes, without gravity
    std::array<WheelStep, 4> wheels;
    double engineRpm = 0.0;
    double engineLoad = 0.0;                 // 0 to 1 for the sound
    i32 gear = 0;                            // -1 reverse, 0 neutral
    bool shifting = false;
    double speedometerKmh = 0.0;             // from the driven wheels, as in a real car
    bool absWorking = false, tractionWorking = false, stabilityWorking = false;
    bool brakeLights = false, reverseLights = false;
};

CarStep stepCar(const CarSpec& spec, CarState& state, const CarBody& body, const CarInput& input,
                const std::array<WheelContact, 4>& contacts, double dt);

}  // namespace bl
