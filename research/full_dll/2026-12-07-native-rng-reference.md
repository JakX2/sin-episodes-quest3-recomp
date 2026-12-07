# Native random-stream reference, 2026-12-07

Original Game/bin/vstdlib.dll SHA-256:
5f70ea411d8c22e4881ed31190cda7199a8e2dd082987447a9c1782ffd9fd363.

VEngineRandom001 (engine.dll factory 0x20119360, table 0x202bd700):
- slot 0, 0x201192f0: RET 4, no seed operation.
- slot 1, 0x20119300: forwards two stack words in original order to
  imported vstdlib.dll RandomFloat via IAT 0x202865fc; RET 8.
- slot 2, 0x20119320: forwards two stack words in original order to
  imported vstdlib.dll RandomInt via IAT 0x20286650; RET 8.

The original vstdlib exports identify exact uniform-stream method names and
argument types. vstdlib preferred VA 0x10000000:
- InstallUniformRandomStream 0x100047d0 stores supplied pointer or default
  object 0x10016480 in the active stream global 0x10016478.
- RandomSeed / RandomFloat / RandomInt exports at 0x100047f0 / 0x10004800 /
  0x10004820 dispatch through slots 0 / 1 / 2 of that global.
- CUniformRandomStream::SetSeed 0x10004850 records nonpositive seed, clears
  shuffle value; GenerateRandomNumber 0x10004870, RandomFloat 0x10004950,
  RandomInt 0x100049a0; constructor 0x10004ba0 zeros state and shuffle value.
- Arithmetic: multiplier 16807, modulus 2147483647, 40 warm-up steps,
  32-entry shuffle, index divisor 67108864. Seed INT_MIN wraps on NEG
  and takes the fallback-to-one branch; seed INT_MAX produces an initial
  zero, then restarts. Integer range width uses 32-bit modular arithmetic;
  width <=1 or >2^31 returns lower bound without consuming a draw.
  Rejection threshold is 0x7fffffff - (0x80000000 % width).
- Float conversion uses binary64 multiplier 4.656612875245797e-10,
  explicitly rounds the normalized value to binary32, then clamps if
  greater than binary64 0.99999988 using stored binary32 0x3f7ffffe.
  Final arithmetic in retail uses x87.

Audited VEngineRandom001 references: 434 client and 298 server float
callsites, 238 client and 114 server integer callsites, total 1084.
Counts are static patterns, not runtime frequency or exhaustive coverage.

Implementation is isolated under research/full_dll/native_rng, with
host-owned UniformStream and non-vtable EngineRandom001 value adapter.
No address casts, binary object layouts, or guessed SDK vtable declaration.
The host can explicitly seed the underlying stream and choose whether
client and server share it. This models the default uniform stream,
not external InstallUniformRandomStream overrides, Gaussian sampling,
threading, or process/engine lifecycle.

Local GCC 14.2 and Clang C++17 -O2 -ffp-contract=off -fsanitize=undefined
builds and executions passed 40 seed reference values, 11 mixed-operation
reference values and 20,000 shared-stream consistency comparisons each.
Independent arithmetic model compared 100,000 sampled state transitions
against modular multiplication successfully. The mixed reference values
come from a separate Python model of the decoded instructions. Attempted
isolated original x86 arithmetic execution with a 32-bit ELF harness, but
the environment rejected execution (Exec format error). No retail
differential execution claimed. Binary64 final float arithmetic is not
guaranteed bit-identical to x87 at every input and rounding mode.

New dedicated original-free CI: 47772747821 (x86-64 GCC/Clang, ARM64 GCC);
queued at first check. No Android device test or native engine integration.
No new full-module C exports. Main unchanged. No original DLLs or machine
code excerpts committed.
