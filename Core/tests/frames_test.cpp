#include "bl/frames.h"
#include "bl/rng.h"
#include "test.h"

using namespace bl;

namespace {
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN(), kInfinite = std::numeric_limits<double>::infinity();

FrameRun runOf(std::vector<double> ms) {
    FrameRun r;
    r.frameMs = std::move(ms);
    return r;
}
// Stretches of even frames: so many frames, each so many ms
FrameRun stretches(std::initializer_list<std::pair<int, double>> list) {
    FrameRun r;
    for (const auto& [n, ms] : list) r.frameMs.insert(r.frameMs.end(), static_cast<std::size_t>(n), ms);
    return r;
}
std::vector<i32> hitchFrames(const FrameStats& s) {
    std::vector<i32> v;
    for (const Hitch& h : s.hitches) v.push_back(h.frame);
    return v;
}
}  // namespace

BL_TEST(frames_average_is_frames_by_time) {
    // 2 frames in 40 ms are 50 fps. The mean of the fps values, 100 and 33.3, would claim 66.7.
    BL_NEAR(frameStats(runOf({10.0, 30.0})).averageFps, 50.0, 1e-9);
    // 30 s at 125 fps and 30 s at 40 fps: 3750 + 1200 frames in 60 s
    const FrameStats s = frameStats(stretches({{3750, 8.0}, {1200, 25.0}}));
    BL_EXPECT(s.frames == 4950 && s.hitches.empty());
    BL_NEAR(s.seconds, 60.0, 1e-9);
    BL_NEAR(s.averageFps, 82.5, 1e-9);
    BL_NEAR(s.low1Fps, 40.0, 1e-9);        // the slowest 50 all take 25 ms
    BL_NEAR(s.unevennessMs, 17.0 / 4949.0, 1e-9);   // one step in 4949
}

BL_TEST(frames_lows_and_percentiles_by_hand) {
    // 1 to 200 ms in a mixed order (77 has no factor in common with 200, so every one comes once), 20100 ms together
    std::vector<double> ms;
    for (int i = 0; i < 200; i++) ms.push_back(static_cast<double>(1 + i * 77 % 200));
    FrameStats s = frameStats(runOf(ms));
    BL_NEAR(s.seconds, 20.1, 1e-9);
    BL_NEAR(s.averageFps, 9.950249, 1e-6);
    BL_NEAR(s.low1Fps, 5.012531, 1e-6);   // 199 and 200 ms: 199.5 on average
    BL_NEAR(s.low01Fps, 5.0, 1e-9);       // a fifth of a frame counts as one: 200 ms
    // of 200 frames 2 are 1 %, 100 are 50 %, 190 are 95 % and 198 are 99 %. A line between two frames would give 2.99, 100.5,
    // 190.05 and 198.01.
    BL_EXPECT(s.p1Ms == 2.0 && s.p50Ms == 100.0 && s.p95Ms == 190.0 && s.p99Ms == 198.0 && s.longestMs == 200.0);
    // 1 % of 201 frames is more than two: 199, 200 and 201 ms
    ms.push_back(201.0);
    s = frameStats(runOf(ms));
    BL_NEAR(s.low1Fps, 5.0, 1e-9);
    BL_EXPECT(s.p99Ms == 199.0 && 1000.0 / s.p99Ms > s.low1Fps);

    // the examples for the nearest rank that text books use
    s = frameStats(runOf({15.0, 20.0, 35.0, 40.0, 50.0}));
    BL_EXPECT(s.p1Ms == 15.0 && s.p50Ms == 35.0 && s.p95Ms == 50.0);
    BL_EXPECT(frameStats(runOf({3.0, 6.0, 7.0, 8.0, 8.0, 10.0, 13.0, 15.0, 16.0, 20.0})).p50Ms == 8.0);
    BL_EXPECT(frameStats(runOf({3.0, 6.0, 7.0, 8.0, 8.0, 9.0, 10.0, 13.0, 15.0, 16.0, 20.0})).p50Ms == 9.0);
}

