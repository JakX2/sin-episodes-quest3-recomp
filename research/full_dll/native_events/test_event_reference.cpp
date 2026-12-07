#include "event_reference.hpp"
#include <cassert>
#include <iostream>
#include <string>
#include <variant>
#include <vector>

using namespace sin_native_events;
using Value = std::variant<std::int32_t, float, std::string>;
using Field = std::pair<std::string, Value>;

struct RecordingEvent : Event {
    explicit RecordingEvent(std::vector<Field>& output) : output(output) {}
    void set_int(std::string_view k, std::int32_t v) override {
        output.emplace_back(std::string(k), v);
    }
    void set_float(std::string_view k, float v) override {
        output.emplace_back(std::string(k), v);
    }
    void set_string(std::string_view k, std::string_view v) override {
        output.emplace_back(std::string(k), std::string(v));
    }
    std::vector<Field>& output;
};

struct RecordingHost : Host, Owner {
    bool allow = true;
    std::int32_t owner = 42;
    int creates = 0, resolves = 0, reads = 0, fires = 0;
    std::vector<Field> fields;
    std::unique_ptr<Event> create(std::string_view name, bool force) override {
        assert(name == "dynamic_difficulty" && !force);
        ++creates;
        if (!allow) return {};
        return std::make_unique<RecordingEvent>(fields);
    }
    Owner* find_owner() override {
        assert(creates == 1 && fields.empty());
        ++resolves;
        return owner == -1 ? nullptr : this;
    }
    std::int32_t id() override {
        assert(fields.size() == 1 && fields.front().first == "descriptor");
        ++reads;
        return owner;
    }
    void fire(std::unique_ptr<Event> e, bool no_broadcast) override {
        assert(e && !no_broadcast && resolves == 1 && fields.size() == 9);
        ++fires;
    }
};

int main() {
    // All boolean combinations with zero, positive and negative raw counts.
    for (bool name : {false,true})
        for (bool descriptor : {false,true})
            for (int count : {-1,0,1})
                for (bool force : {false,true}) {
                    bool expected = name && descriptor;
                    if (count == 0 && !force) expected = false;
                    assert(may_create(name,descriptor,count,force) == expected);
                }
    // Independent table from original dispatch branch paths:
    // columns server normal, server no-broadcast, client normal, client no-broadcast.
    using P = Payload;
    constexpr P n=P::none, e=P::event, k=P::key_values;
    constexpr P matrix[5][4] = {
        {e,e,n,n}, {n,n,e,e}, {e,n,n,n}, {k,k,n,n}, {n,n,k,k}
    };
    for (int kind=0;kind<5;++kind)
        for (int mode=0;mode<4;++mode)
            assert(dispatch_payload(kind,mode>=2,(mode&1)!=0)==matrix[kind][mode]);
    assert(dispatch_payload(99,false,false)==e);
    assert(dispatch_payload(-1,true,true)==e);
    RecordingHost missing;
    missing.allow=false;
    emit_dynamic_difficulty(missing,7,"test",0.5f,3,{1.f,-2.f,3.f});
    assert(missing.creates==1 && missing.resolves==0 && missing.reads==0 && missing.fires==0 && missing.fields.empty());
    for (int owner : {42,-1}) {
        RecordingHost host;
        host.owner=owner;
        emit_dynamic_difficulty(host,7,"test",0.5f,3,{1.f,-2.f,3.f});
        const std::vector<Field> expected{
            {"descriptor",std::int32_t(7)},{"owner",std::int32_t(owner)},
            {"subject",std::int32_t(-1)},{"name",std::string("test")},
            {"decision",std::int32_t(3)},{"value",0.5f},
            {"x",1.f},{"y",-2.f},{"z",3.f}
        };
        assert(host.creates==1 && host.resolves==1 && host.fires==1);
        assert(host.reads == (owner == -1 ? 0 : 1));
        assert(host.fields==expected);
    }
    std::cout << "24 creation gates, 22 dispatch cases, 3 producer scenarios passed\n";
}
