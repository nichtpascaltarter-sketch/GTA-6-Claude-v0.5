#include "bl/plan.h"
#include "test.h"
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace bl;

// Reads a plan with the given steps
static bool read(const std::string& steps, Plan& plan, std::vector<std::string>& problems) {
    problems.clear();
    return readPlan("{\"about\": \"a test\", \"map\": \"/Game/Maps/Lab\", \"steps\": [" + steps + "]}", plan, problems);
}

BL_TEST(plan_steps) {
    Plan p;
    std::vector<std::string> problems;
    BL_EXPECT(read(R"({"do": "ready"},
                      {"do": "sky", "clock": "2026-10-20 22:30", "clouds": 0.5},
                      {"do": "place", "at": [1, 2, 0.15], "compass": 270, "pitch": -5},
                      {"do": "shot", "name": "door", "at": [0, 0, 1.7], "to": [0, 9, 1.7], "fov": 40},
                      {"do": "shot", "name": "own-view", "settle": 60},
                      {"do": "keys", "keys": ["W", "LeftShift"], "mouse": [100, -20], "seconds": 2, "record": "run"},
                      {"do": "walk", "path": [[1, 2], [3, 4]], "pace": "run"},
                      {"do": "wait", "seconds": 60, "record": "street"},
                      {"do": "expect", "gauge": "sunElevation", "least": -20},
                      {"do": "console", "commands": ["stat unit"]})", p, problems));
    BL_EXPECT(p.about == "a test" && p.map == "/Game/Maps/Lab" && p.steps.size() == 10);
    if (p.steps.size() != 10) return;
    BL_EXPECT(p.steps[0].action == PlanAction::Ready && p.steps[0].seconds > 60.0 && p.steps[0].settle > 60);
    BL_EXPECT(p.steps[1].clock == "2026-10-20 22:30" && p.steps[1].clouds == 0.5 && !p.steps[1].visibilityM && !p.steps[1].clockSpeed);
    BL_EXPECT(p.steps[2].at == (MapPoint{1, 2, 0.15}) && p.steps[2].compassDeg == 270.0 && p.steps[2].pitchDeg == -5.0);
    BL_EXPECT(p.steps[3].name == "door" && p.steps[3].to == (MapPoint{0, 9, 1.7}) && p.steps[3].fovDeg == 40.0);
    BL_EXPECT(!p.steps[4].at && p.steps[4].settle == 60);
    BL_EXPECT(p.steps[5].keys.size() == 2 && p.steps[5].mouseRight == 100.0 && p.steps[5].mouseUp == -20.0 && p.steps[5].record == "run");
    BL_EXPECT(p.steps[6].path.size() == 2 && p.steps[6].path[1] == (Vec2{3, 4}) && p.steps[6].pace == Pace::Run && p.steps[6].within > 0.0);
    BL_EXPECT(p.steps[7].action == PlanAction::Wait && p.steps[7].seconds == 60.0);
    BL_EXPECT(p.steps[8].gauge == PlanGauge::SunElevation && p.steps[8].least == -20.0 && std::isinf(p.steps[8].most));
    BL_EXPECT(p.steps[9].commands.size() == 1);
    BL_EXPECT(planActionId(PlanAction::Console) == "console" && planGaugeId(PlanGauge::Ev100) == "ev100");
}

BL_TEST(plan_repeats) {
    Plan p;
    std::vector<std::string> problems;
    BL_EXPECT(read(R"({"do": "repeat", "times": 3, "steps": [
                         {"do": "shot", "name": "a"},
                         {"do": "repeat", "times": 2, "steps": [{"do": "shot", "name": "b"}, {"do": "wait", "seconds": 1, "record": "r"}]}]})", p, problems));
    BL_EXPECT(p.steps.size() == 15);
    std::string names;
    for (const PlanStep& s : p.steps) names += s.name + " ";
    BL_EXPECT(names == "a b  b-2  a-2 b-3  b-4  a-3 b-5  b-6  ");
    BL_EXPECT(problems.empty());
}