BL_TEST(frames_evenness_tells_what_the_average_hides) {
    // 40 fps on a 60 Hz display: one and two refreshes in turn. With a variable refresh rate every frame takes 25 ms.
    FrameRun turns, even = stretches({{400, 25.0}});
    for (int i = 0; i < 400; i++) turns.frameMs.push_back(i % 2 == 0 ? 1000.0 / 60.0 : 2000.0 / 60.0);
    const FrameStats a = frameStats(turns), b = frameStats(even);
    BL_NEAR(a.averageFps, 40.0, 1e-9);
    BL_NEAR(b.averageFps, 40.0, 1e-9);
    BL_NEAR(a.unevennessMs, 16.6667, 1e-4);
    BL_EXPECT(b.unevennessMs == 0.0);
    // A film's 24 pictures on such a display, for three and for two refreshes: no hitches, but never even
    FrameRun film;
    for (int i = 0; i < 240; i++) film.frameMs.push_back(i % 2 == 0 ? 50.0 : 1000.0 / 30.0);
    const FrameStats f = frameStats(film);
    BL_NEAR(f.averageFps, 24.0, 1e-9);
    BL_EXPECT(f.hitches.empty() && f.unevennessMs > 16.0);
}

BL_TEST(frames_hitches) {
    // 10 ms frames: 20 ms is twice as long and no hitch yet, a little more is one
    FrameRun r = stretches({{100, 10.0}});
    r.frameMs[50] = 20.0;
    BL_EXPECT(frameStats(r).hitches.empty());
    r.frameMs[50] = 20.5;
    r.frameMs[80] = 100.0;
    FrameStats s = frameStats(r);
    BL_EXPECT(hitchFrames(s) == (std::vector<i32>{50, 80}));
    if (s.hitches.size() == 2) {
        BL_NEAR(s.hitches[0].atSeconds, 0.5, 1e-9);      // 50 frames of 10 ms
        BL_NEAR(s.hitches[1].atSeconds, 0.8105, 1e-9);   // 79 frames of 10 ms and one of 20.5
        BL_EXPECT(s.hitches[1].ms == 100.0 && s.hitches[1].usualMs == 10.0);
    }
    // 4 ms frames (250 fps): three times as long is only 8 ms longer
    r = stretches({{40, 4.0}, {1, 12.0}, {40, 4.0}, {1, 12.5}, {40, 4.0}});
    BL_EXPECT(hitchFrames(frameStats(r)) == (std::vector<i32>{81}));
    // the frame rate drops from 60 to 20 fps and comes back: a slow stretch, no hitch
    BL_EXPECT(frameStats(stretches({{200, 16.7}, {60, 50.0}, {200, 16.7}})).hitches.empty());
    // 15 frames of 10 ms before it and 15 of 12 ms after it: the median lies between them, at 11
    BL_EXPECT(frameStats(stretches({{15, 10.0}, {1, 21.5}, {15, 12.0}})).hitches.empty());
    s = frameStats(stretches({{15, 10.0}, {1, 22.5}, {15, 12.0}}));
    BL_EXPECT(s.hitches.size() == 1 && s.hitches[0].usualMs == 11.0);
    // up to 15 slow frames in a row are hitches, 16 are a slow stretch
    BL_EXPECT(frameStats(stretches({{50, 10.0}, {15, 50.0}, {50, 10.0}})).hitches.size() == 15);
    BL_EXPECT(frameStats(stretches({{50, 10.0}, {16, 50.0}, {50, 10.0}})).hitches.empty());
    // the first and the last frame have neighbours on one side only
    BL_EXPECT(hitchFrames(frameStats(stretches({{1, 50.0}, {30, 10.0}, {1, 50.0}}))) == (std::vector<i32>{0, 31}));
    // a loading hitch every 2 s at 60 fps for a minute: 29 of them, and the 1 % low shows them while the average hardly does
    r = stretches({{3600, 1000.0 / 60.0}});
    for (std::size_t i = 120; i < 3600; i += 120) r.frameMs[i] = 100.0;
    s = frameStats(r);
    BL_EXPECT(s.hitches.size() == 29 && s.averageFps > 57.0);
    BL_NEAR(s.low1Fps, 36.0 / (29.0 * 0.1 + 7.0 / 60.0), 1e-6);   // the slowest 36: 29 hitches and 7 others
}

