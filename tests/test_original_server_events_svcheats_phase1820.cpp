// Phase1820: real native MSVC x86 synthetic GAMEEVENTSMANAGER002
// virtual+0x04 and original 54-byte source registry traversal
// using actual CONVAR name method virtual+0x10, and linked-list +4.
//
// ALL provider objects are created in this EXE. Original game
// server.dll and proprietary engine code are NEVER loaded.
#include "sin_compat/original_server_events_svcheats_phase1820.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace source=sin_compat::original_server_events_svcheats_phase1820;
namespace {
std::vector<std::string> events;
std::size_t nodeNameCalls=0u;
bool eventResult=false;
}
struct FakeEventManager final {
    virtual void UnsupportedSlot0() noexcept {}
    virtual bool LoadEvents(const char* path) noexcept {
        assert(path!=nullptr);
        events.emplace_back(path);
        return eventResult; // original Init does NOT check either return
    }
};
struct FakeConvarNode final {
    virtual void UnsupportedSlot0() noexcept {}
    virtual void UnsupportedSlot1() noexcept {}
    virtual void UnsupportedSlot2() noexcept {}
    virtual void UnsupportedSlot3() noexcept {}
    virtual const char* GetName() noexcept {
        ++nodeNameCalls;
        return text;
    }
    FakeConvarNode* next=nullptr; // expected native x86 byte offset +4
    const char* text=nullptr;
};
static_assert(sizeof(void*)==4u);
static_assert(sizeof(FakeEventManager)==4u);
static_assert(sizeof(FakeConvarNode)==12u);

int main() {
    assert(!source::CanPublishRetailModules());
    static_assert(source::kOriginalLookupFunctionBytes==54u);
    static_assert(source::kOriginalNodeNextByteOffset==4u);
    static_assert(source::kOriginalNodeNameVirtualByteOffset==0x10u);
    static_assert(source::kOriginalEventLoadVirtualByteOffset==4u);

    FakeConvarNode n1{},n2{},n3{};
    n1.text="sv_gravity";
    n2.text="SV_CHEATS";
    n3.text="cl_predict";
    n1.next=&n2;n2.next=&n3;n3.next=nullptr;
    auto* const secondViaNativeOffset=*reinterpret_cast<
        FakeConvarNode**>(reinterpret_cast<unsigned char*>(&n1)+4u);
    assert(secondViaNativeOffset==&n2);
    FakeEventManager eventManager{};

    // Original required sv_cheats lookup traverses first node's
    // native vtable+0x10, source compare, then node+4, and stops
    // on a case-insensitive hit. The result is NODE, not its name.
    nodeNameCalls=0u;
    auto found=source::FindSyntheticNamedNode(&n1,"sv_cheats");
    assert(found.selected==&n2 && found.selectedToken==
           source::PointerToken(&n2));
    assert(found.entriesVisited==2u && found.nameVirtualCalls==2u);
    assert(nodeNameCalls==2u && !found.stoppedByCycleGuard);
    assert(!found.nullHead);
    found=source::FindSyntheticNamedNode(&n1,"SV_CHEATS");
    assert(found.selected==&n2 && found.entriesVisited==2u);
    found=source::FindSyntheticNamedNode(&n1,"sV_ChEaTs");
    assert(found.selected==&n2);
    found=source::FindSyntheticNamedNode(&n1,"cl_predict");
    assert(found.selected==&n3 && found.entriesVisited==3u);
    found=source::FindSyntheticNamedNode(&n1,"not_registered");
    assert(found.selected==nullptr && found.entriesVisited==3u);
    found=source::FindSyntheticNamedNode(nullptr,"sv_cheats");
    assert(found.selected==nullptr && found.nullHead &&
           found.entriesVisited==0u);
    found=source::FindSyntheticNamedNode(&n1,nullptr);
    assert(found.selected==nullptr && found.entriesVisited==0u);
    // Host-only cycle detection is a safety improvement. Original
    // x86 54B function has NO cycle guard.
    n1.next=&n1;
    found=source::FindSyntheticNamedNode(&n1,"sv_cheats");
    assert(found.selected==nullptr && found.stoppedByCycleGuard &&
           found.entriesVisited==1u);
    n1.next=&n2;

    // Exact two event resources are virtual+0x04 calls, separated
    // by several ORIGINAL unimplemented subsystem operations.
    // The test only checks source-selected first/second calls.
    events.clear();nodeNameCalls=0u;eventResult=false;
    const auto selected=source::RunSelectedStartupProof(&eventManager,&n1);
    assert(selected.eventProviderValid &&
           selected.eventCalls==2u &&
           selected.cheatsRequiredLookupAttempted &&
           selected.cheatsPresent &&
           !selected.originalInitWouldFailAtCheats &&
           selected.sourceCheatsGlobalToken==
                source::PointerToken(&n2) &&
           selected.totalNamesVisited==2u &&
           !selected.fullOriginalInitImplemented);
    assert(nodeNameCalls==2u);
    assert(events.size()==2u &&
           events[0u]==source::kEngineEventResource &&
           events[1u]==source::kModEventResource);
    // Both native game-event loads returned false, which is not an
    // immediate retail Init failure at either original site.
    assert(!eventResult);

    // Empty ConVar head is required-failure for original sv_cheats;
    // no second resource load may be claimed when this fails.
    events.clear();
    const auto missing=source::RunSelectedStartupProof(
        &eventManager,nullptr);
    assert(missing.eventCalls==1u &&
           missing.cheatsRequiredLookupAttempted &&
           missing.originalInitWouldFailAtCheats &&
           !missing.cheatsPresent &&
           missing.sourceCheatsGlobalToken==0u);
    assert(events.size()==1u &&
           events[0u]==source::kEngineEventResource);

    // A nonempty registry missing sv_cheats also fails, even
    // though its other convars are valid. No fake sv_cheats value.
    n2.text="sv_friction";
    events.clear();
    const auto absent=source::RunSelectedStartupProof(
        &eventManager,&n1);
    assert(absent.eventCalls==1u &&
           absent.totalNamesVisited==3u &&
           absent.originalInitWouldFailAtCheats &&
           absent.sourceCheatsGlobalToken==0u);
    n2.text="SV_CHEATS";

    // Null event manager is a host-only safe refusal. No original
    // vtable method is invoked on a missing synthetic provider.
    events.clear();
    const auto noEvents=source::RunSelectedStartupProof(nullptr,&n1);
    assert(!noEvents.eventProviderValid &&
           noEvents.eventCalls==0u &&
           !noEvents.cheatsRequiredLookupAttempted &&
           events.empty());

    std::puts("PASS Phase1820 original 54B source sv_cheats linked-list match, native x86 Name+0x10 and gameevent+0x04, both resource paths, case folds, cycles, and required Init abort; original engine OFF");
}
