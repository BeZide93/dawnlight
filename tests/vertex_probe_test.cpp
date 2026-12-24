// Compile with the pinned SDK. Execute the real callbacks with two synthetic ARM64 packets.
#include "../src/vertex_probe.cpp"
#include <cassert>
#include <string>

ModContext* mod_ctx = nullptr;
HookService hooks{};
HostService host{};
LogService logger{};
const HookService* svc_hook = &hooks;
const HostService* svc_host = &host;
const LogService* svc_log = &logger;

namespace {
using namespace dawnlight::vertex_probe;
alignas(8) unsigned char storage[2][528]{}, timing[24]{};
std::string logText;
int installs, removes, waits;
bool denyPainter, missingSymbol;
void waitStub() { ++waits; }
void logLine(ModContext*, const char* text) { logText += text; logText += '\n'; }

template<class T>
void put(unsigned slot, size_t offset, T value) {
    std::memcpy(storage[slot]+offset, &value, sizeof(value));
}

void openFrame(size_t slot) {
    std::memset(storage[slot], 0, 528);
    put(slot, 240, uintptr_t{1});
    put(slot, 256, size_t{5242880});
    put(slot, 432, uint64_t{47});
    void* args[] = {storage[slot], &slot};
    assert(begin(nullptr, args, nullptr, nullptr) == HOOK_CONTINUE);
}

void closeFrame(size_t slot) {
    RecordedFrame rec{reinterpret_cast<FramePacket*>(storage[slot]), slot};
    end(nullptr, nullptr, &rec, nullptr);
}

void setup() {
    static uint8_t id[20];
    for (unsigned i=0; i<20; ++i)
        id[i] = uint8_t(std::stoul(std::string(expectedId.substr(i*2, 2)), nullptr, 16));
    host.build_id = id;
    host.build_id_len = 20;
    host.version = "2.0.4.0";
    logger.warn = logger.info = logLine;
    hooks.header = SERVICE_HEADER(HookService,1,1);
    hooks.resolve = [](ModContext*, const char* name, void** address, HookSymbolFlags* flags) {
        *flags = HOOK_SYMBOL_DATA;
        if (std::strstr(name, "g_framePackets")) *address = storage;
        else if (std::strstr(name, "g_frameTiming")) *address = timing;
        else {
            *address = reinterpret_cast<void*>(waitStub);
            *flags = HOOK_SYMBOL_CODE;
        }
        return missingSymbol ? MOD_UNAVAILABLE : MOD_OK;
    };
    mod_meta_hook_Begin.resolved = storage[0];
    mod_meta_hook_Painter.resolved = storage[1];
    mod_meta_hook_End.resolved = timing;
    hooks.install = [](ModContext*, void* target, void*, void** orig) {
        ++installs;
        *orig = target;
        return MOD_OK;
    };
    hooks.uninstall = [](ModContext*, void*, void**) { ++removes; return MOD_OK; };
    hooks.add_pre = [](ModContext*, void*, HookPreFn cb, const HookOptions*) {
        return denyPainter && cb == painter ? MOD_CONFLICT : MOD_OK;
    };
    hooks.add_post = [](ModContext*, void*, HookPostFn, const HookOptions*) { return MOD_OK; };
}
}

int main() {
    setup();
    host.build_id_len = 0;
    start();
    assert(state.fault && !installs);
    stop();
    host.build_id_len = 20;
    missingSymbol = true;
    start();
    assert(state.fault && !installs);
    stop();
    missingSymbol = false;
    denyPainter = true;
    start();
    assert(!state.enabled && installs == 3 && removes == installs);
    stop();
    denyPainter = false;
    start();
    closeFrame(0); // enabled during an existing frame
    assert(state.partial == 1 && !state.fault);
    openFrame(1);
    tick(true);
    timing[4] = timing[5] = 1;
    put(1, 184, size_t{3});
    put(1, 248, size_t{128});
    put(1, 456, uint32_t{64});
    unsigned char saved[528];
    std::memcpy(saved, storage[1], 528);
    painter(nullptr, nullptr, nullptr, nullptr);
    closeFrame(1);
    assert(std::memcmp(saved, storage[1], 528) == 0);
    assert(logText.find("arena=1 interp=1 separate=1") != std::string::npos);
    assert(logText.find("early=1 ops=1 copies=1 before_max=128 copied_max=64 peak=128") != std::string::npos);
    assert(waits == 3);
    for (int i=0; i<31; ++i) {
        openFrame(i%2);
        painter(nullptr, nullptr, nullptr, nullptr);
        closeFrame(i%2);
    }
    assert(waits == 6 && state.window.noTick == 31 && !state.fault);
    openFrame(0);
    tick(false);
    stop();
    assert(logText.find("open=1 after_painter=0") != std::string::npos && installs == removes);
    start();
    openFrame(0);
    put(0, 256, size_t{0});
    painter(nullptr, nullptr, nullptr, nullptr);
    assert(state.fault);
    stop();
    start();
    openFrame(1);
    closeFrame(0);
    assert(state.fault);
    stop();
    start();
    openFrame(1);
    std::thread other([] { painter(nullptr, nullptr, nullptr, nullptr); });
    other.join();
    tick(true);
    assert(offThread == 1 && state.fault);
    stop();
    assert(installs == removes);
    std::puts("Vertex probe lifecycle, timing, layout and thread checks passed");
}
