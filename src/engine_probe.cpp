#include "sin_compat/engine_probe.h"

extern "C" SIN_ENGINE_PROBE_EXPORT int sin_engine_probe_handshake_v1(
    const SinEngineProbeHostV1 *host, SinEngineProbeResultV1 *result) {
    if (!host || !result) return SIN_ENGINE_PROBE_INVALID;
    // Validate sizes before reading anything after the size field.
    if (host->struct_size < sizeof(SinEngineProbeHostV1) ||
        result->struct_size < sizeof(SinEngineProbeResultV1))
        return SIN_ENGINE_PROBE_INVALID;
    if (host->abi_version != SIN_ENGINE_PROBE_ABI_VERSION)
        return SIN_ENGINE_PROBE_VERSION_MISMATCH;
    if (!host->on_event) return SIN_ENGINE_PROBE_INVALID;

    const uint64_t response = host->challenge ^ SIN_ENGINE_PROBE_MASK;
    result->abi_version = SIN_ENGINE_PROBE_ABI_VERSION;
    result->response = response;
    host->on_event(host->context, SIN_ENGINE_PROBE_EVENT_HANDSHAKE, response);
    return SIN_ENGINE_PROBE_OK;
}
