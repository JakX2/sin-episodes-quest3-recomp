#pragma once

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sin_native_interfaces {

constexpr int interface_ok = 0;
constexpr int interface_failed = 1;

// The callable returns a borrowed native object, or a newly allocated object
// according to its own contract. This layer never assumes object ownership,
// a retail vtable, a calling convention, or an object memory layout.
using Factory = std::function<void*()>;
struct Registration {
    std::string name;
    Factory factory;
};
struct Lookup {
    bool registered;
    void* object;
};

// Construct once, then use read-only. Entries are in registration order.
// The retail linked-list constructor prepends each new registration.
class Registry {
public:
    explicit Registry(std::vector<Registration> registrations)
        : entries_(std::move(registrations)) {
        for (const auto& entry : entries_) {
            if (entry.name.empty() || entry.name.find('\0') != std::string::npos
                || !entry.factory) {
                throw std::invalid_argument("invalid native interface registration");
            }
        }
    }

    Lookup lookup(std::string_view name, int* status = nullptr) const {
        for (auto it = entries_.rbegin(); it != entries_.rend(); ++it) {
            if (it->name == name) {
                // In the retail function the status write precedes the call.
                if (status) *status = interface_ok;
                return {true, it->factory()};
            }
        }
        if (status) *status = interface_failed;
        return {false, nullptr};
    }

    void* create_interface(const char* name, int* status = nullptr) const {
        // Null name rejection is a new defensive host policy, not a claim
        // about retail strcmp behavior for an invalid pointer.
        if (!name) {
            if (status) *status = interface_failed;
            return nullptr;
        }
        return lookup(name, status).object;
    }

private:
    const std::vector<Registration> entries_;
};

struct RouteResult {
    bool registered;
    void* object;
    std::size_t provider_index;
};

inline constexpr std::size_t no_provider = static_cast<std::size_t>(-1);

// Explicit native host policy, NOT reconstructed retail factory-chain order.
// Borrowed registries must outlive the router. A registered-but-null result
// stops resolution; silently trying a different ABI would hide an error.
class Router {
public:
    explicit Router(std::initializer_list<std::reference_wrapper<const Registry>> providers)
        : providers_(providers) {}

    RouteResult lookup(std::string_view name, int* status = nullptr) const {
        for (std::size_t i = 0; i < providers_.size(); ++i) {
            const auto result = providers_[i].get().lookup(name, status);
            if (result.registered) return {true, result.object, i};
        }
        if (status) *status = interface_failed;
        return {false, nullptr, no_provider};
    }

private:
    const std::vector<std::reference_wrapper<const Registry>> providers_;
};

} // namespace sin_native_interfaces