BL_TEST(frames_warmup) {
    // ten slow frames of 100 ms, then 10 ms with a hitch at 2 s: 10 * 0.1 s and 100 * 0.01 s before it
    FrameRun r = stretches({{10, 100.0}, {100, 10.0}, {1, 50.0}, {100, 10.0}});
    BL_NEAR(frameStats(r).averageFps, 211.0 / 3.05, 1e-9);
    for (const Warmup& w : {Warmup{10, 0.0}, Warmup{0, 1.0}, Warmup{10, 0.35}, Warmup{4, 1.0}}) {   // the longer one counts
        const FrameStats s = frameStats(r, w);
        BL_EXPECT(s.frames == 201 && s.longestMs == 50.0 && hitchFrames(s) == (std::vector<i32>{110}));
        BL_NEAR(s.averageFps, 201.0 / 2.05, 1e-9);
        if (!s.hitches.empty()) BL_NEAR(s.hitches[0].atSeconds, 2.0, 1e-9);
    }
    // a second that ends inside a frame: the frame has begun before it and goes with it
    BL_EXPECT(frameStats(r, {0, 0.95}).frames == 201 && frameStats(r, {0, 0.05}).frames == 210);
    // longer than the recording
    const FrameStats none = frameStats(r, {0, 60.0});
    BL_EXPECT(none.frames == 0 && none.averageFps == 0.0 && none.hitches.empty() && none.p50Ms == 0.0);
    BL_EXPECT(runTrust(r, {5000, 0.0}).reason == "frames.trust.short");
}

BL_TEST(frames_broken_input) {
    const FrameStats empty = frameStats({});
    BL_EXPECT(empty.frames == 0 && empty.brokenFrames == 0 && empty.seconds == 0.0 && empty.averageFps == 0.0);
    BL_EXPECT(empty.low1Fps == 0.0 && empty.longestMs == 0.0 && empty.hitches.empty());
    BL_EXPECT(!runTrust({}).trusted && runTrust({}).reason == "frames.trust.empty");

    const FrameRun nothing = runOf({0.0, -0.0, -16.7, kNaN, kInfinite, -kInfinite, 1e300, 5e-324});
    const FrameStats none = frameStats(nothing);
    BL_EXPECT(none.frames == 0 && none.brokenFrames == 8 && none.averageFps == 0.0 && none.low01Fps == 0.0);
    BL_EXPECT(runTrust(nothing).reason == "frames.trust.clock" && compareRuns(nothing, nothing).reason == "frames.trust.clock");

    const FrameStats one = frameStats(runOf({20.0}));
    BL_EXPECT(one.frames == 1 && one.p1Ms == 20.0 && one.p99Ms == 20.0 && one.longestMs == 20.0);
    BL_EXPECT(one.unevennessMs == 0.0 && one.hitches.empty());
    BL_NEAR(one.averageFps, 50.0, 1e-9);
    BL_NEAR(one.low1Fps, 50.0, 1e-9);
    BL_EXPECT(runTrust(runOf({20.0})).reason == "frames.trust.short");
    BL_EXPECT(!runTrust(runOf({20.0}), {}, {0.0, 0, 15.0}).trusted);   // even when somebody asks for no length at all

    // the clock is set an hour forward and back: nothing changes but the count, and the hitch stays where it is
    FrameRun jumps = stretches({{2000, 20.0}, {1, 3600000.0}, {500, 20.0}, {1, -3600000.0}, {500, 20.0}, {1, 90.0}, {100, 20.0}});
    const FrameStats s = frameStats(jumps);
    BL_EXPECT(s.frames == 3101 && s.brokenFrames == 2 && s.longestMs == 90.0 && s.p99Ms == 20.0 && s.hitches.size() == 1);
    BL_NEAR(s.averageFps, 3101.0 / 62.09, 1e-9);
    if (!s.hitches.empty()) BL_NEAR(s.hitches[0].atSeconds, 60.0, 1e-9);
    BL_EXPECT(runTrust(jumps).reason == "frames.trust.clock");
    // ten seconds can still be a frame, more cannot
    BL_EXPECT(frameStats(runOf({10000.0, 10001.0})).frames == 1);
}

