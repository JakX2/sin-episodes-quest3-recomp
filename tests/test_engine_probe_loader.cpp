#include "sin_compat/engine_probe.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

namespace {
struct Observation {
    int calls = 0;
    uint32_t event = 0;
    uint64_t value = 0;
};

void record(void *context, uint32_t event, uint64_t value) {
    auto *o = static_cast<Observation *>(context);
    ++o->calls;
    o->event = event;
    o->value = value;
}

bool check(bool good, const char *description) {
    if (!good) std::fprintf(stderr, "FAIL engine probe: %s\n", description);
    return good;
}
} // namespace

int main(int argc, char **argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: test_engine_probe_loader <path-to-probe-module>\n");
        return 2;
    }
#ifdef _WIN32
    HMODULE library = LoadLibraryA(argv[1]);
    if (!library) return check(false, "LoadLibrary"), 3;
    auto *symbol = reinterpret_cast<void *>(GetProcAddress(library, "sin_engine_probe_handshake_v1"));
#else
    void *library = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!library) {
        std::fprintf(stderr, "dlopen failed: %s\n", dlerror());
        return 3;
    }
    void *symbol = dlsym(library, "sin_engine_probe_handshake_v1");
#endif
    using Handshake = int (*)(const SinEngineProbeHostV1 *, SinEngineProbeResultV1 *);
    Handshake handshake = nullptr;
    // POSIX dlsym: transfer the opaque symbol pointer without a C++ cast.
    static_assert(sizeof(handshake) == sizeof(symbol), "function/data pointer representation differs");
    std::memcpy(&handshake, &symbol, sizeof(handshake));
    if (!check(handshake != nullptr, "exported symbol resolves")) return 4;

    Observation observation{};
    SinEngineProbeHostV1 host{sizeof(SinEngineProbeHostV1), SIN_ENGINE_PROBE_ABI_VERSION,
                              &observation, record, UINT64_C(0x123456789ABCDEF0)};
    SinEngineProbeResultV1 result{sizeof(SinEngineProbeResultV1), 0xFFFFu, 0};
    if (!check(handshake(&host, &result) == SIN_ENGINE_PROBE_OK, "valid handshake")) return 5;
    if (!check(observation.calls == 1 && observation.event == SIN_ENGINE_PROBE_EVENT_HANDSHAKE &&
               result.abi_version == SIN_ENGINE_PROBE_ABI_VERSION &&
               result.response == (host.challenge ^ SIN_ENGINE_PROBE_MASK) &&
               observation.value == result.response, "dynamic callback + challenge proof")) return 6;

    host.challenge = UINT64_C(0xFFFFFFFFFFFFFFFF);
    if (!check(handshake(&host, &result) == SIN_ENGINE_PROBE_OK &&
               observation.calls == 2 &&
               result.response == (host.challenge ^ SIN_ENGINE_PROBE_MASK),
               "fresh host challenge observed on second call")) return 7;
    host.abi_version = 2u;
    if (!check(handshake(&host, &result) == SIN_ENGINE_PROBE_VERSION_MISMATCH &&
               observation.calls == 2, "incompatible ABI refused without callback")) return 8;
    host.abi_version = SIN_ENGINE_PROBE_ABI_VERSION;
    host.struct_size = 4u;
    if (!check(handshake(&host, &result) == SIN_ENGINE_PROBE_INVALID &&
               observation.calls == 2, "undersized host rejected")) return 9;
    host.struct_size = sizeof(SinEngineProbeHostV1);
    result.struct_size = 4u;
    if (!check(handshake(&host, &result) == SIN_ENGINE_PROBE_INVALID &&
               observation.calls == 2, "undersized result rejected")) return 10;
    result.struct_size = sizeof(SinEngineProbeResultV1);
    host.on_event = nullptr;
    if (!check(handshake(&host, &result) == SIN_ENGINE_PROBE_INVALID &&
               observation.calls == 2, "null callback rejected")) return 11;
    host.on_event = record;
    if (!check(handshake(nullptr, &result) == SIN_ENGINE_PROBE_INVALID &&
               handshake(&host, nullptr) == SIN_ENGINE_PROBE_INVALID &&
               observation.calls == 2, "null structs rejected")) return 12;
#ifdef _WIN32
    FreeLibrary(library);
#else
    dlclose(library);
#endif
    std::puts("PASS: original-free dynamically loaded module and host callback, ABI/version/size refusal");
    return 0;
}
