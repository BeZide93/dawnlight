// Diagnostic branch only. No GX or render-worker hooks. No writes to host objects.
#include "vertex_probe.hpp"
#include <mods/svc/hook.hpp>
#include <mods/svc/host.h>
#include <mods/svc/log.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <thread>

namespace aurora::gfx::detail {
struct FramePacket;
struct RecordedFrame { FramePacket* packet; size_t frameSlot; };
}

namespace dawnlight::vertex_probe {
namespace {
using aurora::gfx::detail::FramePacket;
using aurora::gfx::detail::RecordedFrame;
using Sync = void (*)();
using Clock = std::chrono::steady_clock;
static_assert(sizeof(void*) == 8 && sizeof(RecordedFrame) == 16);

DEFINE_HOOK_SYMBOL("aurora::gfx::detail::begin_recording", void(FramePacket&, size_t), Begin);
DEFINE_HOOK_SYMBOL("cAPIGph_Painter", void(), Painter);
DEFINE_HOOK_SYMBOL("aurora::gfx::detail::end_recording", RecordedFrame(), End);

// Verified against libmain.so from the v2.0.4 arm64-v8a release job. The debug
// packet includes an extra vector and must never be assumed to have this layout.
constexpr std::string_view expectedId = "364cadfde89f618d132dc97379afb7da671a6275";
constexpr size_t packetStride = 528, operationCount = 184, vertex = 240;
constexpr size_t frameId = 432, stagingSlot = 448, copiedVertex = 456;
constexpr size_t capacity = 5 * 1024 * 1024;
constexpr unsigned samplePeriod = 31;

template<class T>
T read(const void* base, size_t offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof(value));
    return value;
}

struct Delay {
    unsigned long long sum = 0;
    unsigned maximum = 0;
    void add(unsigned us) { sum += us; maximum = std::max(maximum, us); }
};

struct Window {
    unsigned frames = 0, samples = 0, early = 0, queued = 0, copied = 0;
    unsigned noPainter = 0, repeated = 0, noTick = 0, multiTick = 0, slow = 0;
    size_t maxBefore = 0, maxCopied = 0, peak = 0;
    Delay fifo, worker, end;
};

struct State {
    uintptr_t packets = 0;
    const void* timing = nullptr;
    Sync drain = nullptr, sync = nullptr;
    const void* packet = nullptr;
    size_t slot = 0;
    uint64_t id = 0;
    unsigned starts = 0, ends = 0, painters = 0, partial = 0;
    unsigned calls = 0, ticks = 0, painterWait = 0;
    bool enabled = false, fault = false, arena = false, sampled = false;
    bool modeKnown = false, interpolating = false, separate = false, lastArena = false;
    Window window;
};
State state;
std::thread::id owner;
std::atomic<unsigned> offThread{0};

bool onOwner() {
    if (std::this_thread::get_id() == owner) return true;
    offThread.fetch_add(1, std::memory_order_relaxed);
    return false;
}

void fail(const char* reason) {
    if (state.fault) return;
    state.fault = true;
    char line[180];
    std::snprintf(line, sizeof(line), "[VertexProbe] STOP reason=%s starts=%u ends=%u",
                  reason, state.starts, state.ends);
    svc_log->warn(mod_ctx, line);
}

bool ready() {
    if (!onOwner() || !state.enabled || state.fault) return false;
    if (offThread.load()) fail("wrong_thread");
    return !state.fault;
}

void report(const char* reason) {
    auto& w = state.window;
    if (!w.frames && !w.samples) return;
    const auto n = std::max(1u, w.samples);
    char line[640];
    std::snprintf(line, sizeof(line),
        "[VertexProbe] %s arena=%u interp=%u separate=%u frames=%u samples=%u "
        "early=%u ops=%u copies=%u before_max=%zu copied_max=%zu peak=%zu "
        "no_painter=%u repeated=%u zero_ticks=%u multi_ticks=%u "
        "fifo_us=%llu/%u worker_us=%llu/%u end_us=%llu/%u over_2ms=%u thread_errors=%u",
        reason, unsigned(state.lastArena), unsigned(state.interpolating), unsigned(state.separate),
        w.frames, w.samples, w.early, w.queued, w.copied, w.maxBefore, w.maxCopied, w.peak,
        w.noPainter, w.repeated, w.noTick, w.multiTick, w.fifo.sum/n, w.fifo.maximum,
        w.worker.sum/n, w.worker.maximum, w.end.sum/n, w.end.maximum, w.slow, offThread.load());
    svc_log->info(mod_ctx, line);
    w = {};
}

bool validPacket() {
    const auto p = state.packet;
    return p && read<uint64_t>(p, frameId) == state.id && read<size_t>(p, stagingSlot) < 5
        && read<uintptr_t>(p, vertex) != 0 && read<size_t>(p, vertex+8) <= capacity
        && read<size_t>(p, vertex+16) == capacity && read<uint8_t>(p, vertex+24) == 0;
}

HookAction begin(ModContext*, void* args, void*, void*) {
    if (!ready()) return HOOK_CONTINUE;
    if (state.packet || !args) {
        fail("unpaired_begin");
        return HOOK_CONTINUE;
    }
    const auto p = static_cast<void**>(args)[0]; // SDK passes the address of the reference argument.
    const auto slot = mods::arg<size_t>(args, 1);
    if (slot >= 2 || reinterpret_cast<uintptr_t>(p) != state.packets + slot * packetStride) {
        fail("packet_identity");
        return HOOK_CONTINUE;
    }
    state.packet = p;
    state.slot = slot;
    state.id = read<uint64_t>(p, frameId);
    state.calls = state.ticks = 0;
    state.sampled = false;
    ++state.starts;
    if (!validPacket() || read<size_t>(p, vertex+8) || read<uint32_t>(p, copiedVertex)
        || read<size_t>(p, operationCount)) fail("packet_layout");
    return HOOK_CONTINUE;
}

unsigned waitUs(Sync fn) {
    const auto start = Clock::now();
    fn();
    return static_cast<unsigned>(std::chrono::duration_cast<std::chrono::microseconds>(
        Clock::now() - start).count());
}

void mode() {
    const bool interp = read<uint8_t>(state.timing, 4) != 0;
    const bool separate = read<uint8_t>(state.timing, 5) != 0;
    if (state.modeKnown && (interp != state.interpolating || separate != state.separate
                            || state.arena != state.lastArena)) report("transition");
    state.interpolating = interp;
    state.separate = separate;
    state.lastArena = state.arena;
    state.modeKnown = true;
}

HookAction painter(ModContext*, void*, void*, void*) {
    if (!ready() || !state.packet) return HOOK_CONTINUE;
    ++state.painters;
    if (++state.calls != 1) return HOOK_CONTINUE;
    mode();
    auto& w = state.window;
    if (w.frames % samplePeriod != 0) return HOOK_CONTINUE;
    // The FIFO produces the lengths and operations. The render worker owns
    // copied.verts. Observe both only after both producers have caught up.
    const auto fifo = waitUs(state.drain);
    const auto worker = waitUs(state.sync);
    if (!validPacket()) {
        fail("painter_layout");
        return HOOK_CONTINUE;
    }
    const auto p = state.packet;
    const auto before = read<size_t>(p, vertex+8);
    const auto copied = read<uint32_t>(p, copiedVertex);
    if (copied > before) {
        fail("copy_range");
        return HOOK_CONTINUE;
    }
    state.painterWait = fifo + worker;
    w.fifo.add(fifo);
    w.worker.add(worker);
    w.maxBefore = std::max(w.maxBefore, before);
    w.maxCopied = std::max(w.maxCopied, size_t(copied));
    w.early += before != 0;
    w.copied += copied != 0;
    w.queued += read<size_t>(p, operationCount) != 0;
    state.sampled = true;
    return HOOK_CONTINUE;
}

void end(ModContext*, void*, void* result, void*) {
    if (!ready()) return;
    if (!state.packet) {
        // Activation/reload may occur inside a frame after begin_recording.
        if (state.starts || ++state.partial > 1) fail("unpaired_end");
        return;
    }
    const auto* recorded = static_cast<const RecordedFrame*>(result);
    if (!recorded || recorded->packet != state.packet || recorded->frameSlot != state.slot
        || !validPacket()) {
        fail("end_identity");
        return;
    }
    if (!state.calls) mode();
    auto& w = state.window;
    if (state.sampled) {
        const auto us = waitUs(state.sync);
        w.end.add(us);
        w.slow += us + state.painterWait > 2000;
        ++w.samples;
    }
    // end_recording returns after GX drain and before enqueue_end_frame recycles this packet.
    w.peak = std::max(w.peak, read<size_t>(state.packet, vertex+8));
    w.noPainter += state.calls == 0;
    w.repeated += state.calls > 1;
    w.noTick += state.ticks == 0;
    w.multiTick += state.ticks > 1;
    ++w.frames;
    ++state.ends;
    state.packet = nullptr;
    if (state.ends == 1 || w.frames >= 300) report("window");
}

void* resolve(const char* name, HookSymbolFlags kind) {
    HookSymbolFlags flags{};
    void* address = nullptr;
    if (svc_hook->resolve(mod_ctx, name, &address, &flags) == MOD_OK && address
        && (flags & kind) && !(flags & HOOK_SYMBOL_MULTI_NAME)) return address;
    char line[200];
    std::snprintf(line, sizeof(line), "[VertexProbe] unavailable=%s", name);
    svc_log->warn(mod_ctx, line);
    return nullptr;
}

template<class Entry>
void removeHook() {
    if (Entry::g_orig && mods::hook::uninstall<Entry>(svc_hook) != MOD_OK)
        svc_log->warn(mod_ctx, "[VertexProbe] uninstall failed, host detach required");
}
void detach() {
    state.enabled = false;
    removeHook<End>();
    removeHook<Painter>();
    removeHook<Begin>();
}
} // namespace