BL_TEST(frames_who_holds_them_back) {
    FrameRun r = runOf({10.0, 10.0, 20.0, 40.0, 20.0, 50.0});
    r.gpuMs = {9.5, 5.0, 10.0, 38.0, 9.0, 0.0};
    r.gameMs = {4.0, 9.2, 8.0, 37.0, 8.0, 10.0};
    r.renderMs = {6.0, 6.0, 19.0, 5.0, 7.0, 10.0};
    // the GPU, the game thread, the render thread, both but the GPU longer, a frame limit, no GPU time (left out): of
    // 100 ms the GPU has 10 + 40, the processor 10 + 20, and 20 remain
    Bottleneck b = frameStats(r).bottleneck;
    BL_NEAR(b.gpu, 0.5, 1e-9);
    BL_NEAR(b.processor, 0.3, 1e-9);
    BL_NEAR(b.other, 0.2, 1e-9);
    // nobody knows what the render thread did: its 20 ms go to "other"
    r.renderMs.clear();
    b = frameStats(r).bottleneck;
    BL_NEAR(b.processor, 0.1, 1e-9);
    BL_NEAR(b.other, 0.4, 1e-9);
    // a 60 fps limit on a PC that could do 110: nobody works for most of the frame
    FrameRun limited = stretches({{100, 1000.0 / 60.0}});
    limited.gpuMs.assign(100, 9.0);
    limited.gameMs.assign(100, 6.0);
    BL_NEAR(frameStats(limited).bottleneck.other, 1.0, 1e-9);
    // no data, or a list that does not fit
    limited.gpuMs.pop_back();
    limited.gameMs.clear();
    b = frameStats(limited).bottleneck;
    BL_EXPECT(b.gpu == 0.0 && b.processor == 0.0 && b.other == 0.0);
}

BL_TEST(frames_video_memory) {
    FrameRun r = stretches({{50, 100.0}});   // 5 s
    BL_EXPECT(frameStats(r).videoMemoryPeakMb == 0.0 && frameStats(r).videoMemoryMeanMb == 0.0);
    // one value for each second, the last at the end of the recording; the first belongs to the warm-up
    r.videoMemoryMb = {9000.0, 5000.0, 6000.0, 7000.0, 6000.0, 8000.0};
    r.videoMemoryEverySeconds = 1.0;
    const FrameStats seconds = frameStats(r, {0, 1.0});
    BL_NEAR(seconds.videoMemoryPeakMb, 8000.0, 1e-9);
    BL_NEAR(seconds.videoMemoryMeanMb, 6400.0, 1e-9);   // 32000 / 5
    // one for each frame: 10 frames of warm-up, then 10 with 4000 and 30 with 6000 MB
    r.videoMemoryEverySeconds = 0.0;
    r.videoMemoryMb.assign(50, 6000.0);
    for (std::size_t i = 0; i < 20; i++) r.videoMemoryMb[i] = i < 10 ? 9000.0 : 4000.0;
    r.videoMemoryMb[49] = kNaN;
    const FrameStats frames = frameStats(r, {10, 0.0});
    BL_NEAR(frames.videoMemoryPeakMb, 6000.0, 1e-9);
    BL_NEAR(frames.videoMemoryMeanMb, (10.0 * 4000.0 + 29.0 * 6000.0) / 39.0, 1e-9);
}

BL_TEST(frames_trust) {
    // long enough: 30 s and 1000 frames, after the warm-up
    BL_EXPECT(runTrust(stretches({{1000, 30.0}})).trusted && runTrust(stretches({{1000, 30.0}})).reason == "frames.trust.ok");
    BL_EXPECT(runTrust(stretches({{1000, 29.9}})).reason == "frames.trust.short");
    BL_EXPECT(runTrust(stretches({{999, 33.0}})).reason == "frames.trust.short");
    BL_EXPECT(runTrust(stretches({{1000, 30.0}}), {0, 1.0}).reason == "frames.trust.short");
    BL_EXPECT(runTrust(stretches({{100, 8.0}}), {}, {0.5, 100, 15.0}).trusted);

    // a minute at 60 fps, but shaders compile for the first six seconds and halve it
    const FrameRun cold = stretches({{180, 1000.0 / 30.0}, {3240, 1000.0 / 60.0}});
    const RunTrust start = runTrust(cold);
    BL_EXPECT(!start.trusted && start.reason == "frames.trust.warmup");
    BL_NEAR(start.warmupSeconds, 6.0, 0.05);
    BL_EXPECT(runTrust(cold, {0, start.warmupSeconds}).trusted);
    // the same after two seconds that were left out already
    FrameRun colder = stretches({{4, 500.0}});
    colder.frameMs.insert(colder.frameMs.end(), cold.frameMs.begin(), cold.frameMs.end());
    BL_NEAR(runTrust(colder, {0, 2.0}).warmupSeconds, 8.0, 0.05);
    // streets that are still empty at the start make it faster, and that is no better
    BL_EXPECT(runTrust(stretches({{1200, 10.0}, {2880, 1000.0 / 60.0}})).reason == "frames.trust.warmup");

    // another program takes half of the GPU for ten seconds in the middle
    const FrameRun disturbed = stretches({{1500, 1000.0 / 60.0}, {300, 1000.0 / 30.0}, {1500, 1000.0 / 60.0}});
    BL_EXPECT(runTrust(disturbed).reason == "frames.trust.unsteady" && runTrust(disturbed).noisePercent > 15.0);
    BL_EXPECT(runTrust(disturbed, {}, {30.0, 1000, 50.0}).trusted);
    // four laps that go from 50 to 70 fps and back are fine, and so are hitches
    FrameRun laps;
    for (int i = 0; i < 3600; i++) {
        const double fps = i % 97 == 0 ? 16.0 : 60.0 + 10.0 * std::sin(2.0 * kPi * i / 900.0);
        laps.frameMs.push_back(1000.0 / fps);
    }
    BL_EXPECT(runTrust(laps).trusted && runTrust(laps).noisePercent > 1.0);

    // a list with another number of values than frames
    FrameRun lists = stretches({{2000, 20.0}});
    lists.gpuMs.assign(2000, 15.0);
    lists.videoMemoryMb.assign(40, 7000.0);
    BL_EXPECT(runTrust(lists).reason == "frames.trust.lengths");
    lists.videoMemoryEverySeconds = 1.0;
    BL_EXPECT(runTrust(lists).trusted);
    lists.gpuMs.pop_back();
    BL_EXPECT(runTrust(lists).reason == "frames.trust.lengths");
}