BL_TEST(plan_mistakes) {
    struct { const char* steps; const char* part; } const wrong[] = {
        {R"({"do": "jump"})", "no step is called \"jump\""},
        {R"({"wait": 5})", "do"},
        {R"({"do": "wait"})", "seconds"},
        {R"({"do": "wait", "seconds": -1})", "seconds"},
        {R"({"do": "wait", "seconds": 1, "second": 2})", "second"},
        {R"({"do": "shot"})", "name"},
        {R"({"do": "shot", "name": "Two Words"})", "small letters"},
        {R"({"do": "shot", "name": "a"}, {"do": "shot", "name": "a"})", "two pictures are called \"a\""},
        {R"({"do": "repeat", "times": 2, "steps": [{"do": "shot", "name": "a"}]}, {"do": "shot", "name": "a-2"})", "two pictures are called \"a-2\""},
        {R"({"do": "shot", "name": "a", "fov": 50})", "the player's own view"},
        {R"({"do": "shot", "name": "a", "at": [0, 0, 1], "to": [0, 0, 1]})", "the same point"},
        {R"({"do": "shot", "name": "a", "at": [0, 0, 1], "to": [0, 1, 1], "compass": 5})", "either"},
        {R"({"do": "shot", "name": "a", "at": [0, 0]})", "at"},
        {R"({"do": "shot", "name": "a", "record": "r"})", "can be recorded"},
        {R"({"do": "place", "compass": 5})", "feet"},
        {R"({"do": "keys", "seconds": 1})", "\"keys\", \"mouse\" or both"},
        {R"({"do": "walk", "path": []})", "at least one corner"},
        {R"({"do": "walk", "path": [[0, 1, 2]]})", "path"},
        {R"({"do": "walk", "path": [[0, 1]], "pace": "fast"})", "pace"},
        {R"({"do": "expect", "gauge": "speed"})", "\"least\", \"most\" or both"},
        {R"({"do": "expect", "gauge": "speed", "least": 3, "most": 2})", "more than"},
        {R"({"do": "expect", "gauge": "mood", "least": 3})", "gauge"},
        {R"({"do": "sky", "clock": "2026-13-01"})", "no such time"},
        {R"({"do": "sky", "clouds": 2})", "clouds"},
        {R"({"do": "repeat", "times": 1000, "steps": [{"do": "wait", "seconds": 1}, {"do": "wait", "seconds": 1}, {"do": "wait", "seconds": 1}]})", "2000 steps"},
        {R"({"do": "repeat", "times": 0, "steps": [{"do": "wait", "seconds": 1}]})", "times"},
        {"", "nothing to do"},
    };
    for (const auto& w : wrong) {
        Plan p;
        std::vector<std::string> problems;
        BL_EXPECT(!read(w.steps, p, problems));
        std::string all;
        for (const std::string& s : problems) all += s + "\n";
        const bool told = all.find(w.part) != std::string::npos;
        BL_EXPECT(told);
        if (!told) std::printf("  %s\n  gave: %s\n", w.steps, all.c_str());
    }
    Plan p;
    std::vector<std::string> problems;
    BL_EXPECT(!readPlan("{", p, problems) && problems.size() == 1);
    problems.clear();
    BL_EXPECT(!readPlan(R"({"about": "x", "map": "/Engine/Maps/Entry", "steps": [{"do": "ready"}]})", p, problems) && problems.size() == 1);
}

// Every plan in Tests/plans, as the game will read it
BL_TEST(plan_files) {
    int files = 0;
    std::error_code error;
    for (const auto& f : std::filesystem::directory_iterator(BL_PLANS_DIR, error)) {
        if (f.path().extension() != ".json") continue;
        files++;
        std::ifstream in(f.path(), std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Plan p;
        std::vector<std::string> problems;
        BL_EXPECT(readPlan(text, p, problems));
        for (const std::string& s : problems) std::printf("  %s: %s\n", f.path().filename().string().c_str(), s.c_str());
        BL_EXPECT(!p.steps.empty() && (p.steps[0].action == PlanAction::Ready || p.steps[0].action == PlanAction::Sky));
    }
    BL_EXPECT(files >= 4);
}
