#include "bl/plan.h"
#include "bl/json.h"
#include "bl/time.h"

namespace bl {
namespace {

constexpr std::array<std::string_view, 9> kActions = {"ready", "sky", "place", "shot", "keys", "walk", "wait", "expect", "console"};
constexpr std::array<std::string_view, 10> kGauges = {"east", "north", "height", "speed", "compass", "pitch", "actors", "sunElevation", "groundLux", "ev100"};
constexpr std::array<std::string_view, 3> kPaces = {"stroll", "walk", "run"};
constexpr double kEdge = 20000.0;             // no map reaches further than 20 km from its middle
constexpr std::size_t kMostSteps = 2000;

// Small letters, digits and hyphens: part of a file's name on every system
bool isFileName(const std::string& s) {
    return !s.empty() && s.size() <= 40 && std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
    });
}

bool isMapPath(const std::string& s) {
    constexpr std::string_view start = "/Game/Maps/";
    return s.size() > start.size() && s.compare(0, start.size(), start) == 0 && std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '/';
    }) && s.back() != '/';
}

void readPoint(JsonReader& r, std::string_view key, std::optional<MapPoint>& out) {
    MapPoint p{};
    if (r.optional(key, p, -kEdge, kEdge)) out = p;
}

void readOptional(JsonReader& r, std::string_view key, std::optional<double>& out, double lo, double hi) {
    double v = 0.0;
    if (r.optional(key, v, lo, hi)) out = v;
}

void readView(JsonReader& r, PlanStep& s) {
    r.optional("compass", s.compassDeg, 0.0, 360.0);
    r.optional("pitch", s.pitchDeg, -89.0, 89.0);
}

void readFields(JsonReader& r, PlanStep& s) {
    switch (s.action) {
    case PlanAction::Ready:
        s.seconds = 1200.0;
        s.settle = 420;
        r.optional("seconds", s.seconds, 1.0, 3600.0);
        r.optional("settle", s.settle, 1.0, 6000.0);
        break;
    case PlanAction::Sky: {
        if (r.optional("clock", s.clock)) {
            DateTime t;
            if (!readDateTime(s.clock, t)) r.error("clock", "no such time, it is written \"2026-10-20 22:30\"");
        }
        readOptional(r, "clockSpeed", s.clockSpeed, 0.0, 100000.0);
        readOptional(r, "clouds", s.clouds, 0.0, 1.0);
        readOptional(r, "visibility", s.visibilityM, 50.0, 100000.0);
        readOptional(r, "exposure", s.exposureSteps, -10.0, 10.0);
        break;
    }
    case PlanAction::Place:
        if (r.has("at")) readPoint(r, "at", s.at);
        else r.error("needs \"at\": [east, north, up], where the player's feet go");
        readView(r, s);
        break;
    case PlanAction::Shot:
        s.seconds = 900.0;
        s.settle = 300;
        s.fovDeg = 70.0;
        r.optional("seconds", s.seconds, 1.0, 3600.0);
        r.optional("settle", s.settle, 1.0, 6000.0);
        readPoint(r, "at", s.at);
        readPoint(r, "to", s.to);
        if (r.has("at")) {
            r.optional("fov", s.fovDeg, 1.0, 150.0);
            if (s.to && (r.has("compass") || r.has("pitch"))) r.error("either \"to\" or \"compass\" and \"pitch\"");
            if (s.at && s.to && *s.at == *s.to) r.error("\"at\" and \"to\" are the same point");
            readView(r, s);
        } else if (s.to || r.has("fov") || r.has("compass") || r.has("pitch")) {
            r.error("without \"at\" it is the player's own view: no \"to\", \"fov\", \"compass\" or \"pitch\"");
        }
        break;
    case PlanAction::Keys: {
        r.required("seconds", s.seconds, 0.0, 600.0);
        r.optional("keys", s.keys);
        Vec2 mouse;
        r.optional("mouse", mouse, -100000.0, 100000.0);
        s.mouseRight = mouse.x;
        s.mouseUp = mouse.y;
        if (s.keys.empty() && mouse == Vec2{}) r.error("needs \"keys\", \"mouse\" or both");
        break;
    }
    case PlanAction::Walk: {
        s.seconds = 120.0;
        s.within = 0.6;
        r.optional("seconds", s.seconds, 1.0, 3600.0);
        r.optional("within", s.within, 0.2, 10.0);
        r.optional("pace", s.pace, kPaces);
        r.required("path", s.path, -kEdge, kEdge);
        if (r.has("path") && r.value()["path"].isArray() && r.value()["path"].items().empty()) r.error("path", "needs at least one corner");
        break;
    }
    case PlanAction::Wait:
        r.required("seconds", s.seconds, 0.0, 3600.0);
        break;
    case PlanAction::Expect:
        s.least = -std::numeric_limits<double>::infinity();
        s.most = std::numeric_limits<double>::infinity();
        r.required("gauge", s.gauge, kGauges);
        r.optional("least", s.least);
        r.optional("most", s.most);
        if (!r.has("least") && !r.has("most")) r.error("needs \"least\", \"most\" or both");
        if (s.least > s.most) r.error("\"least\" is more than \"most\"");
        break;
    case PlanAction::Console:
        r.required("commands", s.commands);
        break;
    }
}

