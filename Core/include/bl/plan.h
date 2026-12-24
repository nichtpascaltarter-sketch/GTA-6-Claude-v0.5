// A test plan: what the test director (Source/Borderline/Director) does in the running game without anybody at the PC,
// step by step. Plans are text files under Tests/plans/, and Tests/plans/README.md lists every step. Core's tests read all
// of them with this reader, so that a typing error is found here and not on the PC.
#pragma once
#include "bl/base.h"
#include <optional>

namespace bl {

enum class PlanAction : u8 { Ready, Sky, Place, Shot, Keys, Walk, Wait, Expect, Console };
std::string_view planActionId(PlanAction a);   // "ready"

// What a step "expect" can look at
enum class PlanGauge : u8 {
    East, North, Height,              // the player's feet on the map, in metres
    Speed,                            // over the ground, in metres per second
    Compass, Pitch,                   // where the player looks, in degrees
    Actors,                           // how many things there are in the loaded part of the map
    SunElevation, GroundLux, Ev100,   // the sky: the sun's height in degrees, the light on level ground, the camera's exposure
};
std::string_view planGaugeId(PlanGauge g);   // "sunElevation"

enum class Pace : u8 { Stroll, Walk, Run };

using MapPoint = std::array<double, 3>;   // the map's own coordinates in metres: east, north, up

struct PlanStep {
    PlanAction action = PlanAction::Wait;
    std::string name;       // of the picture's file; for the other steps only what the result calls them
    std::string record;     // when given, frame times and video memory are recorded under this name while the step runs
    double seconds = 0.0;   // how long it lasts, or the longest it may take
    i32 settle = 0;         // the frames in a row in which nothing is missing before a picture counts as finished

    std::optional<MapPoint> at;   // where the camera goes, or the player's feet
    std::optional<MapPoint> to;   // what the camera looks at; without it the two angles count
    double compassDeg = 0.0, pitchDeg = 0.0;
    double fovDeg = 0.0;          // horizontal

    std::vector<Vec2> path;   // the corners of the way, east and north
    double within = 0.0;      // a corner counts as reached this many metres from it
    Pace pace = Pace::Walk;

    std::vector<std::string> keys;            // real keys that are held, by Unreal's names: "W", "LeftShift"
    double mouseRight = 0.0, mouseUp = 0.0;   // mouse steps per second

    std::string clock;   // the sky: what is not given stays as it is
    std::optional<double> clockSpeed, clouds, visibilityM, exposureSteps;

    std::vector<std::string> commands;   // for the console

    PlanGauge gauge = PlanGauge::Speed;
    double least = 0.0, most = 0.0;      // infinite where the plan gives no limit
};

struct Plan {
    std::string about;   // one sentence for whoever reads the result
    std::string map;     // "/Game/Maps/Lab"
    std::vector<PlanStep> steps;   // with every "repeat" written out
};

// Reads a plan. False when it has a mistake; `problems` then says where and what, and `plan` is what could be read.
bool readPlan(std::string_view text, Plan& plan, std::vector<std::string>& problems);

}  // namespace bl
