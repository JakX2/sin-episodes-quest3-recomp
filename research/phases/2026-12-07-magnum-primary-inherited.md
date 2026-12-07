# Original shared primary attack inherited by Magnum — 2026-12-07

Both owner-private DLLs freshly downloaded and locally SHA-256 verified:
server 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650;
client 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d.
Only server routine disassembled in this session. No original bytes committed.

PE32 original vtable slot226 in CWeaponMagnum, CBaseHLCombatWeapon,
CBaseCombatWeapon and CWeaponNPCPistol resolves to the same inherited
routine, VA 0x222af900 through 0x222afc02 inclusive (771 bytes,
SHA256 7e73cf360b0986868ac9042fb57c035c8bb510c3632439d90f6ae25d95a7c16c).
MSVC RTTI checked for all four tables. Slot227 remains SiN-specific
secondary. This is not a newly invented primary firing mechanic.

The pinned SDK2013 singleplayer basecombatweapon_shared.cpp provides
a close semantic reference, but original has one event(1,0), owner
fire, activity query/set, owner animation(5), origin and direction
(0x3db27eb6), then catch-up loop, then ammo accounting. SDK2013 instead
calls WeaponSound inside its loop. Original counts due shots from the
old deadline inclusive of current time, adds interval, compares prior
deadline against the extended result before f32 store, stops after
one due iteration when interval is zero. Then re-queries clip mode;
signed min with clip or repeat reserve lookup when shots >= count.
Record uses primary ammo, distance 56755.83984375f, tracer frequency 2,
force scale 1, zero auxiliary fields; owner spread query, helper
0x222aafe0(5), fire, raw primary clip==0 and reserve<=0 conditional
!HEV_AMO0 notification, final view-kick virtual. Original empty clip
path is exactly zero and no owner conversion occurs before it.
Host owns the real player conversion/capability, live fields, animation,
helper (not guessed beyond argument), collision/fire, and view kick.

New independently authored typed primary contract implemented in same
sin_magnum_core as secondary, ammo and common health. API is integrated
into the independent server and portable fixture with the existing
guard state. Nested ammo calls and same-weapon impact window use the
same guards. It is not yet attached to retail ItemPostFrame, deferred
primary callback or a real SDK2013 host. Finite, negative interval,
non-progressing deadline and 4096-step limits are port safety policies,
not claims about the retail routine. Clock/deadline are live host
observations, extra rereads are port API operations. Primary ordinary
finite behavior is reconstructed; exact x87 edge cases, full helper,
negative/corrupt states and all original engine effects are not proven.
12 new fixture cases exercise ordered normal, zero, catch-up, clip/reserve,
no owner, missing capability, no due shot, failure/no replay and bad rate.
Tests submitted, not yet verified at commit time. No client reconstruction
or original-game runtime invocation claimed. Q0/S0/S2/W1 still open.
