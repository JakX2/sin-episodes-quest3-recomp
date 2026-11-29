#pragma once
// Phase1775: source-shaped guardrail for original engine 0x200874D0
// index-based unlink. Free-slot allocator / reuse / retail ABI excluded.
#include "sin_compat/original_engine_recvtable_registry_phase1774.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>
namespace sin_compat::original_engine_recvtable_unlink_phase1775 {
namespace previous=original_engine_recvtable_registry_phase1774;
class HostUnlinkModel final {
public:
    bool InitializeFrom(const previous::HostAppendList& source) {
        if(initialized_ || !source.CheckLinks() || source.Size()>=previous::kInvalid)
            return false;
        slots_.reserve(source.Size());
        for(std::size_t i=0u;i<source.Size();++i) {
            const auto* node=source.At(static_cast<std::uint16_t>(i));
            if(!node)return false;
            slots_.push_back(*node);
        }
        active_.assign(slots_.size(),1u);
        head_=source.Head();tail_=source.Tail();activeCount_=source.Count();
        initialized_=true;
        return CheckLinks();
    }
    bool TryUnlink(std::uint16_t index) {
        if(!CheckLinks() || index>=slots_.size())return false;
        // Source: slot+4 == its own index means the node has already
        // been removed; the original function immediately returns.
        if(!active_[index])return true;
        auto& current=slots_[index];
        const auto predecessor=current.prev;
        const auto successor=current.next;
        if(predecessor==previous::kInvalid)head_=successor;
        else slots_[predecessor].next=successor;
        if(successor==previous::kInvalid)tail_=predecessor;
        else slots_[successor].prev=predecessor;
        current.prev=index; current.next=index;
        active_[index]=0u;
        --activeCount_;
        return CheckLinks();
    }
    bool CheckLinks() const noexcept {
        if(!initialized_ || active_.size()!=slots_.size())return false;
        if(activeCount_==0u) {
            if(head_!=previous::kInvalid || tail_!=previous::kInvalid)return false;
        } else if(head_==previous::kInvalid || tail_==previous::kInvalid)return false;
        std::vector<std::uint8_t> seen(slots_.size(),0u);
        auto cursor=head_;auto predecessor=previous::kInvalid;
        std::size_t found=0u;
        while(cursor!=previous::kInvalid) {
            if(cursor>=slots_.size() || !active_[cursor] || seen[cursor] ||
               found>=slots_.size())return false;
            const auto& node=slots_[cursor];
            if(node.prev!=predecessor)return false;
            seen[cursor]=1u; predecessor=cursor; cursor=node.next;
            ++found;
        }
        if(found!=activeCount_ || (found && predecessor!=tail_))return false;
        for(std::size_t i=0u;i<slots_.size();++i) {
            if(active_[i]) {if(!seen[i])return false;}
            else if(slots_[i].prev!=i || slots_[i].next!=i)return false;
        }
        return true;
    }
    std::vector<std::uint32_t> ActiveValues() const {
        if(!CheckLinks())return {};
        std::vector<std::uint32_t> values;
        values.reserve(activeCount_);
        for(auto index=head_;index!=previous::kInvalid;index=slots_[index].next)
            values.push_back(slots_[index].tableValue);
        return values;
    }
    const previous::WireNode* At(std::uint16_t index) const noexcept {
        return index<slots_.size()?&slots_[index]:nullptr;
    }
    std::uint16_t Head() const noexcept {return head_;}
    std::uint16_t Tail() const noexcept {return tail_;}
    std::uint16_t ActiveCount() const noexcept {return activeCount_;}
private:
    std::vector<previous::WireNode> slots_;
    std::vector<std::uint8_t> active_;
    std::uint16_t head_=previous::kInvalid, tail_=previous::kInvalid;
    std::uint16_t activeCount_=0u;
    bool initialized_=false;
};
inline constexpr bool CanEnableRetailAllocatorAndUnlink() noexcept {return false;}
static_assert(!CanEnableRetailAllocatorAndUnlink());
}
