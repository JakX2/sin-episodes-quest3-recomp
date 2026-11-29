#pragma once
// Phase1776: 2006 engine.dll source-shaped 8-byte RecvTable index-list model.
// This models observed growth (0x20087560), allocation (0x20087290),
// unlink (0x200874D0), append (0x20086930), and reset (0x20086E40).
// Never uses original x86 pointers, engine heaps or networking interfaces.
#include "sin_compat/original_engine_recvtable_registry_phase1774.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace sin_compat::original_engine_recvtable_allocator_phase1776 {
namespace previous=original_engine_recvtable_registry_phase1774;
inline constexpr std::uint16_t kInvalid=previous::kInvalid;
inline constexpr std::uint32_t kFixedCapacity=std::numeric_limits<std::uint32_t>::max();
inline constexpr std::size_t kMaxHostSlots=kInvalid; // index 0xFFFF is invalid

// This is an independently safe, host-owned model, not an instruction emulator.
// Previous source phases authenticate the underlying native pointer/field ABI.
class HostAllocatorList final {
public:
    explicit HostAllocatorList(std::uint32_t growthIncrement=0u,
                               std::size_t initialCapacity=0u)
        :growthIncrement_(growthIncrement),
         capacity_(initialCapacity<=kMaxHostSlots?initialCapacity:0u),
         valid_(initialCapacity<=kMaxHostSlots) {
        if(valid_)nodes_.reserve(capacity_);
    }
    HostAllocatorList(const HostAllocatorList&)=delete;
    HostAllocatorList& operator=(const HostAllocatorList&)=delete;

    bool TryAppend(std::uint32_t inertTableLabel,std::uint16_t& out) {
        if(!valid_ || inertTableLabel==0u || activeCount_>=kMaxHostSlots)
            return false;
        const bool reuse=freeHead_!=kInvalid;
        std::uint16_t index=kInvalid;
        if(reuse) {
            index=freeHead_;
            if(index>=nodes_.size() || state_[index]!=State::Free)return false;
            const auto next=nodes_[index].next;
            if(next!=kInvalid && (next>=nodes_.size() ||
               state_[next]!=State::Free))return false;
            freeHead_=next;
        } else {
            if(nodes_.size()>=kMaxHostSlots)return false;
            if(nodes_.size()==capacity_ && !TryGrowOne())return false;
            index=static_cast<std::uint16_t>(nodes_.size());
            nodes_.push_back({});
            state_.push_back(State::Detached);
        }
        // Original allocator(push 0) first self-links the acquired slot,
        // then the original append calls unlink (a no-op for self-linked).
        nodes_[index]={inertTableLabel,tail_,kInvalid};
        if(tail_==kInvalid)head_=index;
        else nodes_[tail_].next=index;
        tail_=index;
        state_[index]=State::Active;
        ++activeCount_;
        fromFreeList_=reuse;
        out=index;
        return true;
    }

    bool TryUnlink(std::uint16_t index) {
        if(!valid_ || index>=nodes_.size())return false;
        if(state_[index]!=State::Active)return true; // source self-linked no-op
        auto& current=nodes_[index];
        const auto prev=current.prev, next=current.next;
        if(prev==kInvalid)head_=next;
        else nodes_[prev].next=next;
        if(next==kInvalid)tail_=prev;
        else nodes_[next].prev=prev;
        current.prev=index;
        current.next=index;
        state_[index]=State::Detached; // NOT added to free chain
        --activeCount_;
        return true;
    }

    bool TryResetFreeChain() {
        if(!valid_)return false;
        // Source 0x20086E40 returns unchanged when high-water is zero.
        if(nodes_.empty())return true;
        for(std::size_t i=nodes_.size();i-->0u;) {
            nodes_[i].prev=static_cast<std::uint16_t>(i);
            nodes_[i].next=(i+1u<nodes_.size())?
                static_cast<std::uint16_t>(i+1u):kInvalid;
            state_[i]=State::Free;
            // Deliberately keep +0 table pointer bytes: source reset only
            // changes the 16-bit list linkage, not the payload.
        }
        freeHead_=0u;
        head_=tail_=kInvalid;
        activeCount_=0u;
        return true;
    }

