// What a recording of frame times says: how fast and how even it ran, where it hitched and what held it back; whether the
// recording can be trusted, whether a graphics mode meets its target, and whether one build is slower than another.
// Record without V-Sync, frame limit and frame generation. The first two hide what the PC can do, and generated frames
// come in pairs of a short and a long one, which look like hitches here.
#pragma once
#include "bl/base.h"

namespace bl {

// A recording, one value per frame, in order
struct FrameRun {
    std::vector<double> frameMs;   // from the start of a frame to the start of the next one
    // Each of the others may stay empty. A value of 0 means that nothing was measured in that frame.
    std::vector<double> gpuMs;      // the GPU's work on the frame
    std::vector<double> gameMs;     // the game thread's work, without the time it waits
    std::vector<double> renderMs;   // the same for the render thread or the RHI thread, whichever takes longer
    std::vector<double> videoMemoryMb;
    double videoMemoryEverySeconds = 0.0;   // 0: a value for each frame; 1: a value for each second
};

// What to leave out at the start, while shaders, textures and light settle: so many frames and so many seconds, whichever
// is more
struct Warmup {
    i32 frames = 0;
    double seconds = 0.0;
};

// A frame that takes more than twice as long as the median of the 15 frames before and the 15 after it, and more than 8 ms
// longer. A lasting change of the frame rate is none.
struct Hitch {
    i32 frame = 0;            // its place in the recording, from 0
    double atSeconds = 0.0;   // when it starts. Both count the warm-up as well, to find the hitch in a video or a trace.
    double ms = 0.0;
    double usualMs = 0.0;   // that median
};

// What holds the frame rate back, as shares of the time: together 1, or all 0 without the data. It is the one that works
// for at least 90 % of a frame, and when both do, the one that works longer.
struct Bottleneck {
    double gpu = 0.0;
    double processor = 0.0;   // the game thread or the render thread
    double other = 0.0;       // a frame limit, V-Sync, or something that was not measured; a faster build may not show then
};

// Percentiles are by nearest rank: the shortest frame time that at least p % of the frames keep to. It is always one that a
// player has seen. NumPy, spreadsheets and most capture tools put a value between two frames instead (types 1 and 7 of
// Hyndman and Fan 1996); from 1000 frames on the two hardly differ.
// Some overlays show 1000 / p99Ms as "1 % low". That is the best of the slowest 1 % of the frames, not their mean, and so
// never lower than the number here.
struct FrameStats {
    i32 frames = 0;            // that were counted: without the warm-up and the broken ones
    double seconds = 0.0;      // that they took together
    double averageFps = 0.0;   // frames / seconds
    double low1Fps = 0.0;      // "1 % low": 1000 / the mean time of the slowest 1 % of the frames, rounded up to whole ones
    double low01Fps = 0.0;     // the same for 0.1 %; below 10,000 frames it says little more than longestMs
    double p1Ms = 0.0, p50Ms = 0.0, p95Ms = 0.0, p99Ms = 0.0;
    double longestMs = 0.0;
    double unevennessMs = 0.0;   // how much a frame differs from the one before it, on average: 0 is perfectly even
    std::vector<Hitch> hitches;
    Bottleneck bottleneck;
    double videoMemoryPeakMb = 0.0, videoMemoryMeanMb = 0.0;
    // Frame times in the whole recording that cannot be right: below a microsecond, negative, not a number, or longer than
    // 10 s, as after a jump of the clock. They are left out of everything else.
    i32 brokenFrames = 0;
};
// All 0 when nothing is left
FrameStats frameStats(const FrameRun& run, const Warmup& warmup = {});

// ---- can the recording be trusted? -------------------------------------------------------------------------------------

struct TrustRules {
    double leastSeconds = 30.0;
    i32 leastFrames = 1000;   // the slowest 1 % are then at least ten frames
    // Public recordings of real games have a noise of 0.1 to 1 % while the scene stays the same, 6 to 12 % on a lap or a
    // camera path, and more when it leads through very different scenes. That can still be repeated exactly: raise the
    // limit for such a path, or record it twice and use compareRuns.
    double mostNoisePercent = 15.0;
};
struct RunTrust {
    bool trusted = false;
    // "frames.trust.ok", or the first thing that is wrong: ".empty", ".clock" (broken frames), ".short", ".lengths" (not a
    // value for each frame), ".warmup" (the start is unlike the rest), ".unsteady"
    std::string_view reason;
    // How sure the average is: +- this much with 99 % confidence, judged by how much the tenths of the recording differ.
    // 0 when it is empty, short or has broken frames.
    double noisePercent = 0.0;
    double warmupSeconds = 0.0;   // for ".warmup": what to leave out instead, from the start of the recording
};
RunTrust runTrust(const FrameRun& run, const Warmup& warmup = {}, const TrustRules& rules = {});

// ---- targets -----------------------------------------------------------------------------------------------------------

// The modes that have a target; photo mode makes stills
enum class GraphicsMode : u8 { Performance = 0, Quality, RayTracedUltra, Cinematic };
inline constexpr std::array<GraphicsMode, 4> kGraphicsModes = {GraphicsMode::Performance, GraphicsMode::Quality,
                                                               GraphicsMode::RayTracedUltra, GraphicsMode::Cinematic};
// Their names in data files and reports, in this order
inline constexpr std::array<std::string_view, 4> kGraphicsModeIds = {"performance", "quality", "rayTracedUltra", "cinematic"};
constexpr std::string_view graphicsModeId(GraphicsMode m) { return kGraphicsModeIds[static_cast<std::size_t>(m)]; }

struct FrameTarget {
    double averageFps = 0.0, low1Fps = 0.0;
};
constexpr FrameTarget targetOf(GraphicsMode m) {
    constexpr std::array<FrameTarget, 4> targets = {{{120.0, 90.0}, {60.0, 50.0}, {60.0, 50.0}, {30.0, 28.0}}};
    return targets[static_cast<std::size_t>(m)];
}

struct TargetResult {
    bool passed = false;
    double missedAverageFps = 0.0, missedLow1Fps = 0.0;   // how much is missing; 0 where the target is met
};
// 0.2 % less is enough: a "60 Hz" display often shows 60 / 1.001 = 59.94 pictures a second
TargetResult compareWithTarget(const FrameStats& stats, const FrameTarget& target);

// ---- is one build slower than another? ---------------------------------------------------------------------------------

struct FpsChange {
    double percent = 0.0;        // + is faster
    double noisePercent = 0.0;   // chance alone changes it by more than +- this in 1 of 100 cases
};
struct RunComparison {
    FpsChange average, low1;
    bool slower = false;   // the average or the 1 % low fell by more than the noise
    bool faster = false;   // one of them rose by more than that, and neither fell
    // "frames.compare.slower", ".faster" or ".same"; or "frames.trust.empty", ".clock" or ".short" when that is true of
    // one of the recordings, and nothing can be said
    std::string_view reason;
};
// Both recordings must show the same things at the same time: the same place, or the same camera path. The method: cut both
// into ten equal parts of time and work out the change without part 1 of both, then without part 2 of both, and so on. If
// the change is real, it hardly matters which part is missing; how much the ten answers differ gives the noise (a paired
// jackknife). Slow and fast scenes along the path do no harm, because both recordings have them in the same part.
// Two recordings of one build are never the same either: up to 2 % (average) and 5 % (1 % low) a change counts as noise.
RunComparison compareRuns(const FrameRun& before, const FrameRun& after, const Warmup& warmup = {});

}  // namespace bl
