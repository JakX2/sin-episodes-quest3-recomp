// Phase1821: actual native MSVC x86 synthetic original 2006 PE32
// server ConVar registration dispatcher[+0x20], developer getter
// VEngineCvar002[+0x0C], and linked-list sv_cheats required lookup.
//
// NO original DLL or engine code is executed; every 32-bit vptr is
// a genuine MSVC x86 object created in this EXE.
#include "sin_compat/original_server_cvar_register_phase1821.hpp"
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
namespace source=sin_compat::original_server_cvar_register_phase1821;
namespace prior=sin_compat::original_server_events_svcheats_phase1820;
namespace {
std::vector<std::string> events;
std::size_t registrations=0u;
std::size_t nameLookups=0u;
std::size_t developerCalls=0u;
std::uint32_t token=0x2006u;
bool developerPresent=true;
bool eventReturns=false;
}
struct FakeConvarNode final {
    virtual void Unsupported0() noexcept {}
    virtual void Unsupported1() noexcept {}
    virtual void Unsupported2() noexcept {}
    virtual void Unsupported3() noexcept {}
    virtual const char* GetName() noexcept {
        ++nameLookups;
        return text;
    }
    virtual void Unsupported5() noexcept {}
    virtual void Unsupported6() noexcept {}
    virtual void Unsupported7() noexcept {}
    virtual void Register() noexcept {
        ++registrations;
        events.emplace_back(std::string("register:")+text);
        if(mutateNext)next=nullptr; // verify original saved-next behavior
    }
    FakeConvarNode* next=nullptr; // native x86 object +4 (after vptr)
    const char* text=nullptr;
    bool mutateNext=false;
};
struct FakeCvarEngine final {
    virtual void Unsupported0() noexcept {}
    virtual void Unsupported1() noexcept {}
    virtual void Unsupported2() noexcept {}
    virtual void* GetDeveloper(const char* name) noexcept {
        ++developerCalls;
        events.emplace_back(std::string("developer:")+name);
        assert(std::strcmp(name,source::kDeveloperConVarName)==0);
        return developerPresent?static_cast<void*>(&token):nullptr;
    }
};
struct FakeEventManager final {
    virtual void Unsupported0() noexcept {}
    virtual bool LoadEvents(const char* path) noexcept {
        assert(path!=nullptr);
        events.emplace_back(std::string("event:")+path);
        return eventReturns;
    }
};
static_assert(sizeof(void*)==4u);
static_assert(sizeof(FakeConvarNode)==16u);
static_assert(sizeof(FakeCvarEngine)==4u);
static_assert(sizeof(FakeEventManager)==4u);