    bool CheckLinks() const {
        if(!valid_ || nodes_.size()!=state_.size() ||
           nodes_.size()>capacity_ || capacity_>kMaxHostSlots ||
           activeCount_>nodes_.size())return false;
        std::vector<bool> visited(nodes_.size(),false);
        std::size_t active=0u;
        auto cursor=head_,pred=kInvalid;
        while(cursor!=kInvalid) {
            if(cursor>=nodes_.size() || visited[cursor] ||
               state_[cursor]!=State::Active || nodes_[cursor].prev!=pred)
                return false;
            visited[cursor]=true;
            pred=cursor;cursor=nodes_[cursor].next;
            ++active;
        }
        if(active!=activeCount_ ||
           (active==0u && (head_!=kInvalid || tail_!=kInvalid)) ||
           (active>0u && (pred!=tail_ || head_==kInvalid ||
                          nodes_[tail_].next!=kInvalid)))return false;
        cursor=freeHead_;
        while(cursor!=kInvalid) {
            if(cursor>=nodes_.size() || visited[cursor] ||
               state_[cursor]!=State::Free || nodes_[cursor].prev!=cursor)
                return false;
            visited[cursor]=true;
            cursor=nodes_[cursor].next;
        }
        for(std::size_t i=0u;i<nodes_.size();++i) {
            if(state_[i]==State::Detached &&
               (visited[i] || nodes_[i].prev!=i || nodes_[i].next!=i))
                return false;
            if(state_[i]!=State::Detached && !visited[i])return false;
        }
        return true;
    }

    std::vector<std::uint32_t> ActiveValues() const {
        if(!CheckLinks())return {};
        std::vector<std::uint32_t> values;
        values.reserve(activeCount_);
        for(auto index=head_;index!=kInvalid;index=nodes_[index].next)
            values.push_back(nodes_[index].tableValue);
        return values;
    }
    std::size_t Capacity() const noexcept {return capacity_;}
    std::size_t HighWater() const noexcept {return nodes_.size();}
    std::uint16_t Head() const noexcept {return head_;}
    std::uint16_t Tail() const noexcept {return tail_;}
    std::uint16_t FreeHead() const noexcept {return freeHead_;}
    std::uint16_t ActiveCount() const noexcept {return activeCount_;}
    bool LastAllocationReusedSlot() const noexcept {return fromFreeList_;}
    const previous::WireNode* At(std::uint16_t index) const noexcept {
        return index<nodes_.size()?&nodes_[index]:nullptr;
    }
private:
    enum class State:std::uint8_t {Detached,Active,Free};
    bool TryGrowOne() {
        // Original 105B grow function uses +0x08 == -1 as a no-growth
        // sentinel, zero for doubling, nonzero for additive increment.
        // Saturation, overflow refusal and allocation ownership are host
        // safety protections, not original 2006 release-mode checks.
        if(growthIncrement_==kFixedCapacity || capacity_>=kMaxHostSlots)
            return false;
        std::size_t next=capacity_;
        const std::size_t required=nodes_.size()+1u;
        while(next<required) {
            if(next==0u)next=4u;
            else if(growthIncrement_==0u) {
                if(next>kMaxHostSlots/2u)next=kMaxHostSlots;
                else next*=2u;
            } else {
                if(growthIncrement_>kMaxHostSlots-next)
                    next=kMaxHostSlots;
                else next+=growthIncrement_;
            }
            if(next>kMaxHostSlots || next<=capacity_)return false;
        }
        nodes_.reserve(next);
        state_.reserve(next);
        capacity_=next;
        return true;
    }
    std::vector<previous::WireNode> nodes_;
    std::vector<State> state_;
    std::uint32_t growthIncrement_=0u;
    std::size_t capacity_=0u;
    std::uint16_t head_=kInvalid,tail_=kInvalid,freeHead_=kInvalid;
    std::uint16_t activeCount_=0u;
    bool valid_=false,fromFreeList_=false;
};
inline constexpr bool CanPublishRetailAllocator() noexcept {return false;}
static_assert(sizeof(previous::WireNode)==8u);
static_assert(!CanPublishRetailAllocator());
} // namespace