void start() {
    owner = std::this_thread::get_id();
    offThread.store(0);
    state = {};
    char id[65]{}, line[220];
    if (svc_host->build_id && svc_host->build_id_len <= 32) {
        for (unsigned i=0; i<svc_host->build_id_len; ++i)
            std::snprintf(id+2*i, 3, "%02x", unsigned(svc_host->build_id[i]));
    }
    const std::string_view version = svc_host->version ? svc_host->version : "";
    std::snprintf(line, sizeof(line), "[VertexProbe] start schema=1 host=%.40s id=%s",
                  version.data(), id[0] ? id : "unknown");
    svc_log->info(mod_ctx, line);
    if (id != expectedId || (version != "2.0.4.0" && version != "2.0.4"
                             && version != "v2.0.4" && version != "v2.0.4.0")) {
        fail("unsupported_host");
        return;
    }
    if (!SERVICE_HAS(svc_hook, HookService, uninstall) || !svc_hook->uninstall || !svc_hook->resolve) {
        fail("hook_service");
        return;
    }
    state.packets = reinterpret_cast<uintptr_t>(
        resolve("aurora::gfx::(anonymous namespace)::g_framePackets", HOOK_SYMBOL_DATA));
    state.timing = resolve("dusk::game_clock::g_frameTiming", HOOK_SYMBOL_DATA);
    state.drain = reinterpret_cast<Sync>(resolve("aurora::gx::fifo::drain", HOOK_SYMBOL_CODE));
    state.sync = reinterpret_cast<Sync>(resolve("aurora::gfx::synchronize", HOOK_SYMBOL_CODE));
    bool complete = state.packets && state.timing && state.drain && state.sync;
    for (const char* name : {"aurora::gfx::detail::resources", "wgpuDeviceCreateBuffer",
                             "wgpuDeviceCreateBindGroup", "wgpuQueueWriteBuffer", "wgpuBufferGetSize"})
        if (!resolve(name, HOOK_SYMBOL_CODE)) complete = false;
    if (!complete) {
        fail("symbols");
        return;
    }
    const auto b = mods::hook::add_pre<Begin>(svc_hook, begin);
    const auto p = mods::hook::add_pre<Painter>(svc_hook, painter);
    const auto e = mods::hook::add_post<End>(svc_hook, end);
    std::snprintf(line, sizeof(line), "[VertexProbe] hooks begin=%d painter=%d end=%d period=%u",
                  int(b), int(p), int(e), samplePeriod);
    svc_log->info(mod_ctx, line);
    if (b != MOD_OK || p != MOD_OK || e != MOD_OK) {
        fail("hooks");
        detach();
        return;
    }
    state.enabled = true;
}

void tick(bool inArena) {
    if (!ready()) return;
    state.arena = inArena;
    if (state.packet) ++state.ticks;
}

void stop() {
    if (!onOwner()) return;
    state.enabled = false;
    report("final");
    char line[240];
    std::snprintf(line, sizeof(line),
        "[VertexProbe] shutdown starts=%u ends=%u painters=%u partial=%u open=%u after_painter=%u "
        "thread_errors=%u fault=%u", state.starts, state.ends, state.painters, state.partial,
        unsigned(state.packet != nullptr), unsigned(state.packet && state.calls), offThread.load(),
        unsigned(state.fault));
    svc_log->info(mod_ctx, line);
    detach();
    state = {};
}
} // namespace dawnlight::vertex_probe