// The pictures of a repeat: the second one called "a" becomes "a-2", the third "a-3"
void numberPictures(std::vector<PlanStep>& steps, std::size_t first) {
    std::vector<std::pair<std::string, i32>> seen;
    for (std::size_t i = first; i < steps.size(); i++) {
        if (steps[i].action != PlanAction::Shot) continue;
        const std::string& name = steps[i].name;
        const auto same = std::find_if(seen.begin(), seen.end(), [&](const auto& s) { return s.first == name; });
        if (same == seen.end()) seen.emplace_back(name, 1);
        else steps[i].name = name + "-" + std::to_string(++same->second);
    }
}

void readSteps(JsonReader& list, std::vector<PlanStep>& out, i32 depth);

void readStep(JsonReader& r, std::vector<PlanStep>& out, i32 depth) {
    std::string what;
    if (!r.required("do", what)) return;
    if (what == "repeat") {
        i32 times = 0;
        std::vector<PlanStep> once;
        r.required("times", times, 1.0, 1000.0);
        r.required("steps", [&](JsonReader& steps) { readSteps(steps, once, depth + 1); });
        if (depth >= 3) {
            r.error("more than three repeats inside each other");
            return;
        }
        if (out.size() + once.size() * static_cast<std::size_t>(times) > kMostSteps) {
            r.error("more than 2000 steps");
            return;
        }
        const std::size_t first = out.size();
        for (i32 i = 0; i < times; i++) out.insert(out.end(), once.begin(), once.end());
        if (depth == 0) numberPictures(out, first);
        return;
    }
    PlanStep s;
    const auto at = std::find(kActions.begin(), kActions.end(), what);
    if (at == kActions.end()) {
        std::string all;
        for (std::string_view a : kActions) all += std::string(a) + ", ";
        r.error("do", "no step is called \"" + what + "\"; there are " + all + "repeat");
        return;
    }
    s.action = static_cast<PlanAction>(at - kActions.begin());
    if (s.action == PlanAction::Shot) r.required("name", s.name);
    else r.optional("name", s.name);
    if (!s.name.empty() && !isFileName(s.name)) r.error("name", "only small letters, digits and hyphens, at most 40");
    if (r.has("record")) {
        const bool lasts = s.action == PlanAction::Walk || s.action == PlanAction::Wait || s.action == PlanAction::Keys;
        if (r.optional("record", s.record) && !isFileName(s.record)) r.error("record", "only small letters, digits and hyphens, at most 40");
        if (!lasts) r.error("record", "only walk, wait and keys can be recorded");
    }
    readFields(r, s);
    out.push_back(std::move(s));
}

void readSteps(JsonReader& list, std::vector<PlanStep>& out, i32 depth) {
    list.each([&](JsonReader& one) { readStep(one, out, depth); });
}

}  // namespace

std::string_view planActionId(PlanAction a) { return kActions[static_cast<std::size_t>(a)]; }
std::string_view planGaugeId(PlanGauge g) { return kGauges[static_cast<std::size_t>(g)]; }

bool readPlan(std::string_view text, Plan& plan, std::vector<std::string>& problems) {
    plan = {};
    JsonReport report;
    const auto read = [&](JsonReader& r) {
        r.required("about", plan.about);
        if (r.required("map", plan.map) && !isMapPath(plan.map)) r.error("map", "a map is written \"/Game/Maps/Lab\"");
        r.required("steps", [&](JsonReader& steps) { readSteps(steps, plan.steps, 0); });
        std::vector<std::string> pictures;
        for (const PlanStep& s : plan.steps) {
            if (s.action == PlanAction::Shot) pictures.push_back(s.name);
        }
        std::sort(pictures.begin(), pictures.end());
        const auto twice = std::adjacent_find(pictures.begin(), pictures.end());
        if (twice != pictures.end()) r.error("steps", "two pictures are called \"" + *twice + "\"");
        if (plan.steps.empty() && report.errors.empty()) r.error("steps", "there is nothing to do");
    };
    const std::size_t before = problems.size();
    loadJson(text, read, report);
    for (const JsonError& e : report.errors) problems.push_back(e.str());
    for (const JsonError& e : report.unknownKeys) problems.push_back(e.str());
    return problems.size() == before;
}

}  // namespace bl