BL_TEST(frames_targets) {
    // the numbers of the brief, section 6: average and 1 % low
    const auto targetIs = [](GraphicsMode m, double averageFps, double low1Fps) {
        return targetOf(m).averageFps == averageFps && targetOf(m).low1Fps == low1Fps;
    };
    BL_EXPECT(targetIs(GraphicsMode::Performance, 120.0, 90.0) && targetIs(GraphicsMode::Quality, 60.0, 50.0));
    BL_EXPECT(targetIs(GraphicsMode::RayTracedUltra, 60.0, 50.0) && targetIs(GraphicsMode::Cinematic, 30.0, 28.0));
    BL_EXPECT(graphicsModeId(GraphicsMode::Performance) == "performance" && graphicsModeId(GraphicsMode::Cinematic) == "cinematic");

    // 120 Hz, but every 50th frame misses a refresh: 50 frames in 51 / 120 s are 117.65 fps, and the slowest 1 % run at 60
    FrameRun r;
    for (int i = 0; i < 6000; i++) r.frameMs.push_back(i % 50 == 0 ? 1000.0 / 60.0 : 1000.0 / 120.0);
    TargetResult t = compareWithTarget(frameStats(r), targetOf(GraphicsMode::Performance));
    BL_EXPECT(!t.passed);
    BL_NEAR(t.missedAverageFps, 120.0 - 117.647, 1e-3);
    BL_NEAR(t.missedLow1Fps, 30.0, 1e-6);
    t = compareWithTarget(frameStats(r), targetOf(GraphicsMode::Quality));
    BL_EXPECT(t.passed && t.missedAverageFps == 0.0 && t.missedLow1Fps == 0.0);
    // an even 59.94 Hz, as many displays run, is 60; 59.8 is not
    BL_EXPECT(compareWithTarget(frameStats(stretches({{600, 1001.0 / 60.0}})), targetOf(GraphicsMode::Quality)).passed);
    t = compareWithTarget(frameStats(stretches({{600, 1000.0 / 59.8}})), targetOf(GraphicsMode::RayTracedUltra));
    BL_EXPECT(!t.passed && t.missedLow1Fps == 0.0);
    BL_NEAR(t.missedAverageFps, 0.2, 1e-6);
    // fast on average, but 1 frame in 100 takes 40 ms: 25 fps where 28 are wanted
    r = stretches({{99, 25.0}, {1, 40.0}});
    t = compareWithTarget(frameStats(r), targetOf(GraphicsMode::Cinematic));
    BL_EXPECT(!t.passed && t.missedAverageFps == 0.0);
    BL_NEAR(t.missedLow1Fps, 3.0, 1e-6);
    BL_EXPECT(!compareWithTarget({}, targetOf(GraphicsMode::Cinematic)).passed);
}

