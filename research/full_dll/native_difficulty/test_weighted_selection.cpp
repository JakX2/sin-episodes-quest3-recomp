#include "weighted_selection.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <tuple>
#include <vector>
using namespace sin_native_difficulty;

int main() {
    const float expected[]{30,24,0,36,40};
    for (std::size_t i=0;i<5;++i) assert(candidate_weight(2.f,i)==expected[i]);
    WeightedCandidates p;
    int draws=0;
    auto first=[&](float lo,float hi){++draws;assert(lo==0.f);(void)hi;return 0.f;};
    assert(!p.pop(first) && draws==1);
    p.append({0,11,0,2});
    p.append({1,12,0,3});
    p.append({2,13,0,5});
    assert(p.total()==10 && p.slots()==3);
    auto boundary=p.pop([](float lo,float hi){assert(lo==0&&hi==10);return 2.f;});
    assert(boundary && boundary->adjustment==11 && p.total()==8);
    auto second=p.pop([](float lo,float hi){assert(lo==0&&hi==8);return 3.f;});
    assert(second && second->adjustment==12 && p.total()==5 && p.slots()==3);
    assert(p.pop(first)->adjustment==13 && p.total()==0);
    assert(!p.pop(first));
    p.clear();
    assert(p.slots()==0 && p.total()==0);
    // Zero weight is eligible at exact cumulative equality, no positivity gate.
    p.append({0,1,0,0}); p.append({1,2,0,3});
    assert(p.pop(first)->adjustment==1 && p.total()==3);
    assert(!p.pop([](float,float){return std::numeric_limits<float>::quiet_NaN();}));
    assert(p.total()==3);
    assert(!p.pop([](float,float){return 4.f;}));
    assert(p.total()==3);
    p.clear();
    p.append({0,1,0,-1});p.append({1,2,0,3});
    assert(p.pop(first)->adjustment==2 && p.total()==-1);
    assert(!p.pop(first)); // cumulative -1 < draw 0
    p.clear();
    for (int i=0;i<4;++i) p.append({i,i+10,static_cast<float>(i),1});
    std::vector<int> reads,applies;
    std::vector<std::tuple<std::size_t,int,int>> records;
    int live=1;
    auto count=select_two(p,first,[&](int c){reads.push_back(c);return live;},
        [&](int a,int d){applies.push_back(a);assert(d==live);++live;return a!=10;},
        [&](std::size_t slot,const Candidate& c,int d){records.emplace_back(slot,c.adjustment,d);});
    assert(count==2 && p.total()==1);
    assert((reads==std::vector<int>{0,1,1,2,2}));
    assert((applies==std::vector<int>{10,11,12}));
    assert((records==std::vector<std::tuple<std::size_t,int,int>>{{0,11,3},{1,12,4}}));
    // Last candidate rejected; selector draws once more and returns empty.
    int old_draws=draws;
    count=select_two(p,first,[](int){return 2;},[](int,int){return false;},
                     [](std::size_t,const Candidate&,int){assert(false);});
    assert(count==0 && draws==old_draws+2 && p.total()==0);
    // Record allocation failure is a host outcome; acceptance still counted.
    p.clear(); p.append({0,1,0,1});p.append({0,2,0,1});p.append({0,3,0,1});
    int alloc_attempts=0;
    assert(select_two(p,first,[](int){return 3;},[](int,int){return true;},
                      [&](std::size_t,const Candidate&,int){++alloc_attempts;})==2);
    assert(alloc_attempts==2 && p.total()==1);
    std::cout<<"weighted selection boundary, retry, live-read and two-slot tests passed\n";
}
