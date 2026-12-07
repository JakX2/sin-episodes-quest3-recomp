#include "retail_rng.hpp"
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
using namespace sin_retail_rng;

static std::uint32_t bits(float f) {
    std::uint32_t result;
    std::memcpy(&result, &f, sizeof(result));
    return result;
}
int main() {
    // Goldens derived from an independent model of the original x86
    // multiply-high quotient and wraparound sequence, not retail execution.
    const std::int32_t seeds[] = {0, 1, -1, 42, -42, 1234567, 2147483647, (-2147483647-1)};
    const std::int32_t expected[][5] = {
        {893351816,197493099,1624379149,1137522503,1998097157},
        {893351816,197493099,1624379149,1137522503,1998097157},
        {893351816,197493099,1624379149,1137522503,1998097157},
        {1013554273,1157513875,1582736250,404315618,2133545567},
        {1013554273,1157513875,1582736250,404315618,2133545567},
        {911412650,1759407341,1260095207,1991105521,19972507},
        {0,893351816,197493099,1624379149,1137522503},
        {893351816,197493099,1624379149,1137522503,1998097157}
    };
    UniformStream s;
    for (unsigned i=0; i<8; ++i) {
        s.seed(seeds[i]);
        for (auto value : expected[i]) assert(s.next() == value);
    }
    s.seed(42);
    assert(s.next() == 0x3c699c61);
    assert(s.random_int(-10,10) == -3);
    assert(s.random_int(0,1073741824) == 0x18195de2);
    assert(bits(s.random_float(-0.275f,0.275f)) == 0x3e8af8e9);
    assert(s.random_int(7,3) == 7);
    assert(bits(s.random_float(3.f,3.f)) == 0x40400000);
    assert(s.random_int(5,5) == 5);
    assert(s.random_int((-2147483647-1),2147483647) == (-2147483647-1));
    assert(bits(s.random_float(10.f,-10.f)) == 0x4106eefa);
    assert(s.random_int(0,2147483647) == 0x62767841);
    assert(s.next() == 0x1fab11bc);
    s.seed(42);
    UniformStream reference;
    reference.seed(42);
    EngineRandom001 client(s), server(s);
    for (int i=0;i<10000;++i) {
        client.set_seed(i);
        assert(client.random_int(-50,50) == reference.random_int(-50,50));
        assert(bits(server.random_float(-1,1)) == bits(reference.random_float(-1,1)));
    }
    std::cout << "40 seed goldens, 11 mixed goldens, 20000 shared-stream checks passed\n";
}
