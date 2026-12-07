#include "registry.hpp"
#include "../native_rng/retail_rng.hpp"

#include <cassert>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace sin_native_interfaces;

int main() {
    int older = 1, newer = 2, other = 3, calls = 0, status = -9;
    const Registry server({
        {"GameMovement001", [&]() -> void* { ++calls; return &older; }},
        {"GameMovement001", [&]() -> void* {
            assert(status == interface_ok);
            ++calls;
            return &newer;
        }},
        {"IEffects001", []() -> void* { return nullptr; }}
    });
    const Registry client({
        {"GameMovement001", [&]() -> void* { ++calls; return &other; }},
        {"IEffects001", [&]() -> void* { ++calls; return &other; }},
        {"VClient011", [&]() -> void* { return &other; }}
    });
    const Registry empty(std::vector<Registration>{});
    // 1. Last registration wins, and status is set before callback.
    assert(server.create_interface("GameMovement001", &status) == &newer);
    assert(status == 0 && calls == 1);
    // 2. Registered null has success status, distinct from absence.
    status = -9;
    auto r = server.lookup("IEffects001", &status);
    assert(r.registered && r.object == nullptr && status == 0);
    // 3. Exact case and version; no callback on miss.
    assert(!server.lookup("gamemovement001", &status).registered);
    assert(status == 1);
    assert(!server.lookup("GameMovement002", &status).registered);
    assert(status == 1 && calls == 1);
    // 4. Optional status and empty registry.
    assert(client.create_interface("VClient011") == &other);
    assert(empty.create_interface("VClient011") == nullptr);
    // 5. Host-only defensive null input.
    assert(client.create_interface(nullptr, &status) == nullptr && status == 1);
    // 6. Ordered provider resolution and scope separation.
    const Router server_first({std::cref(server), std::cref(client)});
    const Router client_first({std::cref(client), std::cref(server)});
    auto routed = server_first.lookup("GameMovement001", &status);
    assert(routed.registered && routed.provider_index == 0 && routed.object == &newer);
    routed = client_first.lookup("GameMovement001", &status);
    assert(routed.registered && routed.provider_index == 0 && routed.object == &other);
    assert(calls == 3 && status == 0);
    // 7. Missing first provider, present second.
    routed = server_first.lookup("VClient011", &status);
    assert(routed.registered && routed.provider_index == 1 && routed.object == &other && status == 0);
    // 8. Registered null shadows later providers by explicit host policy.
    routed = server_first.lookup("IEffects001", &status);
    assert(routed.registered && routed.provider_index == 0 && routed.object == nullptr);
    assert(status == 0 && calls == 3);
    // 9. Missing in every provider, including empty chain.
    routed = server_first.lookup("VClient017", &status);
    assert(!routed.registered && !routed.object && routed.provider_index == no_provider && status == 1);
    const Router none({});
    assert(none.lookup("VClient011", &status).provider_index == no_provider && status == 1);
    // 10. Explicit aliases, never version substitution.
    const Registry engine({
        {"VEngineClient011", [&]() -> void* { return &other; }},
        {"VEngineClient012", [&]() -> void* { return &other; }}
    });
    assert(engine.create_interface("VEngineClient011") == engine.create_interface("VEngineClient012"));
    assert(engine.create_interface("VEngineClient014", &status) == nullptr && status == 1);
    // 11. Reject malformed host registrations.
    int rejected = 0;
    for (auto bad : std::vector<Registration>{
        {"", []() -> void* { return nullptr; }},
        {std::string("bad\0name", 8), []() -> void* { return nullptr; }},
        {"missing_factory", {}}
    }) {
        try {
            const Registry invalid({std::move(bad)});
            (void)invalid;
        } catch (const std::invalid_argument&) {
            ++rejected;
        }
    }
    assert(rejected == 3);
    // 12. End-to-end native value adapter through explicit registry.
    // These are NOT retail ABI objects. Native caller knows the returned type.
    sin_retail_rng::UniformStream stream, reference;
    stream.seed(42);
    reference.seed(42);
    sin_retail_rng::EngineRandom001 rng(stream);
    const Registry rng_provider({
        {"VEngineRandom001", [&]() -> void* { return &rng; }}
    });
    const Router rng_route({std::cref(empty), std::cref(rng_provider)});
    auto* a = static_cast<sin_retail_rng::EngineRandom001*>(
        rng_route.lookup("VEngineRandom001", &status).object);
    auto* b = static_cast<sin_retail_rng::EngineRandom001*>(
        rng_route.lookup("VEngineRandom001", &status).object);
    assert(a == &rng && b == &rng && status == 0);
    for (int i = 0; i < 1000; ++i) {
        a->set_seed(i);
        assert(a->random_int(-50, 50) == reference.random_int(-50, 50));
        assert(b->random_float(-1, 1) == reference.random_float(-1, 1));
    }
    std::cout << "12 scenario groups and 2000 shared RNG draw checks passed\n";
}
