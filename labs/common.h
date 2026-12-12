// Small helpers shared by the six lab programs.
#pragma once
#include <algorithm>
#include <vector>

#ifdef _WIN32
// High-resolution timer on Windows.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
inline double nowMs() {
    LARGE_INTEGER ticks, perSecond;
    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&perSecond);
    return 1000.0 * ticks.QuadPart / perSecond.QuadPart;
}
#else
#include <chrono>
inline double nowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}
#endif

// Median time of several runs, in milliseconds.
template <class F>
double medianMs(int runs, F f) {
    std::vector<double> t;
    for (int i = 0; i < runs; ++i) {
        double start = nowMs();
        f();
        t.push_back(nowMs() - start);
    }
    std::sort(t.begin(), t.end());
    return t[t.size() / 2];
}