int main() {
    assert(!source::CanPublishRetailModules());
    static_assert(source::kOriginalRegisterAllBytes==36u);
    static_assert(source::kOriginalRegisterCallerBytes==35u);
    static_assert(source::kOriginalRegistrationAccessorGlobal==0x2257AC2Cu);
    static_assert(source::kOriginalNodeNextByteOffset==4u);
    static_assert(source::kOriginalRegisterVtableByteOffset==0x20u);
    static_assert(source::kOriginalCvarGetNamedByteOffset==0x0Cu);
    FakeConvarNode first{},second{},third{};
    first.text="sv_gravity";first.next=&second;
    second.text="SV_CHEATS";second.next=&third;
    third.text="cl_predict";third.next=nullptr;
    FakeCvarEngine cvar{};
    FakeEventManager eventManager{};

    // The full 36-byte original registration function captures
    // NEXT before virtual slot8; mutation of first.next during
    // first object's Register must not skip the following entries.
    first.mutateNext=true;
    events.clear();registrations=developerCalls=0u;
    auto reg=source::RunRegisterAndDeveloper(&first,&cvar);
    assert(reg.nodesVisited==3u && reg.registerVtableCallbacks==3u &&
           reg.savedNextBeforeCallback && !reg.hostCycleGuardTriggered);
    assert(reg.accessorGlobalOriginalVA==
           source::kOriginalRegistrationAccessorGlobal &&
           reg.sourceAccessorToken==source::kOriginalRegistrationAccessorValueVA);
    assert(reg.developerGlobalOriginalVA==source::kOriginalDeveloperGlobalVA);
    assert(reg.developerLookupCalled && reg.developerFound &&
           reg.developerPointerToken==prior::PointerToken(&token));
    assert(registrations==3u && developerCalls==1u);
    assert(first.next==nullptr);
    assert(events.size()==4u &&
           events[0u]=="register:sv_gravity" &&
           events[1u]=="register:SV_CHEATS" &&
           events[2u]=="register:cl_predict" &&
           events[3u]=="developer:developer");
    first.mutateNext=false;first.next=&second;

    // Original developer null is NOT an immediate abort, unlike
    // original required sv_cheats below.
    developerPresent=false;
    events.clear();
    reg=source::RunRegisterAndDeveloper(&first,&cvar);
    assert(reg.nodesVisited==3u && reg.registerVtableCallbacks==3u);
    assert(reg.developerLookupCalled && !reg.developerFound &&
           reg.developerPointerToken==0u);
    developerPresent=true;

    // Original helper stores registration accessor even if head
    // empty, then the wrapper still requests "developer".
    events.clear();developerCalls=0u;
    reg=source::RunRegisterAndDeveloper(nullptr,&cvar);
    assert(reg.nodesVisited==0u && reg.registerVtableCallbacks==0u &&
           reg.sourceAccessorToken==source::kOriginalRegistrationAccessorValueVA &&
           reg.developerLookupCalled && developerCalls==1u);

    // Registration helper HAS NO native cycle detector. Host
    // adds a protective guard; never misattribute to original.
    first.next=&first;
    events.clear();developerCalls=0u;
    reg=source::RunRegisterAndDeveloper(&first,&cvar);
    assert(reg.nodesVisited==1u &&
           reg.hostCycleGuardTriggered &&
           !reg.developerLookupCalled && developerCalls==0u);
    first.next=&second;

    // Original server Init selected-source order. The real game
    // runs many OTHER helpers between first/second event resources.
    // These are NOT executed by this synthetic proof.
    events.clear();registrations=nameLookups=developerCalls=0u;
    eventReturns=false;
    const auto full=source::RunSelectedStartup(
        &eventManager,&first,&cvar);
    assert(full.originalEventVirtualCalls==2u &&
           full.registration.registerVtableCallbacks==3u &&
           full.registration.developerFound &&
           full.requiredCheats.selected==&second &&
           !full.missingCheatsWouldAbortOriginalInit &&
           !full.fullOriginalInitImplemented);
    assert(events.size()==6u &&
           events[0u]=="event:resource/gameevents.res" &&
           events[1u]=="register:sv_gravity" &&
           events[2u]=="register:SV_CHEATS" &&
           events[3u]=="register:cl_predict" &&
           events[4u]=="developer:developer" &&
           events[5u]=="event:resource/ModEvents.res");
    assert(registrations==3u && nameLookups==2u && developerCalls==1u);
    // Source ignores immediate event loader false BOOL returns.
    assert(!eventReturns);

    // Missing sv_cheats aborts BEFORE second event resource,
    // even when optional developer lookup succeeded.
    second.text="sv_friction";
    events.clear();
    const auto fail=source::RunSelectedStartup(
        &eventManager,&first,&cvar);
    assert(fail.originalEventVirtualCalls==1u &&
           fail.registration.developerFound &&
           fail.missingCheatsWouldAbortOriginalInit &&
           fail.requiredCheats.selected==nullptr &&
           events.back()=="developer:developer");
    second.text="SV_CHEATS";

    // Optional developer absence does not prevent sv_cheats
    // required result or second event call.
    developerPresent=false;
    events.clear();
    const auto absentDev=source::RunSelectedStartup(
        &eventManager,&first,&cvar);
    assert(absentDev.originalEventVirtualCalls==2u &&
           !absentDev.registration.developerFound &&
           absentDev.registration.developerPointerToken==0u &&
           !absentDev.missingCheatsWouldAbortOriginalInit &&
           absentDev.requiredCheats.selected==&second);
    developerPresent=true;

    // Empty ConVar list always leaves sv_cheats unregistered.
    events.clear();
    const auto empty=source::RunSelectedStartup(
        &eventManager,nullptr,&cvar);
    assert(empty.originalEventVirtualCalls==1u &&
           empty.registration.developerLookupCalled &&
           empty.missingCheatsWouldAbortOriginalInit &&
           empty.requiredCheats.selected==nullptr);

    // Host-only refusal on absent synthetic engine provider.
    events.clear();
    const auto missingCvar=source::RunSelectedStartup(
        &eventManager,&first,nullptr);
    assert(missingCvar.originalEventVirtualCalls==1u &&
           !missingCvar.registration.developerLookupCalled &&
           !missingCvar.fullOriginalInitImplemented);

    std::puts("PASS Phase1821 complete source 36B ConVar registration dispatcher and 35B developer wrapper, saved-next-before-callback, native vtable+0x20/+0x0C, required sv_cheats and both event resources; retail OFF");
}
