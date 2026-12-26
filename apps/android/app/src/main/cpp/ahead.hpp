// SPDX-License-Identifier: MIT
// Works the sound out ahead of the loudspeaker. A phone's processor has slow cores and fast ones, and moves work between them as it
// sees fit: a big engine, on a slow core for a moment, isn't finished in time, and a loudspeaker that gets nothing cracks. So a thread
// of its own keeps some sound ready, and the loudspeaker's thread only copies it. If even that runs dry, the sound fades out and in again.
#pragma once
#include <semaphore.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <thread>
#include <vector>
#ifdef __ANDROID__
#include <dlfcn.h>
#endif

// Tells Android how long a piece of sound took and how long it may take, so that it picks a core that is fast enough before the work comes
// late instead of after (Android 13 and later). Looked up while running, because the app also installs where it doesn't exist.
class Haste {
public:
#ifdef __ANDROID__
    void begin(int64_t want) {
        void* lib = dlopen("libandroid.so", RTLD_NOW); if (!lib) return;
        const auto manager = reinterpret_cast<void* (*)()>(dlsym(lib, "APerformanceHint_getManager"));
        const auto create = reinterpret_cast<void* (*)(void*, const int32_t*, size_t, int64_t)>(dlsym(lib, "APerformanceHint_createSession"));
        report = reinterpret_cast<int (*)(void*, int64_t)>(dlsym(lib, "APerformanceHint_reportActualWorkDuration")); close = reinterpret_cast<void (*)(void*)>(dlsym(lib, "APerformanceHint_closeSession"));
        if (!manager || !create || !report || !close) return;
        void* m = manager(); const int32_t me = static_cast<int32_t>(gettid()); if (m) session = create(m, &me, 1, want);
    }
    void took(int64_t ns) { if (session && ns > 0) report(session, ns); }
    void end() { if (session) close(session); session = nullptr; }
    bool on() const { return session != nullptr; }
private:
    void* session = nullptr; int (*report)(void*, int64_t) = nullptr; void (*close)(void*) = nullptr;
#else
    void begin(int64_t) {} void took(int64_t) {} void end() {} bool on() const { return false; }
#endif
};

class Ahead {
public:
    static constexpr int ROOM = 16384, PIECE = 192, LEAST = 1440, MOST = 7680;      // frames: the ring, what is made at a time, and the reserve, 30 to 160 ms
    explicit Ahead(std::function<void(float*, int, int)> make) : make(std::move(make)) { sem_init(&call, 0, 0); }
    ~Ahead() { stop(); sem_destroy(&call); }

    // Not while something reads. burst: how much the loudspeaker asks for at once.
    void start(int burst) {
        stop(); in = out = 0; least = clamp(LEAST + burst); want = std::max(want.load(), least); lowest = ROOM; asked = burst; dry = true; loud = 0; last[0] = last[1] = 0;
        on = true; maker = std::thread([this] { work(); });
    }
    void stop() { if (!maker.joinable()) return; on = false; sem_post(&call); maker.join(); }

    // The loudspeaker's thread: never waits, never asks the system for memory.
    void read(float* to, int n) {
        const uint32_t from = out.load(std::memory_order_relaxed); const int there = static_cast<int>(in.load(std::memory_order_acquire) - from);
        if (n > asked) asked = std::min(n, ROOM - 2 * PIECE);
        if (dry && there >= std::min(want.load(), least) && there >= n) dry = false;                  // enough in hand again
        const int take = dry ? 0 : std::min(there, n); const bool ends = !dry && there < n;
        if (!dry && there < lowest) lowest = there;
        for (int i = 0; i < take; ++i) {
            const float* a = &ring[((from + i) % ROOM) * 2]; loud = std::min(1.0f, loud + 1.0f / 240);
            const float by = loud * (ends ? static_cast<float>(take - i) / static_cast<float>(take) : 1); to[2 * i] = last[0] = a[0] * by; to[2 * i + 1] = last[1] = a[1] * by;
        }
        for (int i = take; i < n; ++i) { last[0] *= 0.98f; last[1] *= 0.98f; to[2 * i] = last[0]; to[2 * i + 1] = last[1]; }      // nothing more: what is left dies away within 2 ms, without a click
        out.store(from + take, std::memory_order_release);
        if (ends) { dry = true; loud = 0; gaps.fetch_add(1); }
        sem_post(&call);
    }

    int  reserve() const { return want; }
    int  missed() const { return gaps; }
    bool hurried() const { return hinted; }

private:
    std::function<void(float*, int, int)> make;          // where to, how many frames, and how many are still waiting before them
    std::thread maker; sem_t call;
    std::vector<float> ring = std::vector<float>(ROOM * 2);
    std::atomic<uint32_t> in{0}, out{0}; std::atomic<int> want{LEAST}, lowest{ROOM}, asked{0}, gaps{0}; std::atomic<bool> on{false}, hinted{false};
    int least = LEAST; bool dry = true; float loud = 0, last[2]{};
    static int clamp(int v) { return std::max(LEAST, std::min(MOST, v)); }

    void work() {
        using Clock = std::chrono::steady_clock;
        setpriority(PRIO_PROCESS, static_cast<id_t>(syscall(SYS_gettid)), -19);                      // what Android calls urgent audio
        Haste haste; haste.begin(4'000'000); hinted = haste.on();                                    // 10 ms of sound should take 4
        int64_t spent = 0; int made = 0, since = 0, had = gaps, calm = 0, patience = 300; float piece[PIECE * 2];
        while (on) {
            const uint32_t at = in.load(std::memory_order_relaxed);
            const int waiting = static_cast<int>(at - out.load(std::memory_order_acquire));
            if (waiting >= std::max(want.load(), asked + PIECE)) { timespec t; clock_gettime(CLOCK_REALTIME, &t); t.tv_nsec += 20'000'000; if (t.tv_nsec >= 1'000'000'000) { t.tv_nsec -= 1'000'000'000; ++t.tv_sec; } sem_timedwait(&call, &t); continue; }
            const auto t0 = Clock::now(); make(piece, PIECE, waiting); spent += std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t0).count();
            for (int i = 0; i < PIECE; ++i) { float* a = &ring[((at + i) % ROOM) * 2]; a[0] = piece[2 * i]; a[1] = piece[2 * i + 1]; }
            in.store(at + PIECE, std::memory_order_release);
            if ((made += PIECE) >= 480) { haste.took(spent * 480 / made); spent = 0; made = 0; }
            // It ran dry, or came close: keep more. After half a minute without trouble a little less again, for quick pedals, and more patiently each time that was too early.
            if ((since += PIECE) >= 4800) {
                since = 0; const int low = lowest.exchange(ROOM), g = gaps;
                ++calm;
                if (g != had) { want = clamp(want + 960); calm = 0; patience = std::min(patience * 2, 6000); } else if (low < want / 4) { want = clamp(want + 240); calm = 0; }
                else if (calm >= patience) { want = std::max(least, want - 480); calm = 0; }
                had = g;
            }
        }
        haste.end();
    }
};
