#pragma once
// Phase1774: original engine.dll 0x20086930 RecvTable registry TAIL insert.
// This models only the source-authenticated 8-byte slot topology and 16-bit
// indices. Allocation/reuse and the engine's actual RecvTable* ABI are OFF.
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>
namespace sin_compat::original_engine_recvtable_registry_phase1774 {
inline constexpr std::uint16_t kInvalid=0xFFFFu;
struct WireNode final {
    std::uint32_t tableValue=0u; // source slot +0, inert host label
    std::uint16_t prev=kInvalid;  // source slot +4
    std::uint16_t next=kInvalid;  // source slot +6
};
static_assert(sizeof(WireNode)==8u);
static_assert(offsetof(WireNode,tableValue)==0u);
static_assert(offsetof(WireNode,prev)==4u);
static_assert(offsetof(WireNode,next)==6u);
class HostAppendList final {
public:
    bool TryAppend(std::uint32_t inertTableValue,std::uint16_t& indexOut) {
        // Unlike the original source, the test host rejects null and does
        // not let an allocation/reuse helper supply an ambiguous 0xFFFF ID.
        if(inertTableValue==0u || nodes_.size()>=kInvalid)return false;
        const auto index=static_cast<std::uint16_t>(nodes_.size());
        nodes_.push_back({inertTableValue,tail_,kInvalid});
        if(tail_==kInvalid)head_=index;
        else nodes_[tail_].next=index;
        tail_=index;
        ++count_;
        indexOut=index;
        return true;
    }
    bool CheckLinks() const noexcept {
        if(count_!=nodes_.size())return false;
        if(nodes_.empty())return head_==kInvalid && tail_==kInvalid;
        if(head_==kInvalid || tail_==kInvalid)return false;
        auto cursor=head_;auto previous=kInvalid;
        std::size_t visited=0;
        while(cursor!=kInvalid) {
            if(cursor>=nodes_.size() || visited>=nodes_.size())return false;
            const auto& node=nodes_[cursor];
            if(node.prev!=previous)return false;
            previous=cursor;
            cursor=node.next;
            ++visited;
        }
        return visited==nodes_.size() && previous==tail_ &&
               nodes_[head_].prev==kInvalid && nodes_[tail_].next==kInvalid;
    }
    std::vector<std::uint32_t> ValuesInSourceInsertionOrder() const {
        if(!CheckLinks())return {};
        std::vector<std::uint32_t> out;
        out.reserve(nodes_.size());
        for(auto index=head_;index!=kInvalid;index=nodes_[index].next)
            out.push_back(nodes_[index].tableValue);
        return out;
    }
    const WireNode* At(std::uint16_t index) const noexcept {
        return index<nodes_.size()?&nodes_[index]:nullptr;
    }
    std::uint16_t Head() const noexcept {return head_;}
    std::uint16_t Tail() const noexcept {return tail_;}
    std::uint16_t Count() const noexcept {return count_;}
    std::size_t Size() const noexcept {return nodes_.size();}
private:
    // Host uses monotonic safe slots. Original source may use free-list
    // allocation through 0x20087290 and unlink 0x200874D0; both omitted.
    std::vector<WireNode> nodes_;
    std::uint16_t head_=kInvalid;
    std::uint16_t tail_=kInvalid;
    std::uint16_t count_=0u;
};
inline constexpr bool CanPublishRetailRecvRegistry() noexcept {return false;}
static_assert(!CanPublishRetailRecvRegistry());
}
