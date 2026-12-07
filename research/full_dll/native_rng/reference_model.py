#!/usr/bin/env python3
"""Independent arithmetic model of the reviewed retail x86 RNG instructions.
No original binary bytes included; this is not execution of the retail code.
"""
import random
import struct

def s32(value):
    value &= 0xffffffff
    return value if value < 0x80000000 else value - 0x100000000

def f32(value):
    return struct.unpack("<f", struct.pack("<f", value))[0]

def x86_step(state):
    high = (s32(0x834e0b5f) * state) >> 32
    edx = s32(high + state) >> 16
    q = s32(edx + ((edx & 0xffffffff) >> 31))
    value = s32(state * 0x41a7 - s32(((-q) << 31) - q))
    return s32(value + 0x7fffffff) if value < 0 else value

class Model:
    def seed(self, value):
        self.state = -value if value >= 0 else value
        self.y = 0
        self.table = [0] * 32

    def raw(self):
        if self.state <= 0 or self.y == 0:
            self.state = max(s32(-self.state), 1)
            for j in range(39, -1, -1):
                self.state = x86_step(self.state)
                if j < 32:
                    self.table[j] = self.state
            self.y = self.table[0]
        self.state = x86_step(self.state)
        j = self.y // 67108864
        self.y = self.table[j]
        self.table[j] = self.state
        return self.y

    def integer(self, lo, hi):
        width = (hi - lo + 1) & 0xffffffff
        if width <= 1 or width - 1 > 0x7fffffff:
            return lo
        ceiling = 0x7fffffff - (0x80000000 % width)
        while True:
            n = self.raw()
            if n <= ceiling:
                return s32(lo + n % width)

    def floating(self, lo, hi):
        # Like the portable C++ model, final expression uses binary64.
        unit = f32(self.raw() * 4.656612875245797e-10)
        if unit > 0.99999988:
            unit = f32(0.99999988)
        return f32((f32(hi) - f32(lo)) * unit + f32(lo))

if __name__ == "__main__":
    rng = random.Random(13)
    for state in [0, 1, 2147483646, 2147483647]:
        assert x86_step(state) == state * 16807 % 2147483647
    for _ in range(100000):
        state = rng.randrange(2147483648)
        assert x86_step(state) == state * 16807 % 2147483647
    print("100004 arithmetic transition comparisons passed")
    model = Model()
    for seed in [0, 1, -1, 42, -42, 1234567, 2147483647, -2147483648]:
        model.seed(seed)
        print(seed, [model.raw() for _ in range(5)])
    model.seed(42)
    ops = [("raw",()), ("integer",(-10,10)), ("integer",(0,1073741824)),
           ("floating",(-0.275,0.275)), ("integer",(7,3)),
           ("floating",(3.,3.)), ("integer",(5,5)),
           ("integer",(-2147483648,2147483647)), ("floating",(10.,-10.)),
           ("integer",(0,2147483647)), ("raw",())]
    for name,args in ops:
        result = getattr(model,name)(*args)
        if name == "floating":
            result = struct.unpack("<I",struct.pack("<f",result))[0]
        print(name,args,hex(result & 0xffffffff))