BL_TEST(frames_comparing_two_builds) {
    // a camera path through streets of 50 to 70 fps, for a build whose frames take so many times as long and that stutters
    // now and then: every 100th frame takes two and a half times as long
    const auto path = [](double timesMs, double seconds, bool stutters = false) {
        FrameRun r;
        for (double t = 0.0; t < seconds;) {
            const double stutter = stutters && r.frameMs.size() % 100 == 0 ? 2.5 : 1.0;
            const double ms = timesMs * stutter * 1000.0 / (60.0 + 10.0 * std::sin(t / 3.0));
            r.frameMs.push_back(ms);
            t += ms / 1000.0;
        }
        return r;
    };
    const FrameRun before = path(1.0, 60.0);
    RunComparison c = compareRuns(before, before);
    BL_EXPECT(!c.slower && !c.faster && c.reason == "frames.compare.same" && c.average.percent == 0.0 && c.low1.noisePercent == 0.0);
    // frames that take 5 % longer: 1 / 1.05 = 95.24 % of the fps, everywhere. The streets differ by 40 %, and yet the noise
    // is small, because every street is compared with itself.
    c = compareRuns(before, path(1.05, 60.0));
    BL_EXPECT(c.slower && !c.faster && c.reason == "frames.compare.slower");
    BL_NEAR(c.average.percent, -4.76, 0.1);
    BL_NEAR(c.low1.percent, -4.76, 0.1);
    BL_EXPECT(c.average.noisePercent < 0.5 && runTrust(before).noisePercent > 5.0);
    c = compareRuns(path(1.05, 60.0), before);
    BL_EXPECT(c.faster && !c.slower && c.reason == "frames.compare.faster");
    BL_NEAR(c.average.percent, 5.0, 0.1);
    // 1 % is less than what two recordings of one build differ by
    c = compareRuns(before, path(1.01, 60.0));
    BL_EXPECT(!c.slower && c.reason == "frames.compare.same" && c.average.percent < -0.9);
    // stutters cost the average next to nothing (100 frames in the time of 101.5 are 1.5 % less), but the 1 % low gives them
    // away: it is made of nothing else then, and falls from the 50 fps of the slowest street to 60 / 2.5 = 24
    const FrameRun stutters = path(1.0, 60.0, true);
    c = compareRuns(before, stutters);
    BL_EXPECT(c.slower && c.reason == "frames.compare.slower");
    BL_NEAR(c.average.percent, -1.5, 0.1);
    BL_NEAR(c.low1.percent, -52.0, 2.0);
    BL_EXPECT(c.low1.noisePercent < 10.0);
    BL_EXPECT(compareRuns(stutters, before).faster);
    // a single hitch of 2 s ruins the 1 % low of a minute, but once is no proof: it could happen to the old build as well
    FrameRun once = before;
    once.frameMs[1800] = 2000.0;
    c = compareRuns(before, once);
    BL_EXPECT(!c.slower && c.low1.percent < -50.0 && c.low1.noisePercent > 50.0);

    // a recording that ends early is compared with the same part of the other. The second half is slower for both.
    const auto twoHalves = [](int second) { return stretches({{1800, 1000.0 / 60.0}, {second, 1000.0 / 30.0}}); };
    c = compareRuns(twoHalves(900), twoHalves(300));   // 60 s and 40 s
    BL_EXPECT(c.reason == "frames.compare.same" && std::fabs(c.average.percent) < 0.1);
    BL_EXPECT(frameStats(twoHalves(300)).averageFps > 1.1 * frameStats(twoHalves(900)).averageFps);
    // nor do the hitches count that come after the shorter one has ended
    FrameRun late = twoHalves(900);
    for (std::size_t i = 2400; i < 2700; i += 10) late.frameMs[i] = 200.0;
    c = compareRuns(late, twoHalves(300));
    BL_EXPECT(c.reason == "frames.compare.same" && std::fabs(c.low1.percent) < 0.1);
    // 300 frames of warm-up are 5 s at 60 fps and 10 s at 30: both start after 10 s
    const FrameRun fast = stretches({{600, 1000.0 / 60.0}, {4800, 10.0}}), slow = stretches({{300, 1000.0 / 30.0}, {2400, 20.0}});
    c = compareRuns(fast, slow, {300, 0.0});
    BL_NEAR(c.average.percent, -50.0, 0.1);
    BL_EXPECT(c.slower && c.average.noisePercent < 1.0);

    // nothing can be said about recordings that cannot be used
    BL_EXPECT(compareRuns({}, before).reason == "frames.trust.empty");
    BL_EXPECT(compareRuns(before, path(1.0, 20.0)).reason == "frames.trust.short");
    FrameRun jump = before;
    jump.frameMs[5] = -1.0;
    c = compareRuns(before, jump);
    BL_EXPECT(!c.slower && !c.faster && c.reason == "frames.trust.clock" && c.average.percent == 0.0);
}

