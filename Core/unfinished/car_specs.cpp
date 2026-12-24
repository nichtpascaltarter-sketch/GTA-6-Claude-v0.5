#include "bl/car.h"

// The cars of the game. Invented; the measures are those of their class:
// - mass, centre of mass and inertia: the averages and the measured estates and small two-doors in SAE 1999-01-1336
//   (113 cars of 1979 to 1997: roll 0.67, pitch 0.97 and yaw 1.02 of m times half the track or wheelbase squared, the centre
//   of mass at 0.39 of the height)
// - springs, dampers, anti-roll bars: typical values of a vehicle dynamics compendium (1 to 1.5 Hz, 0.3 of critical damping)
// - drive and brakes: fitted to published road tests of such cars, see car_test.cpp
namespace bl {

CarSpec longEstateSpec() {
    CarSpec s;
    s.mass = 1920.0;
    s.wheelbase = 2.95;
    s.centreOfMass = {0.04, 0.0, 0.57};
    s.inertia = {800.0, 4650.0, 4900.0};

    TyreSpec t;   // 245/50 R 17: 0.338 m
    t.radius = 0.338;
    t.width = 0.240;
    t.springRate = 245000.0;
    t.nominalLoad = 4700.0;
    t.gripLong = 1.05;
    t.gripSide = 0.94;
    t.stiffnessLong = 22.0;
    t.stiffnessSide = 17.0;
    t.slipLong = 0.11;
    t.slipSide = 0.135;
    s.front.tyre = s.rear.tyre = t;
    s.front.tyre.stiffnessSide = 12.5;   // the soft steering linkage and bushes included: it understeers
    s.front.tyre.slipSide = 0.150;
    s.front.track = 1.60;
    s.rear.track = 1.60;
    s.front.wheelInertia = 1.35;
    s.rear.wheelInertia = 1.50;

    SuspensionSpec& f = s.front.suspension;
    f.springRate = 33000.0;
    f.bumpTravel = 0.090;
    f.reboundTravel = 0.105;
    f.bumpDamping = 1700.0;
    f.reboundDamping = 3700.0;
    f.antiRollRate = 12500.0;
    f.rollCentre = 0.07;
    f.antiPitch = 0.08;
    f.unsprungMass = 44.0;
    SuspensionSpec& r = s.rear.suspension;
    r.springRate = 36000.0;   // stiffer behind: it is built to carry
    r.bumpTravel = 0.105;
    r.reboundTravel = 0.105;
    r.bumpDamping = 1700.0;
    r.reboundDamping = 3700.0;
    r.antiRollRate = 4000.0;
    r.rollCentre = 0.11;
    r.antiPitch = 0.10;
    r.unsprungMass = 46.0;

    s.engine.curve = {{{700.0, 300.0}, {1500.0, 390.0}, {2500.0, 455.0}, {3500.0, 490.0}, {4200.0, 495.0}, {5000.0, 465.0}, {5600.0, 425.0}, {6000.0, 380.0}, {6400.0, 300.0}}};
    s.engine.points = 9;       // 249 kW at 5,600
    s.engine.idleRpm = 650.0;
    s.engine.limiterRpm = 6200.0;
    s.engine.inertia = 0.26;
    s.engine.drag0 = 32.0;     // 5 litres (friction after Heywood, and the closed throttle)
    s.engine.drag1 = 5.0;
    s.engine.drag2 = 1.6;
    s.gearbox.gears = 6;
    s.gearbox.ratios = {4.10, 2.36, 1.54, 1.15, 0.86, 0.69};
    s.gearbox.reverseRatio = 3.35;
    s.gearbox.finalDrive = 3.15;
    s.gearbox.efficiency = 0.87;
    s.gearbox.upRpmEasy = 1750.0;
    s.gearbox.upRpmFull = 5900.0;
    s.gearbox.downRpmEasy = 1000.0;
    s.gearbox.downRpmFull = 3500.0;
    s.gearbox.stallTorqueRatio = 1.9;
    s.gearbox.stallRpm = 2300.0;
    s.gearbox.stallTorque = 440.0;
    s.gearbox.lockupRpm = 1150.0;
    s.gearbox.creepForce = 950.0;
    s.drive.frontShare = 0.0;
    s.drive.lockPreload = 60.0;
    s.drive.lockRamp = 0.25;
    s.brakes.torque = 10800.0;
    s.brakes.frontShare = 0.70;
    s.brakes.handbrakeTorque = 1900.0;
    s.steering.lockDeg = 35.5;
    s.aero.dragArea = 0.75;
    s.aero.sideArea = 2.9;
    s.aero.liftFront = 0.16;
    s.aero.liftRear = 0.10;
    s.topSpeedKmh = 240.0;
    restOnSprings(s);
    return s;
}

CarSpec openCompactSpec() {
    CarSpec s;
    s.mass = 1350.0;
    s.wheelbase = 2.47;
    s.centreOfMass = {0.29, 0.0, 0.52};   // 62 % on the front wheels
    s.inertia = {470.0, 1960.0, 2130.0};

    TyreSpec t;   // 205/45 R 17: 0.308 m
    t.radius = 0.308;
    t.width = 0.200;
    t.springRate = 225000.0;
    t.nominalLoad = 3400.0;
    t.gripLong = 1.07;
    t.gripSide = 0.98;
    t.stiffnessLong = 24.0;
    t.stiffnessSide = 19.0;
    t.slipLong = 0.105;
    t.slipSide = 0.120;
    t.relaxSide = 0.40;
    s.front.tyre = s.rear.tyre = t;
    s.front.tyre.stiffnessSide = 14.0;
    s.front.tyre.slipSide = 0.135;
    s.front.track = 1.46;
    s.rear.track = 1.465;
    s.front.wheelInertia = 1.05;
    s.rear.wheelInertia = 0.85;

    SuspensionSpec& f = s.front.suspension;
    f.springRate = 33000.0;
    f.bumpTravel = 0.080;
    f.reboundTravel = 0.090;
    f.bumpDamping = 1500.0;
    f.reboundDamping = 3200.0;
    f.antiRollRate = 10500.0;
    f.rollCentre = 0.06;
    f.antiPitch = 0.06;
    f.unsprungMass = 36.0;
    SuspensionSpec& r = s.rear.suspension;
    r.springRate = 25000.0;
    r.bumpTravel = 0.085;
    r.reboundTravel = 0.090;
    r.bumpDamping = 1150.0;
    r.reboundDamping = 2500.0;
    r.antiRollRate = 8500.0;
    r.rollCentre = 0.12;
    r.antiPitch = 0.12;
    r.unsprungMass = 30.0;
    r.bumpStopLoad = 10000.0;

    s.engine.curve = {{{800.0, 120.0}, {1400.0, 215.0}, {1700.0, 245.0}, {4300.0, 245.0}, {5000.0, 238.0}, {5500.0, 226.0}, {6000.0, 200.0}, {6500.0, 165.0}}};
    s.engine.points = 8;       // 130 kW at 5,500
    s.engine.idleRpm = 750.0;
    s.engine.limiterRpm = 6400.0;
    s.engine.inertia = 0.16;
    s.engine.drag0 = 13.0;     // 1.6 litres
    s.engine.drag1 = 2.0;
    s.engine.drag2 = 0.6;
    s.engine.boostShare = 0.45;
    s.engine.boostTime = 0.35;
    s.engine.transverse = true;
    s.gearbox.gears = 6;
    s.gearbox.ratios = {4.15, 2.36, 1.52, 1.14, 0.87, 0.69};
    s.gearbox.reverseRatio = 3.40;
    s.gearbox.finalDrive = 3.70;
    s.gearbox.efficiency = 0.90;
    s.gearbox.shiftTime = 0.28;
    s.gearbox.upRpmEasy = 1950.0;
    s.gearbox.upRpmFull = 6000.0;
    s.gearbox.downRpmEasy = 1150.0;
    s.gearbox.downRpmFull = 3700.0;
    s.gearbox.stallTorqueRatio = 1.85;
    s.gearbox.stallRpm = 2500.0;
    s.gearbox.stallTorque = 220.0;
    s.gearbox.lockupRpm = 1300.0;
    s.gearbox.creepForce = 750.0;
    s.drive.frontShare = 1.0;
    s.brakes.torque = 7600.0;
    s.brakes.frontShare = 0.78;
    s.brakes.handbrakeTorque = 1300.0;
    s.steering.lockDeg = 32.5;
    s.aero.dragArea = 0.72;
    s.aero.sideArea = 1.9;
    s.aero.liftFront = 0.10;
    s.aero.liftRear = 0.12;
    restOnSprings(s);
    return s;
}

}  // namespace bl
