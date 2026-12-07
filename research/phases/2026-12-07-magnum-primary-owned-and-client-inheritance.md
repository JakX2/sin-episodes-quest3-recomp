# Client Magnum inheritance and primary/secondary state ownership — 2026-12-07

Fresh SHA-authenticated client.dll inspection: PE32 MSVC RTTI and
primary vtable at 0x242c4654 for C_WeaponMagnum, 301 consecutive
code entries. C_BaseHLCombatWeapon 0x242b13ac has 301 entries;
297 are identical by aligned index. C_WeaponAssaultRifle and
C_WeaponScatterGun also share 297/301 with Magnum. Only slots
0,14,15,16 differ; slot0 is a deleting destructor; slot14
returns zero, slot15 returns the literal C_WeaponMagnum,
slot16 returns a static descriptor whose name field points to
that literal and whose base pointer is nonnull. Exact SDK method
labels beyond that are not established. This supports reuse of
the inherited client behavior rather than 301 separate custom
methods. No client-side gameplay code changed or counted as ported.

Server fresh primary reconstruction ba0db0e uses separate original
primary ammo/clip fields from the secondary channel. This follow-up
gives both channels one port-side State and Inventory: primary clip/
ammo type/mode are distinct from secondary, primary deadline is shared,
and both reuse a single character inventory and its busy/failure latch.
Factored InventoryAccess so both call recovered CombatAmmo with the
same authoritative reserve and notification sequence. Six connected
fixture cases cover primary -> secondary on the same state, distinct
reserve types, empty primary, failure blocking secondary, nested same
result refusal, and invalid ammo admission. No real player input or
SDK entity factory is bound. Primary is not yet attached to frame
admission or actual original engine. No original data committed.
