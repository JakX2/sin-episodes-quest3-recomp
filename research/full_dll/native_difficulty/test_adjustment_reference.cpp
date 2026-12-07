#include "adjustment_reference.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace sin_native_difficulty;
int main() {
    auto values=initial_variables;
    interpolate(values,0);
    for(const auto& v:values) assert(v.current==v.endpoint0);
    interpolate(values,1);
    for(const auto& v:values) assert(v.current==v.endpoint1);
    interpolate(values,.5f);
    assert(values[0].current==1.075f);
    interpolate(values,2.f);
    assert(values[0].current>values[0].endpoint1);
    Variable v{1.f,0,0,.5f,1.5f,0,2};
    assert(apply_delta(v,1.f,false) && v.current==1.5f);
    assert(!apply_delta(v,1.f,false) && v.current==1.5f);
    assert(apply_delta(v,1.f,true) && v.current==2.f);
    assert(apply_delta(v,-10.f,true) && v.current==0.f);
    // Reversed bounds.
    v={.4f,0,0,.8f,.2f,.9f,0.f};
    assert(apply_delta(v,-1.f,false) && v.current==.2f);
    assert(apply_delta(v,-1.f,true) && v.current==0.f);
    assert(apply_delta(v,1.f,true) && v.current==.9f);
    v={0.f,0,0,-1,1,-1,1};
    assert(!apply_delta(v,.0001f,false) && v.current==.0001f);
    assert(apply_delta(v,.001f,false));
    assert(!apply_delta(v,0.f,false));
    const auto nan=std::numeric_limits<float>::quiet_NaN();
    assert(!apply_delta(v,nan,false) && std::isnan(v.current));
    // Wide orientation is used for both bounds, not per-pair sorting.
    v={.5f,0,0,1.f,0.f,0.f,1.f};
    assert(apply_delta(v,0.f,false) && v.current==0.f);
    int notices=0;
    for(std::size_t i=0;i<10;++i) {
        for(std::size_t level=0;level<5;++level) {
            for(bool hi:{false,true}) for(bool lo:{false,true}) {
                values=initial_variables;
                auto expected=values[adjustment_variable[i]];
                const bool changed=apply_delta(expected,adjustment_delta[i][level],level>2?hi:lo);
                notices=0;
                bool actual=apply_adjustment(values,i,level,hi,lo,[&](std::size_t id){
                    assert(id==adjustment_variable[i]);
                    assert(values[id].current==expected.current);
                    ++notices;
                });
                assert(actual==changed && notices==int(changed));
                for(std::size_t j=0;j<14;++j)
                    assert(values[j].current==(j==adjustment_variable[i]?expected.current:initial_variables[j].current));
            }
        }
    }
    std::cout<<"200 adjustment/flag combinations and interpolation, clamp, epsilon, NaN and notification checks passed\n";
}
