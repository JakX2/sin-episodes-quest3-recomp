# Weapon frame and reload semantic recovery, 2026-12-07

Both original PE32 SHA-256 values reverified. Reviewed indexed pseudocode against
original x86 instructions. No new function exports in this pass.

## Deferred primary attack

CWeaponMagnum 0x22316b30 and CWeaponNPCPistol 0x22317dc0 implement the
same control flow (separate vtables 0x2247875c and 0x2247924c).
Both allocate 0x584 bytes in their factory and initialize dword +0x57c to zero.
Pending count is signed, next due time is f32 at +0x580. The x87 FCOMP/
TEST AH,41h/JP sequence admits ordered due <= now, not unordered NaN.
Save primary deadline +0x49c, write current clock using 0x22173260,
decrement pending count, invoke vtable byte offset 0x388 (slot 226),
restore saved deadline via same helper. Re-read pending count; if positive,
re-read clock and store clock + 0.05f at +0x580. Constants at 0x22478748
and 0x22479240 both have bytes cd cc 4c 3d. Invoke inherited frame
0x222cd050 exactly once whether due or not. A late frame consumes only one
pending entry, not a catch-up loop; primary attack itself may have its own
cadence. A callback can change pending count; scheduling uses the post-call
count. Magnum's constructor 0x223168b0 and factory 0x22316ac0 only initialize
the counter. No positive producer authenticated; do not invent burst count
or bind to an input button. Whole-image offset references are not proof
of class ownership.

## Reload and frame state cross-module offsets

| Behavioral field | Server | Client |
|---|---:|---:|
| Stage dword | 0x4a8 | 0x79c |
| Reload-active byte | 0x4ac | 0x7a0 |
| Single-round mode byte | 0x508 | 0x7fc |
| Empty-sound deadline | 0x4b8 | 0x7ac |
| Primary held duration | 0x50c | 0x800 |
| Weapon script handle (16 bits) | 0x51c | 0x810 |
| Owner button mask | 0x938 | 0xf40 |
| Owner attack-pressed bit (byte location) | 0x93c | 0xf38 |

Labels are behavioral hypotheses, not original symbols. Owner mask 1 = primary
path, 0x800 = secondary path, 0x2000 = reload path, consistent with Source
button constants. The final idle gate masks 0x2801. Client and server
ItemPostFrame (0x240934e0/0x222aeed0) both perform reload check before attack
dispatch, secondary before primary (not necessarily exclusive), then reload
and idle checks. Secondary empty sound is gated by a strict deadline < now,
and schedules a 0.5-second interval (f64 constant in both). Secondary
post-attack refill transfers one reserve round when clip-using and clip <1.
Primary empty path returns early. No wholesale SDK ABI identity claimed.

## Reload ordering

Reload entry 0x222af3d0 / 0x240939c0: if stage already 3, lookup
ACT_VM_RELOAD_END and choose event 8. Otherwise write stage 2 before
lookup ACT_VM_RELOAD_START and choose event 7. On lookup -1 set stage 1
and activity 0xa6, preserving event number. Query secondary then primary
clip capacity, call four-argument helper 0x222af240 / 0x24093810.
Both return a boolean-like low AL result (client wrapper preserves AL even
though Ghidra prints void). Server additionally calls 0x222aafe0(4) on success.
Helper gates on a valid owner and positive PRIMARY reserve even when secondary
has space. Then checks nonzero min(capacity-clip,reserve) on enabled channels.
No clamp-to-zero in retail signed path. On success: effect/event, weapon activity,
optional owner animation 7, duration+clock, owner timer, secondary weapon deadline,
primary weapon deadline, reload-active byte. Server helper 0x22040b10 sets
owner deadline; client stores +0xbf8 directly. Server network-aware setters
must be preserved as distinct from client prediction writes.

CheckReload 0x222af450 / 0x24093a30: non-single-round path requires active
and ordered primary deadline <= clock. Stage 2 changes to 3 BEFORE lookup
of ACT_VM_RELOAD_END; missing lookup returns with stage 3 and active unchanged.
If found, call helper with event 6 and return even on failure. Other stages
call finish, set both deadlines to current clock, clear stage and active
(server writes stage then active; client writes active then stage).
Single-round path additionally checks owner/player, active and due;
if button mask & 0x801 and clip >0, clear active only. Otherwise zero primary
reserve calls finish and returns; full clip calls finish then resets both
deadlines. Else add one to clip, remove one reserve, call reload virtual.
FinishReload 0x222af660 / 0x24093c10 transfers primary then secondary using
current live reserve, with repeated capacity/reserve queries in signed branches,
and clears active only for single-round mode after valid owner. Server marks
network dirty on clip changes before writing; client writes directly.
AbortReload 0x222af810 / 0x24093d80 sends virtual effects 6,7,8, clears active,
sets primary clock and secondary to primary, clears stage only if primary
clip is used and nonempty OR script flag at +0x6c8 is set.

## Validation scope

Standalone C++17 behavioral fixture for deferred frame and reload selection
passed 12 assertion scenarios under GCC and Clang with -Wall -Wextra -Werror
-O2 -fsanitize=undefined. No live retail differential execution; callback
fixture does not model all reload helpers or engine replication. No newly
compiled replacement DLL. Private evidence archive includes original
instruction excerpts and fixture. Main untouched, no raw retail data published.
