#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>

namespace sin_native_events {

// Observed 0x20090c90 creation gate, before allocation. The host supplies
// descriptor existence and live listener count; unknown names are not forced.
constexpr bool may_create(bool nonempty_name, bool descriptor_exists,
                          std::int32_t listener_count, bool force) noexcept {
    return nonempty_name && descriptor_exists && (listener_count != 0 || force);
}

// 0x20090ea0: BL selects client dispatch; the other byte is the
// server no-broadcast argument. Numeric kinds retained until named.
enum class Payload { none, event, key_values };
constexpr Payload dispatch_payload(int kind, bool client_dispatch,
                                   bool no_broadcast) noexcept {
    if ((kind == 0 || kind == 3) && client_dispatch) return Payload::none;
    if ((kind == 1 || kind == 4) && !client_dispatch) return Payload::none;
    if (kind == 2 && (no_broadcast || client_dispatch)) return Payload::none;
    return kind == 3 || kind == 4 ? Payload::key_values : Payload::event;
}

// Native host contract, not retail binary interfaces. The host owns the
// event until creation, then receives ownership on fire. No assumed layout.
struct Event {
    virtual ~Event() = default;
    virtual void set_int(std::string_view key, std::int32_t value) = 0;
    virtual void set_float(std::string_view key, float value) = 0;
    virtual void set_string(std::string_view key, std::string_view value) = 0;
};

struct Owner {
    virtual ~Owner() = default;
    virtual std::int32_t id() = 0;
};

struct Host {
    virtual ~Host() = default;
    virtual std::unique_ptr<Event> create(std::string_view name, bool force) = 0;
    // Borrow the resolved owner until the next ID read; null means absent.
    virtual Owner* find_owner() = 0;
    virtual void fire(std::unique_ptr<Event> event, bool no_broadcast) = 0;
};

// Value-level model of original server 0x222b64d0, including call order.
// Caller supplies valid string and coordinates, with native value semantics.
// Does not model an engine event schema, allocation, or network transport.
inline void emit_dynamic_difficulty(Host& host, std::int32_t descriptor,
                                    std::string_view name, float value,
                                    std::int32_t decision,
                                    const std::array<float, 3>& position) {
    auto event = host.create("dynamic_difficulty", false);
    if (!event) return;
    auto* owner = host.find_owner();
    event->set_int("descriptor", descriptor);
    event->set_int("owner", owner ? owner->id() : -1);
    event->set_int("subject", -1);
    event->set_string("name", name);
    event->set_int("decision", decision);
    event->set_float("value", value);
    event->set_float("x", position[0]);
    event->set_float("y", position[1]);
    event->set_float("z", position[2]);
    host.fire(std::move(event), false);
}

} // namespace sin_native_events
