#ifndef SIN_COMPAT_ENGINE_PROBE_H
#define SIN_COMPAT_ENGINE_PROBE_H

/* Independently authored test ABI. Not a Source engine ABI or SiN retail ABI. */
#include <stdint.h>

#ifdef _WIN32
#  define SIN_ENGINE_PROBE_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#  define SIN_ENGINE_PROBE_EXPORT __attribute__((visibility("default")))
#else
#  define SIN_ENGINE_PROBE_EXPORT
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define SIN_ENGINE_PROBE_ABI_VERSION 1u
#define SIN_ENGINE_PROBE_EVENT_HANDSHAKE 1u
#define SIN_ENGINE_PROBE_MASK UINT64_C(0x53494E5F50524F42)

typedef void (*SinEngineProbeEventFn)(void *context, uint32_t event, uint64_t value);

typedef struct SinEngineProbeHostV1 {
    uint32_t struct_size;
    uint32_t abi_version;
    void *context;
    SinEngineProbeEventFn on_event;
    uint64_t challenge;
} SinEngineProbeHostV1;

typedef struct SinEngineProbeResultV1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint64_t response;
} SinEngineProbeResultV1;

enum {
    SIN_ENGINE_PROBE_OK = 0,
    SIN_ENGINE_PROBE_INVALID = 1,
    SIN_ENGINE_PROBE_VERSION_MISMATCH = 2
};

/* The host calls this exported symbol after dynamically loading this module.
 * A successful test demonstrates host->module->host calls only. It does NOT
 * establish compatibility with any Source engine, Android, game DLL, or VR API.
 */
SIN_ENGINE_PROBE_EXPORT int sin_engine_probe_handshake_v1(
    const SinEngineProbeHostV1 *host, SinEngineProbeResultV1 *result);

#ifdef __cplusplus
}
#endif
#endif
