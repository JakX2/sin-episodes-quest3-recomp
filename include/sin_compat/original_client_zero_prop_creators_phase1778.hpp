#pragma once
// Phase1778: two ORIGINAL 2006 PE32 client.dll zero-RecvProp creator shapes.
// Host-owned abstract 32-bit addresses are non-executable labels.
// NOT a Source engine allocator, class factory, CreateInterface or gameplay.
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

namespace sin_compat::original_client_zero_prop_creators_phase1778 {
inline constexpr std::size_t kTempAllocationBytes=0x10u;
inline constexpr std::size_t kGameRulesAllocationBytes=0x480u;
inline constexpr std::uint32_t kTempSourceCreatorVA=0x24053DC0u;
inline constexpr std::uint32_t kGameRulesSourceCreatorVA=0x2413CFD0u;
inline constexpr std::uint32_t kTempSourceListGlobalVA=0x24323108u;
inline constexpr std::uint32_t kTempSecondaryListGlobalVA=0x2432310Cu;
inline constexpr std::uint32_t kTempSourceVirtualMethodVA=0x24053B20u;
inline constexpr std::uint32_t kRulesSourceVirtualMethodVA=0x240C8FE0u;
inline constexpr std::uint32_t kGameRulesSourceSingletonVA=0x24361FB0u;
inline constexpr std::uint32_t kTempSourceVCallByteOffset=0x30u;
inline constexpr std::uint32_t kRulesSourceVCallByteOffset=0x94u;
inline constexpr std::uint32_t kTempSourceReturnSubobjectOffset=4u;
inline constexpr std::uint32_t kRulesSourceReturnSubobjectOffset=8u;
inline constexpr std::uint32_t kTempVtblA=0x24276394u;
inline constexpr std::uint32_t kTempVtblB=0x24276338u;
inline constexpr std::uint32_t kRulesVtbl0=0x2429A9F4u;
inline constexpr std::uint32_t kRulesVtbl4=0x2429A98Cu;
inline constexpr std::uint32_t kRulesVtbl8=0x2429A958u;
inline constexpr std::uint32_t kRulesVtblC=0x2429A940u;
struct TempEntityWords final {
    std::uint32_t vtable0=0u;
    std::uint32_t vtable4=0u;
    std::uint32_t previous=0u;
    std::uint32_t trailing=0u;
};
static_assert(sizeof(TempEntityWords)==kTempAllocationBytes);
static_assert(offsetof(TempEntityWords,previous)==8u);
struct GameRulesWords final {
    // The actual CBaseEntity base constructor performs many writes.
    // Only the four vtable words below are source-authenticated here.
    std::array<std::uint32_t,kGameRulesAllocationBytes/4u> words{};
};
static_assert(sizeof(GameRulesWords)==kGameRulesAllocationBytes);
enum class Stage :std::uint8_t {
    Allocate, BuildBase, WriteSourceVTables, PublishOwner, DispatchVirtual, ReturnSubobject
};
struct TraceEvent final {
    Stage stage=Stage::Allocate;
    std::uint32_t rawObjectToken=0u;
    std::uint32_t returnedToken=0u;
    std::uint32_t callByteOffset=0u;
    std::uint32_t opaqueFirst=0u;
    std::uint32_t opaqueSecond=0u;
};
class HostCreatorModel final {
public:
    using Observer=std::function<void(const TraceEvent&)>;
    struct TempEntry {TempEntityWords words;std::uint32_t token=0u;};
    struct RulesEntry {GameRulesWords words;std::uint32_t token=0u;};
    bool TryCreateTemp(bool allocationSucceeds,
                       std::uint32_t opaqueFirst,std::uint32_t opaqueSecond,
                       std::uint32_t& result, const Observer& observer={}) {
        if(!allocationSucceeds || temp_.size()>=0x7FFEu)return false;
        const auto token=0x50000000u+
            static_cast<std::uint32_t>(temp_.size()*kTempAllocationBytes);
        temp_.push_back({});
        temp_.back().token=token;
        auto& words=temp_.back().words;
        Emit(observer,Stage::Allocate,token,0u,0u,opaqueFirst,opaqueSecond);
        words.vtable0=kTempVtblA;
        words.vtable4=kTempVtblB;
        words.previous=tempHead_;
        words.trailing=0u;
        Emit(observer,Stage::WriteSourceVTables,token,0u,0u,
             opaqueFirst,opaqueSecond);
        tempHead_=token;
        Emit(observer,Stage::PublishOwner,token,0u,0u,
             opaqueFirst,opaqueSecond);
        // Original source dispatches through the base vtable +0x30 and
        // does not use this virtual method's return value.
        Emit(observer,Stage::DispatchVirtual,token,0u,kTempSourceVCallByteOffset,
             opaqueFirst,opaqueSecond);
        // Phase1779: authenticated COMPLETE 19-byte vtable+0x30 body:
        // it writes former secondary head to object+0x0C, makes this
        // object the new secondary head, and returns AL=1 / RET 8.
        // This is a second, separate Source list from the initial +8
        // predecessor chain. It does NOT free or recycle either list.
        words.trailing=tempSecondaryHead_;
        tempSecondaryHead_=token;
        result=token+kTempSourceReturnSubobjectOffset;
        Emit(observer,Stage::ReturnSubobject,token,result,0u,
             opaqueFirst,opaqueSecond);
        return true;
    }
    bool TryCreateGameRules(bool allocationSucceeds,
                            std::uint32_t opaqueFirst,std::uint32_t opaqueSecond,
                            std::uint32_t& result,const Observer& observer={}) {
        if(!allocationSucceeds || rules_.size()>=0x7FFEu)return false;
        const auto token=0x60000000u+
            static_cast<std::uint32_t>(rules_.size()*kGameRulesAllocationBytes);
        rules_.push_back({});
        rules_.back().token=token;
        auto& words=rules_.back().words.words;
        Emit(observer,Stage::Allocate,token,0u,0u,opaqueFirst,opaqueSecond);
        // Source CBaseEntity constructor is a separate real call whose
        // full implementation is not emulated. We only log its sequence.
        Emit(observer,Stage::BuildBase,token,0u,0u,opaqueFirst,opaqueSecond);
        words[0]=kRulesVtbl0;
        words[1]=kRulesVtbl4;
        words[2]=kRulesVtbl8;
        words[3]=kRulesVtblC;
        Emit(observer,Stage::WriteSourceVTables,token,0u,0u,
             opaqueFirst,opaqueSecond);
        rulesSingleton_=token;
        Emit(observer,Stage::PublishOwner,token,0u,0u,
             opaqueFirst,opaqueSecond);
        // Original source calls +0x94 on object vtable after publish.
        Emit(observer,Stage::DispatchVirtual,token,0u,kRulesSourceVCallByteOffset,
             opaqueFirst,opaqueSecond);
        // Phase1779: complete original 75-byte method performs several
        // UNPORTed engine calls before this final observable write.
        // The source stores the FIRST stack argument at object+0x50.
        // Do not mistake this field for successful service execution.
        words[0x50u/4u]=opaqueFirst;
        result=token+kRulesSourceReturnSubobjectOffset;
        Emit(observer,Stage::ReturnSubobject,token,result,0u,
             opaqueFirst,opaqueSecond);
        return true;
    }
    const TempEntry* TempAt(std::size_t i) const noexcept {
        return i<temp_.size()?&temp_[i]:nullptr;
    }
    const RulesEntry* RulesAt(std::size_t i) const noexcept {
        return i<rules_.size()?&rules_[i]:nullptr;
    }
    std::uint32_t TempHead() const noexcept {return tempHead_;}
    std::uint32_t TempSecondaryHead() const noexcept {
        return tempSecondaryHead_;
    }
    std::uint32_t RulesSingleton() const noexcept {return rulesSingleton_;}
    std::size_t TempCount() const noexcept {return temp_.size();}
    std::size_t RulesCount() const noexcept {return rules_.size();}
private:
    static void Emit(const Observer& o,Stage s,std::uint32_t token,
                     std::uint32_t returned,std::uint32_t method,
                     std::uint32_t first,std::uint32_t second) {
        if(o)o({s,token,returned,method,first,second});
    }
    std::vector<TempEntry> temp_;
    std::vector<RulesEntry> rules_;
    std::uint32_t tempHead_=0u;
    std::uint32_t tempSecondaryHead_=0u;
    std::uint32_t rulesSingleton_=0u;
};
inline constexpr bool CanPublishRetailCreator() noexcept {return false;}
static_assert(!CanPublishRetailCreator());
}
