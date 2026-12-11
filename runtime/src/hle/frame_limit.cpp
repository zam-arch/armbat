#include "armbat/frame_limit.h"

#include <time.h>

#include <atomic>
#include <cerrno>
#include <cstdint>

#include "armbat/log.h"

namespace armbat::frame_limit {
namespace {

constexpr int kMinFps = 10;
constexpr int kMaxFps = 240;
constexpr std::int64_t kNanosPerSecond = 1'000'000'000;

std::atomic<std::int64_t> g_period_ns{0};
std::atomic<int> g_fps{0};

// Per thread: a guest that presents from two threads (rare, but a loading
// screen on one and the game on another happens) paces each on its own.
thread_local std::int64_t t_next_ns = 0;

std::int64_t Now() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<std::int64_t>(ts.tv_sec) * kNanosPerSecond + ts.tv_nsec;
}

void SleepUntil(std::int64_t deadline_ns) {
    timespec ts{};
    ts.tv_sec = static_cast<time_t>(deadline_ns / kNanosPerSecond);
    ts.tv_nsec = static_cast<long>(deadline_ns % kNanosPerSecond);
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, nullptr) == EINTR) {
    }
}

}  // namespace

void Configure(int fps) {
    if (fps <= 0) {
        g_fps.store(0, std::memory_order_relaxed);
        g_period_ns.store(0, std::memory_order_relaxed);
        ARMBAT_LOG_INFO("Armbat", "frame limit: off");
        return;
    }
    if (fps < kMinFps) fps = kMinFps;
    if (fps > kMaxFps) fps = kMaxFps;
    g_fps.store(fps, std::memory_order_relaxed);
    g_period_ns.store(kNanosPerSecond / fps, std::memory_order_relaxed);
    ARMBAT_LOG_INFO("Armbat", "frame limit: %d fps", fps);
}

int Current() {
    return g_fps.load(std::memory_order_relaxed);
}

void Pace() {
    const std::int64_t period = g_period_ns.load(std::memory_order_relaxed);
    if (period == 0) {
        return;
    }
    std::int64_t now = Now();
    if (t_next_ns != 0 && now < t_next_ns) {
        SleepUntil(t_next_ns);
        now = t_next_ns;
    }
    // Keep a steady cadence while the guest keeps up, but never try to catch
    // up after a slow frame (a hitch, a load): that would only burst frames.
    if (t_next_ns != 0 && now - t_next_ns < period) {
        t_next_ns += period;
    } else {
        t_next_ns = now + period;
    }
}

}  // namespace armbat::frame_limit
