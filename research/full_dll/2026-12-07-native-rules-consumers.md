# Native CSE1Rules difficulty consumers, 2026-12-07

Original server.dll was independently reopened in the Python execution
environment, size 6049792, SHA-256
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
GNU objdump decoded the routines below. The vtable at 2245f74c has a
complete-object locator 224cb640 at table[-1], type descriptor 225236a8
with name .?AVCSE1Rules@@. The listed slots are zero-based. Names of
native wrapper functions are semantic labels, not recovered source names.

| Entry VA | Slot | Bytes | SHA-256 |
|---|---:|---:|---|
| 222d47f0 | 62 | 17 | 035a5749ac12b140343abc52dce0ca2f432fa78667fe1e373fab4a99cd0a2310 |
| 222d4830 | 77 | 11 | ed08d06969aecf41bc72c704b9ed65d93be5ec6a1c08e23a56186a7c5e515cf8 |
| 222d4940 | 97 | 60 | fc134c8ccaaeca7a76a07d818a0d174ab2382419ba2233b16d22b24022909cca |
| 222d4980 | 98 | 76 | 340f85e5195cc89c030c6fa5ec3ada9db146cc5dccf210de504f50fdc4bfe466 |
| 222d4a00 | 100 | 115 | 42088c3fab529055c7db25a6531f15eee5823a2afae1b1fa466b52653d4d4dfe |
| 222d4a80 | 101 | 76 | 1d639ff721f7b5e0302b37df62fc4297db309a9b3a907bd7298b6e3bc04ee0d8 |
| 222d4ad0 | 102 | 76 | 8f4391d7a420e3cb95482b04c43d4ce942be1cda47798ba4e15838bbebdb8dba |
| 222d4b20 | 103 | 76 | 29f3e55f5837fb246b057a1e5bca3a2eaa9e867e2faad509ed711eaba732eb2b |
| 222d4b70 | 104 | 88 | 7cca31299e741f1cb256aea4de9cfd6032a41bbe83e74e3af91de9ca13ceb147 |
| 222d4cf0 | 107 | 17 | dc2543dc9ab4947a786f803591c80a4da432dd37789200838a37a39ca9fac6c0 |
| 222d5420 | 63 | 34 | 5c48c6832387452dabc568be81434c50394f250dd11346378d9c1dbd6b00a97a |
| 222d3920 | helper | 79 | 3a2d51580279c8cda800adbd30208ddc5b3570cd6a8052d5c135d662ef001fb2 |

Slot 62 multiplies argument by parameter 1. Slot 63 mutates damage
record +0x2c unless flags +0x38 intersect 0x80024021; reads parameter 0
only on the admitted path. Slot 77 returns parameter 2. Slot 107
adds parameter 11 to argument. Slot 97 tests forced health kit
counter (parameter 3) against zero, decrements by 1 through wide
bounds and returns true on that branch, otherwise invokes helper
3920 with parameter 4. Slots 98, 101, 102, 103 sample parameters
5,8,9,10 respectively. Slot 100 samples parameter 7, then re-reads
it after successful RNG comparison and adds or subtracts one using
32-bit wrapping arithmetic. Slot 104 computes parameter 13 times
argument times binary32 0.2 (223d9538), rounds to binary32 before
probability check.

Probability gates compare threshold with zero using FUCOMPP followed
by TEST AH,44 / JNP: equality bypasses RNG, unordered does not.
Then compare absolute threshold against RandomFloat(0,1), admit
ordered >= including equality. NaN draws then rejects; the forced
counter's zero comparison similarly admits NaN and attempts mutation.
Initial implementation's erroneous NaN rejection was corrected in
263b726 and test updated in 181b6ab. No claims about exceptional
unmasked FPU traps or exact x87 extended return precision. Host value
wrappers return float rather than retaining original ST0 precision.

New header and tests under native_difficulty; workflow includes
consumer test. Tests cover all 32 flag bits, probability boundary and
NaN consumption, forced counter, live spawn reread, integer wrapping,
mobility, and subsequent mutation visibility. CI status to be checked
separately. No gameplay boot, active module integration, or additional
whole-module pseudocode exports. Main unchanged. Next: complex
NPC type variation slot 99 (222d7180), accuracy path and full advisor
scoring. No original DLLs or machine-code excerpts committed.
