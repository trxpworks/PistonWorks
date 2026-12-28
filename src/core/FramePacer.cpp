#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "core/FramePacer.h"
#include <thread>

namespace pw {
FramePacer::FramePacer() {
    // Per-process high resolution wait, without changing the system timer period.
    timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                  TIMER_MODIFY_STATE | SYNCHRONIZE);
}

FramePacer::~FramePacer() {
    if (timer) CloseHandle(timer);
}

void FramePacer::wait(Clock::time_point frameStart, int hz) {
    if (hz <= 0) { rate = 0; return; }
    const auto period = std::chrono::nanoseconds(1'000'000'000 / hz);
    target = deadline(frameStart, rate == hz ? target : frameStart, period);
    rate = hz;
    waitUntil(target);
}

bool FramePacer::audioUpdateDue(Clock::time_point start) {
    using namespace std::chrono_literals;
    waitUntil(start + 1'000'000'000ns/60);
    return Clock::now() < start + 30ms;
}

void FramePacer::waitUntil(Clock::time_point time) {
    // Swap may already have waited for the display.
    const auto remaining = time - Clock::now();
    if (remaining <= Clock::duration::zero()) return;
    if (timer) {
        LARGE_INTEGER due{};
        due.QuadPart = -(std::chrono::duration_cast<std::chrono::nanoseconds>(remaining).count()+99)/100;
        if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE) &&
            WaitForSingleObject(timer, INFINITE) == WAIT_OBJECT_0) return;
    }
    std::this_thread::sleep_until(time);
}
}
