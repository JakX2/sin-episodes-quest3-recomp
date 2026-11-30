#pragma once
/*
 * Phase1840: pure independent, read-only original ServerClass ID
 * lifecycle verdict. The original engine CGameServer::AssignClassIds
 * assigns 0..N-1 only AFTER it first calls GetAllServerClasses().
 * Thus Phase1839's first-call snapshot can legitimately see
 * nonsequential PRE-assignment IDs.
 *
 * This code NEVER alters original ServerClass objects, pointers,
 * networking tables, game state, or threads. It only compares an
 * already copied metadata snapshot against expected IDs/order.
 */
#include "class_registry_snapshot_phase1839.hpp"
#include <cstddef>
#include <cstdint>

namespace sin_phase1840 {

enum class Stage : std::uint32_t {
    NoSnapshot = 0u,
    CatalogMismatch = 1u,
    NotYetSequentialOrUnknown = 2u,
    SequentialAfterAssignment = 3u
};

struct Assessment final {
    Stage stage;
    std::size_t count;
    std::size_t matchingIds;
    std::size_t mismatchedIds;
    std::size_t negativeIds;
    bool sourceNamesMatch;
    bool exactSequentialIds;
};

inline Assessment Examine(const sin_phase1839::Snapshot &snapshot) noexcept {
    Assessment a{};
    a.stage=Stage::NoSnapshot;
    a.count=snapshot.count;
    if(snapshot.count==0u || snapshot.count>sin_phase1839::kMaxServerClasses)
        return a;
    a.sourceNamesMatch=snapshot.sourceManifestMatches &&
        snapshot.count==sin_phase1839::kSourceServerCount &&
        snapshot.orderedNameHash==sin_phase1839::kSourceServerNameHash;
    for(std::size_t i=0u;i<snapshot.count;++i) {
        const auto id=snapshot.rows[i].classId;
        if(id==static_cast<std::int32_t>(i))
            ++a.matchingIds;
        else
            ++a.mismatchedIds;
        if(id<0)
            ++a.negativeIds;
    }
    a.exactSequentialIds=a.sourceNamesMatch && a.mismatchedIds==0u;
    a.stage=!a.sourceNamesMatch?Stage::CatalogMismatch:
        (a.exactSequentialIds?Stage::SequentialAfterAssignment:
                             Stage::NotYetSequentialOrUnknown);
    return a;
}
} // namespace sin_phase1840