// ---- random recordings --------------------------------------------------------------------------------------------------

namespace {
// Everything once more, slowly and straight from the definitions
struct SlowStats {
    double averageFps = 0.0, low1Fps = 0.0, low01Fps = 0.0;
    std::array<double, 4> percentileMs{};   // 1, 50, 95, 99
    double longestMs = 0.0, unevennessMs = 0.0;
    std::vector<i32> hitches;
};
// Takes the longest frame away again and again, until so many of a thousand are gone
double slowLowFps(std::vector<double> ms, std::size_t ofThousand) {
    const std::size_t n = ms.size();
    double taken = 0.0, sum = 0.0;
    while (taken * 1000.0 < static_cast<double>(n * ofThousand)) {
        const auto longest = std::max_element(ms.begin(), ms.end());
        sum += *longest;
        taken += 1.0;
        ms.erase(longest);
    }
    return 1000.0 / (sum / taken);
}
// The smallest of the values that at least so many percent of them do not exceed
double slowPercentile(const std::vector<double>& ms, std::size_t percent) {
    double best = kInfinite;
    for (const double v : ms) {
        const auto notAbove = static_cast<std::size_t>(std::count_if(ms.begin(), ms.end(), [&](double x) { return x <= v; }));
        if (notAbove * 100 >= percent * ms.size()) best = std::min(best, v);
    }
    return best;
}
SlowStats slowStats(const FrameRun& run, const Warmup& w) {
    std::vector<double> ms;
    std::vector<i32> place;
    double seconds = 0.0;
    for (std::size_t i = 0; i < run.frameMs.size(); i++) {
        const double v = run.frameMs[i];
        if (!(v > 0.0 && v <= 10000.0)) continue;
        double before = 0.0;
        for (std::size_t j = 0; j < i; j++) before += run.frameMs[j] > 0.0 && run.frameMs[j] <= 10000.0 ? run.frameMs[j] : 0.0;
        if (i < static_cast<std::size_t>(w.frames) || before < w.seconds * 1000.0) continue;
        ms.push_back(v);
        place.push_back(static_cast<i32>(i));
        seconds += v / 1000.0;
    }
    SlowStats s;
    if (ms.empty()) return s;
    s.averageFps = static_cast<double>(ms.size()) / seconds;
    s.low1Fps = slowLowFps(ms, 10);
    s.low01Fps = slowLowFps(ms, 1);
    s.percentileMs = {slowPercentile(ms, 1), slowPercentile(ms, 50), slowPercentile(ms, 95), slowPercentile(ms, 99)};
    s.longestMs = slowPercentile(ms, 100);
    for (std::size_t i = 1; i < ms.size(); i++) s.unevennessMs += ms[i] > ms[i - 1] ? ms[i] - ms[i - 1] : ms[i - 1] - ms[i];
    if (ms.size() > 1) s.unevennessMs /= static_cast<double>(ms.size() - 1);
    for (std::size_t i = 0; i < ms.size() && ms.size() > 1; i++) {
        std::vector<double> around;
        for (std::size_t j = 0; j < ms.size(); j++) {
            if (j != i && j + 15 >= i && j <= i + 15) around.push_back(ms[j]);
        }
        std::sort(around.begin(), around.end());
        while (around.size() > 2) {   // the median: take the ends away until one or two are left
            around.erase(around.begin());
            around.pop_back();
        }
        const double median = (around.front() + around.back()) / 2.0;
        if (ms[i] > 2.0 * median && ms[i] > median + 8.0) s.hitches.push_back(place[i]);
    }
    return s;
}
bool isClose(double a, double b) { return std::fabs(a - b) <= 1e-9 * std::max(1.0, std::fabs(b)); }

// Frame times that wander around the usual one, each like the one before it for about tau seconds
struct Wander {
    Rng r;
    double usualMs, scatter, tau;
    double state = 0.0;
    double next() {
        const double keep = std::exp(-usualMs / 1000.0 / tau), n = r.normal();
        state = keep * state + std::sqrt(1.0 - keep * keep) * n;
        return usualMs * std::max(0.1, 1.0 + scatter * state);
    }
};
}  // namespace

