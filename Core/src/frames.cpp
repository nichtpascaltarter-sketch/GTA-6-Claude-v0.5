#include "bl/frames.h"
#include <bit>

namespace bl {

namespace {
constexpr double kShortestFrameMs = 0.001, kLongestFrameMs = 10000.0;   // what else a clock says is wrong
constexpr std::size_t kFramesAround = 15;   // on each side of a possible hitch: slow frames in a row must stay a minority
constexpr double kHitchTimes = 2.0, kHitchMoreMs = 8.0;
constexpr double kBusyShare = 0.9;   // of the frame: who works that long holds it back
constexpr std::size_t kParts = 10;   // 10 to 30 parts do for such an estimate (Schmeiser 1982, "Batch size effects")
constexpr double kStudentT = 3.250;   // 99 % of Student's t distribution with kParts - 1 = 9 degrees of freedom
constexpr double kStartDiffers = 0.05;
constexpr double kTargetTolerance = 0.002;
// In 42 pairs of public recordings (20 to 60 s) that show the same scene with the same settings, the average differs by up
// to 1.7 %; the 1 % low by up to 6.3 %, in four of five pairs by less than 2.5 %
constexpr double kLeastAveragePercent = 2.0, kLeastLow1Percent = 5.0;

struct TimedFrame {
    double ms, startMs;
    std::size_t index;   // in the recording
};
struct Timeline {
    std::vector<TimedFrame> frames;   // without the warm-up and the broken ones
    double ms = 0.0;                  // that they take together
    i32 broken = 0;
};

// Not a number and infinite are told by their bits: a compiler's "fast math" may assume that they do not exist
bool isMeasured(double v) { return (std::bit_cast<u64>(v) & 0x7FF0000000000000ull) != 0x7FF0000000000000ull && v > 0.0; }

Timeline timeline(const FrameRun& run, const Warmup& warmup) {
    Timeline t;
    double startMs = 0.0;
    for (std::size_t i = 0; i < run.frameMs.size(); i++) {
        const double ms = run.frameMs[i];
        if (!isMeasured(ms) || ms < kShortestFrameMs || ms > kLongestFrameMs) {
            t.broken++;
            continue;
        }
        if (static_cast<i64>(i) >= warmup.frames && startMs >= warmup.seconds * 1000.0) {
            t.frames.push_back({ms, startMs, i});
            t.ms += ms;
        }
        startMs += ms;
    }
    return t;
}

// 1000 / the mean of the slowest 1 / part of these frame times, which are sorted
double lowFps(const std::vector<double>& sorted, std::size_t part) {
    const std::size_t n = (sorted.size() + part - 1) / part;
    double sum = 0.0;
    for (std::size_t i = sorted.size() - n; i < sorted.size(); i++) sum += sorted[i];
    return 1000.0 * static_cast<double>(n) / sum;
}
double percentileMs(const std::vector<double>& sorted, std::size_t percent) {
    return sorted[(sorted.size() * percent + 99) / 100 - 1];
}

std::vector<Hitch> hitchesOf(const std::vector<TimedFrame>& frames) {
    std::vector<Hitch> found;
    for (std::size_t i = 0; i < frames.size(); i++) {
        std::array<double, 2 * kFramesAround> around{};
        std::size_t n = 0;
        for (std::size_t j = i - std::min(i, kFramesAround); j < std::min(i + kFramesAround + 1, frames.size()); j++) {
            if (j != i) around[n++] = frames[j].ms;
        }
        if (n == 0) break;
        std::sort(around.begin(), around.begin() + static_cast<std::ptrdiff_t>(n));
        const double usual = (around[(n - 1) / 2] + around[n / 2]) / 2.0, ms = frames[i].ms;
        if (ms <= kHitchTimes * usual || ms <= usual + kHitchMoreMs) continue;
        found.push_back({static_cast<i32>(frames[i].index), frames[i].startMs / 1000.0, ms, usual});
    }
    return found;
}

Bottleneck bottleneckOf(const FrameRun& run, const std::vector<TimedFrame>& frames) {
    Bottleneck b;
    double all = 0.0;
    for (const TimedFrame& f : frames) {
        // a frame counts when every list that is there has a value for it
        std::array<double, 3> ms{};
        std::size_t lists = 0, values = 0;
        for (std::size_t k = 0; k < ms.size(); k++) {
            const std::vector<double>& list = k == 0 ? run.gpuMs : (k == 1 ? run.gameMs : run.renderMs);
            if (list.size() != run.frameMs.size()) continue;
            lists++;
            if (!isMeasured(list[f.index])) continue;
            values++;
            ms[k] = list[f.index];
        }
        if (values == 0 || values < lists) continue;
        const double gpu = ms[0], processor = std::max(ms[1], ms[2]);
        all += f.ms;
        if (std::max(gpu, processor) < kBusyShare * f.ms) b.other += f.ms;
        else if (gpu >= processor) b.gpu += f.ms;
        else b.processor += f.ms;
    }
    if (all <= 0.0) return b;
    return {b.gpu / all, b.processor / all, b.other / all};
}

bool isMemoryPerFrame(const FrameRun& run) { return !(run.videoMemoryEverySeconds > 0.0); }

void addVideoMemory(FrameStats& s, const FrameRun& run, const std::vector<TimedFrame>& frames) {
    double sum = 0.0, count = 0.0;
    const auto add = [&](double mb) {
        if (!isMeasured(mb)) return;
        s.videoMemoryPeakMb = std::max(s.videoMemoryPeakMb, mb);
        sum += mb;
        count += 1.0;
    };
    const std::vector<double>& list = run.videoMemoryMb;
    if (!isMemoryPerFrame(run)) {
        for (std::size_t i = 0; i < list.size(); i++) {
            const double atMs = static_cast<double>(i) * run.videoMemoryEverySeconds * 1000.0;
            if (atMs >= frames.front().startMs && atMs <= frames.back().startMs + frames.back().ms) add(list[i]);
        }
    } else if (list.size() == run.frameMs.size()) {
        for (const TimedFrame& f : frames) add(list[f.index]);
    }
    if (count > 0.0) s.videoMemoryMeanMb = sum / count;
}

// ---- how sure is a number? Ask again with one tenth of the time left out.

struct Answers {
    double all = 0.0;
    std::array<double, kParts> without{};   // each tenth of the time
};
// The spread of the ten answers, as the noise of the whole: Quenouille's and Tukey's jackknife, by whole parts because
// neighbouring frames are alike
double noiseOf(const std::array<double, kParts>& answers) {
    double mean = 0.0, squares = 0.0;
    for (const double a : answers) mean += a / static_cast<double>(kParts);
    for (const double a : answers) squares += (a - mean) * (a - mean);
    return kStudentT * std::sqrt(squares * static_cast<double>(kParts - 1) / static_cast<double>(kParts));
}
// The part of the time in which a frame starts. What lies behind the last part belongs to none.
std::size_t partOf(const TimedFrame& f, double firstMs, double partMs) {
    return static_cast<std::size_t>(std::min((f.startMs - firstMs) / partMs, static_cast<double>(kParts)));
}
double fpsOf(double frames, double ms) { return ms > 0.0 ? 1000.0 * frames / ms : 0.0; }

struct PartSums {
    std::array<double, kParts> ms{}, frames{};
};
PartSums partSums(const Timeline& t, double partMs) {
    PartSums s;
    for (const TimedFrame& f : t.frames) {
        const std::size_t part = partOf(f, t.frames.front().startMs, partMs);
        if (part == kParts) continue;
        s.ms[part] += f.ms;
        s.frames[part] += 1.0;
    }
    return s;
}
Answers averageAnswers(const PartSums& s) {
    double ms = 0.0, frames = 0.0;
    for (std::size_t p = 0; p < kParts; p++) {
        ms += s.ms[p];
        frames += s.frames[p];
    }
    Answers a;
    a.all = fpsOf(frames, ms);
    for (std::size_t p = 0; p < kParts; p++) a.without[p] = fpsOf(frames - s.frames[p], ms - s.ms[p]);
    return a;
}
Answers low1Answers(const Timeline& t, double partMs) {
    const auto low = [&](std::size_t leaveOut) {
        std::vector<double> ms;
        for (const TimedFrame& f : t.frames) {
            const std::size_t part = partOf(f, t.frames.front().startMs, partMs);
            if (part != kParts && part != leaveOut) ms.push_back(f.ms);
        }
        std::sort(ms.begin(), ms.end());
        return ms.empty() ? 0.0 : lowFps(ms, 100);
    };
    Answers a;
    a.all = low(kParts);
    for (std::size_t p = 0; p < kParts; p++) a.without[p] = low(p);
    return a;
}

// Whether there is enough to work with at all: a text key, or nothing
std::string_view whyUnusable(const FrameRun& run, const Timeline& t, const TrustRules& rules) {
    if (run.frameMs.empty()) return "frames.trust.empty";
    if (t.broken > 0) return "frames.trust.clock";
    const bool enough = t.ms >= rules.leastSeconds * 1000.0 && static_cast<i64>(t.frames.size()) >= rules.leastFrames;
    if (t.frames.empty() || !enough) return "frames.trust.short";
    return {};
}

// How many tenths at the start are unlike the rest: they are more than 5 % faster or slower, and without them the average is
// at least twice as sure. After MSER, which cuts where the standard error of what is left is smallest (White 1997, "An
// effective truncation heuristic for bias reduction in simulation output"). At most three: the more it may leave out, the
// more often an ordinary change of scene looks like a start (simulated: up to 4 % of the recordings with three tenths,
// 10 % with five).
std::size_t partsToLeaveOut(const PartSums& s) {
    std::array<double, kParts> fps{};
    for (std::size_t p = 0; p < kParts; p++) fps[p] = fpsOf(s.frames[p], s.ms[p]);
    const auto mean = [&](std::size_t from, std::size_t to) {
        double sum = 0.0;
        for (std::size_t p = from; p < to; p++) sum += fps[p];
        return sum / static_cast<double>(to - from);
    };
    const auto errorSquared = [&](std::size_t from) {
        const double m = mean(from, kParts), n = static_cast<double>(kParts - from);
        double squares = 0.0;
        for (std::size_t p = from; p < kParts; p++) squares += (fps[p] - m) * (fps[p] - m);
        return squares / (n * (n - 1.0));
    };
    std::size_t best = 0;
    for (std::size_t from = 1; from <= 3; from++) {
        if (errorSquared(from) < errorSquared(best)) best = from;
    }
    if (best == 0 || errorSquared(best) > errorSquared(0) / 4.0) return 0;
    const double rest = mean(best, kParts);
    return rest > 0.0 && std::fabs(mean(0, best) / rest - 1.0) > kStartDiffers ? best : 0;
}

FpsChange changeBetween(const Answers& before, const Answers& after) {
    const auto percent = [](double from, double to) { return from > 0.0 ? 100.0 * (to / from - 1.0) : 0.0; };
    std::array<double, kParts> without{};
    for (std::size_t p = 0; p < kParts; p++) without[p] = percent(before.without[p], after.without[p]);
    return {percent(before.all, after.all), noiseOf(without)};
}
}  // namespace

FrameStats frameStats(const FrameRun& run, const Warmup& warmup) {
    const Timeline t = timeline(run, warmup);
    FrameStats s;
    s.brokenFrames = t.broken;
    if (t.frames.empty()) return s;
    std::vector<double> sorted;
    sorted.reserve(t.frames.size());
    for (const TimedFrame& f : t.frames) sorted.push_back(f.ms);
    std::sort(sorted.begin(), sorted.end());

    s.frames = static_cast<i32>(t.frames.size());
    s.seconds = t.ms / 1000.0;
    s.averageFps = fpsOf(static_cast<double>(t.frames.size()), t.ms);
    s.low1Fps = lowFps(sorted, 100);
    s.low01Fps = lowFps(sorted, 1000);
    s.p1Ms = percentileMs(sorted, 1);
    s.p50Ms = percentileMs(sorted, 50);
    s.p95Ms = percentileMs(sorted, 95);
    s.p99Ms = percentileMs(sorted, 99);
    s.longestMs = sorted.back();
    for (std::size_t i = 1; i < t.frames.size(); i++) s.unevennessMs += std::fabs(t.frames[i].ms - t.frames[i - 1].ms);
    if (t.frames.size() > 1) s.unevennessMs /= static_cast<double>(t.frames.size() - 1);
    s.hitches = hitchesOf(t.frames);
    s.bottleneck = bottleneckOf(run, t.frames);
    addVideoMemory(s, run, t.frames);
    return s;
}

RunTrust runTrust(const FrameRun& run, const Warmup& warmup, const TrustRules& rules) {
    const Timeline t = timeline(run, warmup);
    RunTrust r;
    r.reason = whyUnusable(run, t, rules);
    if (!r.reason.empty()) return r;
    const PartSums sums = partSums(t, t.ms / static_cast<double>(kParts));
    const Answers average = averageAnswers(sums);
    r.noisePercent = 100.0 * noiseOf(average.without) / average.all;

    const auto fits = [&](const std::vector<double>& list) { return list.empty() || list.size() == run.frameMs.size(); };
    const std::size_t start = partsToLeaveOut(sums);
    if (!fits(run.gpuMs) || !fits(run.gameMs) || !fits(run.renderMs) || (isMemoryPerFrame(run) && !fits(run.videoMemoryMb))) {
        r.reason = "frames.trust.lengths";
    } else if (start > 0) {
        r.reason = "frames.trust.warmup";
        r.warmupSeconds = (t.frames.front().startMs + t.ms * static_cast<double>(start) / static_cast<double>(kParts)) / 1000.0;
    } else if (r.noisePercent > rules.mostNoisePercent) {
        r.reason = "frames.trust.unsteady";
    } else {
        r.reason = "frames.trust.ok";
        r.trusted = true;
    }
    return r;
}

TargetResult compareWithTarget(const FrameStats& stats, const FrameTarget& target) {
    const auto missing = [](double fps, double wanted) { return fps >= wanted * (1.0 - kTargetTolerance) ? 0.0 : wanted - fps; };
    TargetResult r;
    r.missedAverageFps = missing(stats.averageFps, target.averageFps);
    r.missedLow1Fps = missing(stats.low1Fps, target.low1Fps);
    r.passed = r.missedAverageFps <= 0.0 && r.missedLow1Fps <= 0.0;
    return r;
}

RunComparison compareRuns(const FrameRun& before, const FrameRun& after, const Warmup& warmup) {
    Timeline a = timeline(before, warmup), b = timeline(after, warmup);
    if (warmup.frames > 0 && !a.frames.empty() && !b.frames.empty()) {
        // so many frames take longer in the slower one: both start where the later one does
        const Warmup same{0, std::max(a.frames.front().startMs, b.frames.front().startMs) / 1000.0};
        a = timeline(before, same);
        b = timeline(after, same);
    }
    RunComparison r;
    r.reason = whyUnusable(before, a, {});
    if (r.reason.empty()) r.reason = whyUnusable(after, b, {});
    if (!r.reason.empty()) return r;
    const double partMs = std::min(a.ms, b.ms) / static_cast<double>(kParts);   // of the longer one only as much as both have
    r.average = changeBetween(averageAnswers(partSums(a, partMs)), averageAnswers(partSums(b, partMs)));
    r.low1 = changeBetween(low1Answers(a, partMs), low1Answers(b, partMs));

    const auto beyond = [](const FpsChange& c, double least) { return std::fabs(c.percent) > std::max(c.noisePercent, least); };
    const bool average = beyond(r.average, kLeastAveragePercent), low1 = beyond(r.low1, kLeastLow1Percent);
    r.slower = (average && r.average.percent < 0.0) || (low1 && r.low1.percent < 0.0);
    r.faster = (average || low1) && !r.slower;
    r.reason = r.slower ? "frames.compare.slower" : (r.faster ? "frames.compare.faster" : "frames.compare.same");
    return r;
}

}  // namespace bl
