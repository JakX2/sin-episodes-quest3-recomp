#include "difficulty_reference.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace sin_native_difficulty;
int main() {
    // Independent table for expected/proposed levels 0..4.
    constexpr int table[5][5] = {
        {2,2,2,3,4}, {0,2,2,3,4}, {0,1,2,3,4},
        {0,1,2,2,4}, {0,1,2,2,2}
    };
    for (int c=0;c<6;++c)
        for (int e=0;e<5;++e)
            for (int d=0;d<5;++d)
                assert(filtered_decision(c,e,d)==(c>=4 ? d : table[e][d]));
    assert(filtered_decision(0,-2,-1)==2);
    assert(filtered_decision(0,6,5)==2);
    assert(filtered_decision(5,-2,-1)==-1);
    Timing s;
    configure_timing(s,false);
    assert(s.next_decision==120 && s.seconds_between==120 && s.next_combat==10 && s.seconds_in_combat==10);
    configure_timing(s,true);
    assert(s.next_decision==20 && s.seconds_between==20 && s.next_combat==5 && s.seconds_in_combat==5);
    int refreshes=0;
    auto refresh=[&](Timing& x){++refreshes; x.can_make_decision=true;};
    assert(!admit(s,19.99f,refresh) && refreshes==0);
    assert(!admit(s,std::numeric_limits<float>::quiet_NaN(),refresh) && refreshes==0);
    s.sped_up=2;
    assert(admit(s,20,refresh) && refreshes==1 && s.next_decision==30 && s.sped_up==1 && !s.can_make_decision);
    assert(admit(s,31,refresh) && refreshes==2 && s.next_decision==41 && s.sped_up==0);
    s.can_make_decision=true;
    assert(!admit(s,41,[](Timing& x){x.can_make_decision=false;}) && s.next_decision==61);
    s.sped_up=-1;
    assert(admit(s,61,refresh) && s.next_decision==81 && s.sped_up==-1);
    s.next_decision=std::numeric_limits<float>::quiet_NaN();
    assert(!admit(s,100,refresh));
    int expected=0, read_count=0;
    std::vector<int> channels, decisions;
    auto flags=scan_candidates([&]{++read_count;return expected;},
        [](int c){return c==5 ? 0 : 1;},
        [&](int c,int d){channels.push_back(c);decisions.push_back(d);
            if(c==0) expected=2;
            return c!=0 && c!=5;
        });
    assert((channels==std::vector<int>{0,1,2,3,4,5}));
    assert((decisions==std::vector<int>{2,1,1,1,1,0}));
    assert(read_count==4 && !flags.at_least_two && !flags.below_two);
    flags=scan_candidates([]{return 2;},[](int){return 1;},[](int,int){return true;});
    assert(flags.at_least_two && flags.below_two);
    DeathSample death{2,10,5};
    decay_deaths(death,10,6);
    assert(death.flailing_deaths==2 && death.next_sample==10);
    decay_deaths(death,11,5);
    assert(death.flailing_deaths==2 && death.next_sample==71 && death.previous_measure==5);
    decay_deaths(death,72,6);
    assert(death.flailing_deaths==1 && death.next_sample==132);
    decay_deaths(death,133,7);
    assert(death.flailing_deaths==0);
    decay_deaths(death,194,8);
    assert(death.flailing_deaths==0);
    death.flailing_deaths=-1;
    decay_deaths(death,255,9);
    assert(death.flailing_deaths==0);
    death.flailing_deaths=std::numeric_limits<std::int32_t>::min();
    decay_deaths(death,316,10);
    assert(death.flailing_deaths==std::numeric_limits<std::int32_t>::max());
    decay_deaths(death,377,std::numeric_limits<float>::quiet_NaN());
    assert(std::isnan(death.previous_measure) && death.next_sample==437);
    s=Timing{};
    std::vector<Stage> stages;
    auto record=[&](Stage stage){assert(!s.can_make_decision);stages.push_back(stage);};
    assert(!tick(s,0,[](Timing&){},record) && stages.empty());
    assert(!tick(s,119,refresh,record) && stages.empty());
    assert(tick(s,120,refresh,record));
    assert((stages==std::vector<Stage>{Stage::evaluate_previous,Stage::clear_pending_slots,
        Stage::build_candidates,Stage::select_adjustments,Stage::clear_candidates,
        Stage::record_decisions,Stage::report}));
    std::cout<<"150 level/channel combinations, signed edges, scheduling, candidate flags, death decay and coordinator checks passed\n";
}
