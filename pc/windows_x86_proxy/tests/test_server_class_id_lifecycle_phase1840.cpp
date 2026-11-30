/* Phase1840 source-only synthetic ID-assignment lifecycle regression.
 * No 2006 retail DLL, real game process, original memory or pointer.
 * Class names are never copied into logs, only exact count/ID states.
 */
#include "../src/server_class_id_lifecycle_phase1840.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>

using sin_phase1840::Stage;
using sin_phase1840::Examine;
using sin_phase1839::Snapshot;

static std::unique_ptr<Snapshot> SyntheticSnapshot() {
    auto snapshot=std::make_unique<Snapshot>();
    snapshot->count=164u;
    snapshot->orderedNameHash=sin_phase1839::kSourceServerNameHash;
    snapshot->sourceManifestMatches=true;
    for(std::size_t i=0u;i<snapshot->count;++i)
        snapshot->rows[i].classId=-1;
    return snapshot;
}
int main() {
    auto s=SyntheticSnapshot();
    auto a=Examine(*s);
    assert(a.stage==Stage::NotYetSequentialOrUnknown);
    assert(a.count==164u && a.matchingIds==0u);
    assert(a.mismatchedIds==164u && a.negativeIds==164u);
    assert(a.sourceNamesMatch && !a.exactSequentialIds);

    // Before original engine's AssignClassIds, static constructors
    // can leave all IDs at default zero. Index0 matches by accident.
    for(std::size_t i=0u;i<s->count;++i)
        s->rows[i].classId=0;
    a=Examine(*s);
    assert(a.stage==Stage::NotYetSequentialOrUnknown);
    assert(a.matchingIds==1u && a.mismatchedIds==163u &&
           a.negativeIds==0u);

    // Mid-assignment reads must not falsely claim a finished game.
    for(std::size_t i=0u;i<92u;++i)
        s->rows[i].classId=static_cast<std::int32_t>(i);
    a=Examine(*s);
    assert(a.stage==Stage::NotYetSequentialOrUnknown);
    assert(a.matchingIds==92u && a.mismatchedIds==72u);

    // Exactly 0..163 means the class ID lifecycle has completed,
    // PROVIDED the source 164-entry name-order fingerprint matches.
    for(std::size_t i=0u;i<s->count;++i)
        s->rows[i].classId=static_cast<std::int32_t>(i);
    a=Examine(*s);
    assert(a.stage==Stage::SequentialAfterAssignment);
    assert(a.exactSequentialIds && a.sourceNamesMatch);
    assert(a.count==164u && a.matchingIds==164u &&
           a.mismatchedIds==0u && a.negativeIds==0u);

    s->rows[163].classId=164;
    a=Examine(*s);
    assert(a.stage==Stage::NotYetSequentialOrUnknown);
    assert(a.mismatchedIds==1u && a.matchingIds==163u);
    s->rows[163].classId=163;

    // A forged or mismatched list with 164 in-order class IDs
    // MUST NEVER be certified as the original game's class IDs.
    s->sourceManifestMatches=false;
    a=Examine(*s);
    assert(a.stage==Stage::CatalogMismatch);
    assert(!a.exactSequentialIds && a.matchingIds==164u);
    s->sourceManifestMatches=true;
    s->orderedNameHash^=1;
    a=Examine(*s);
    assert(a.stage==Stage::CatalogMismatch && !a.exactSequentialIds);
    s->orderedNameHash=sin_phase1839::kSourceServerNameHash;
    s->count=163u;
    a=Examine(*s);
    assert(a.stage==Stage::CatalogMismatch && !a.exactSequentialIds);
    s->count=0u;
    a=Examine(*s);
    assert(a.stage==Stage::NoSnapshot);

    std::puts("PASS Phase1840 original-free server class ID lifecycle: early zero and -1, partial assignment, exact 164 after engine assignment, mutated IDs, wrong order and wrong class count");
    return 0;
}