BL_TEST(frames_random_recordings_match_a_slow_calculation) {
    Rng r(77);
    int wrong = 0, hitches = 0;
    for (int round = 0; round < 300; round++) {
        FrameRun run;
        const u32 n = 1 + r.below(round % 10 == 0 ? 400 : 60);
        const double usual = r.range(2.0, 40.0), hitchy = r.chance(0.5) ? 0.05 : 0.0, broken = r.chance(0.3) ? 0.03 : 0.0;
        const bool rounded = r.chance(0.5);   // many equal frame times
        for (u32 i = 0; i < n; i++) {
            const double scatter = r.normal();
            double ms = usual * std::max(0.05, 1.0 + 0.2 * scatter);
            if (r.chance(hitchy)) ms += r.range(0.0, 100.0);
            if (rounded) ms = std::max(1.0, std::round(ms));
            if (r.chance(broken)) ms = r.chance(0.5) ? -ms : (r.chance(0.5) ? kNaN : 1e7);
            run.frameMs.push_back(ms);
        }
        Warmup w;
        if (r.chance(0.5)) w.frames = static_cast<i32>(r.below(n + 5));
        if (r.chance(0.5)) w.seconds = r.range(0.0, 0.3);
        const FrameStats s = frameStats(run, w);
        const SlowStats o = slowStats(run, w);
        hitches += static_cast<int>(o.hitches.size());
        const bool fps = isClose(s.averageFps, o.averageFps) && isClose(s.low1Fps, o.low1Fps) && isClose(s.low01Fps, o.low01Fps);
        const bool times = std::array{s.p1Ms, s.p50Ms, s.p95Ms, s.p99Ms} == o.percentileMs && s.longestMs == o.longestMs;
        if (!fps || !times || !isClose(s.unevennessMs, o.unevennessMs) || hitchFrames(s) != o.hitches) wrong++;
    }
    BL_EXPECT(wrong == 0 && hitches > 100);
}

BL_TEST(frames_noise_is_what_repeated_recordings_show) {
    // Record the same place 400 times. The average differs from time to time, and from a single recording runTrust must tell
    // by how much. All give 1000 / 20 = 50 fps in truth.
    double squares = 0.0, claimed = 0.0;
    int within = 0, trusted = 0;
    for (u64 seed = 0; seed < 400; seed++) {
        Wander w{Rng(seed), 20.0, 0.1, 0.4};
        FrameRun run;
        for (int i = 0; i < 2000; i++) run.frameMs.push_back(w.next());
        const double offPercent = (frameStats(run).averageFps / 50.0 - 1.0) * 100.0;
        const RunTrust t = runTrust(run);
        squares += offPercent * offPercent / 400.0;
        claimed += t.noisePercent * t.noisePercent / 400.0;
        if (std::fabs(offPercent) <= t.noisePercent) within++;
        if (t.trusted) trusted++;
    }
    BL_EXPECT(within >= 388 && trusted == 400);   // 99 % of 400 are 396, give or take 2
    // 99 % of Student's t with 9 degrees of freedom are 3.25 standard errors
    BL_NEAR(std::sqrt(claimed) / 3.25 / std::sqrt(squares), 1.0, 0.12);
}

BL_TEST(frames_comparison_rarely_errs) {
    // 100 times the same build twice, and 100 times one that is 5 % slower, on a path with streets of 50 to 75 fps, with
    // hitches that come by chance and a level that differs a little from recording to recording, as real ones do
    int wrongAlarms = 0, found = 0, twice = 0;
    for (u64 seed = 0; seed < 100; seed++) {
        const auto record = [&](std::string_view name, double timesMs) {
            Wander w{Rng(seedFor(seed, name)), 16.7, 0.04, 0.5};
            const double level = timesMs * (1.0 + 0.004 * w.r.normal());
            FrameRun run;
            for (double t = 0.0; t < 40.0;) {
                double ms = w.next() * level * (1.0 + 0.2 * std::sin(t / 4.0));
                if (w.r.chance(0.003)) ms += w.r.range(10.0, 40.0);
                run.frameMs.push_back(ms);
                t += ms / 1000.0;
            }
            return run;
        };
        const FrameRun before = record("before", 1.0);
        const RunComparison same = compareRuns(before, record("same", 1.0)), slower = compareRuns(before, record("slower", 1.05));
        if (same.slower || same.faster) wrongAlarms++;
        if (slower.slower) found++;
        if (compareRuns(record("slower", 1.05), before).slower) twice++;
    }
    BL_EXPECT(wrongAlarms <= 6 && found >= 95 && twice <= 2);
}
