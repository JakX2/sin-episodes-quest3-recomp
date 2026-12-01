cmake_minimum_required(VERSION 3.20)
project(sin_independent_slot0 LANGUAGES CXX)
if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "MSVC native Windows x86 required")
endif()
enable_testing()
foreach(role IN ITEMS client server)
  add_library(sin_slot0_${role} SHARED slot0.cpp weapon_network_contract.cpp native_weapon_datatables.cpp)
  if(role STREQUAL "client")
    target_sources(sin_slot0_${role} PRIVATE original_ammo_definitions.cpp native_client_overlay_watchers.cpp native_client_overlay_history.cpp native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp native_client_overlay_events.cpp native_client_vgui_button.cpp)
  else()
    target_compile_definitions(sin_slot0_${role} PRIVATE SIN_NATIVE_GAME_FRAME=1)
    target_sources(sin_slot0_${role} PRIVATE native_server_animation_events.cpp native_server_grunt_animation.cpp native_server_recombinant_policy.cpp native_server_recombinant_decision.cpp native_server_recombinant_damage.cpp native_server_recombinant_preschedule.cpp native_server_recombinant_minor.cpp native_server_recombinant_minor_touch.cpp native_server_recombinant_task.cpp native_server_recombinant_minor_task.cpp native_server_recombinant_launch.cpp native_server_recombinant_dispatch.cpp native_server_recombinant_schedule.cpp native_server_recombinant_session.cpp native_server_recombinant_registration.cpp native_server_recombinant_events.cpp native_server_recombinant_major_events.cpp native_server_recombinant_spit.cpp native_server_recombinant_attack_gate.cpp native_server_recombinant_airborne.cpp native_server_mutant_spit_entity.cpp native_server_recombinant_pounce.cpp native_server_recombinant_melee.cpp native_server_recombinant_event_session.cpp native_server_recombinant_major_event_session.cpp native_server_recombinant_activity_transition.cpp native_server_recombinant_minor_damage_gate.cpp native_server_grenade_spit_detonation.cpp native_server_npc_run_animation.cpp native_server_sequence_reset.cpp native_server_sequence_choice.cpp native_server_studio_event_registration.cpp native_server_event_dictionary.cpp native_server_activity_dictionary.cpp native_server_activity_metadata.cpp native_server_activity_translate.cpp native_server_activity_assignment.cpp native_server_activity_transition.cpp native_server_animation_tick.cpp native_server_weapon_activity.cpp native_server_inherited_activity.cpp native_server_native_activity_services.cpp native_server_weapon_animation.cpp native_server_base_animation_frame.cpp native_server_weapon_post_frame.cpp native_server_npc_weapon_runtime.cpp native_server_weapon_event_sound.cpp native_server_weapon_event_route.cpp native_server_weapon_script_view.cpp native_server_dynamic_resupply.cpp native_server_game_frame.cpp native_server_startup.cpp native_server_level.cpp native_server_restore_completion.cpp native_server_client_active.cpp native_server_simthink_sort.cpp native_server_client_player_resolve.cpp native_server_map_entity.cpp native_server_npc_condition.cpp native_server_npc_reload_services.cpp native_server_npc_schedule_state.cpp native_server_npc_behavior_selection.cpp native_server_grunt_schedule_selector.cpp native_server_npc_schedule_validity.cpp native_server_npc_state_reconsider.cpp native_server_npc_schedule_resolution.cpp native_server_npc_schedule_maintenance.cpp native_server_npc_task_lifecycle.cpp native_server_grunt_task_dispatch.cpp native_server_jetpack_task.cpp native_server_elite_task.cpp native_server_jetpack_schedule_selector.cpp native_server_npc_special_schedule.cpp native_server_npc_class_schedule_translation.cpp native_server_npc_inherited_schedule.cpp native_server_npc_schedule_services.cpp native_server_npc_schedule_catalog.cpp native_server_npc_schedule_image.cpp native_server_npc_active_weapon_step.cpp native_server_grunt_combat_task.cpp native_server_grunt_injury_task.cpp native_server_grunt_helper_task.cpp native_server_npc_shared_task.cpp native_server_npc_shared_attack.cpp)
  endif()
  target_compile_features(sin_slot0_${role} PRIVATE cxx_std_17)
  target_compile_definitions(sin_slot0_${role} PRIVATE SIN_ROLE_${role}=1)
  set_target_properties(sin_slot0_${role} PROPERTIES OUTPUT_NAME "${role}" PREFIX "" RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
  add_executable(sin_slot0_${role}_test test_slot0.cpp)
  target_compile_features(sin_slot0_${role}_test PRIVATE cxx_std_17)
  target_compile_definitions(sin_slot0_${role}_test PRIVATE SIN_ROLE_${role}=1)
  add_test(NAME independent_slot0_${role} COMMAND sin_slot0_${role}_test "$<TARGET_FILE:sin_slot0_${role}>")
endforeach()


# Owner-side reversible independent-DLL startup probe: syntax and fail-closed
# validation ONLY. Public CI does not launch a retail game or stage originals.
add_test(NAME independent_owner_probe_guardrails
  COMMAND powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_SOURCE_DIR}/Test-OwnerIndependentEngineProbe.ps1"
    -Launcher "${CMAKE_CURRENT_SOURCE_DIR}/Invoke-OwnerIndependentEngineProbe.ps1"
    -IndependentBin "$<TARGET_FILE_DIR:sin_slot0_client>")

# Client-only owner interface-boundary handoff: verify exact
# sound/prediction/entity-list/centerprint flags with synthetic DLL bytes.
add_test(NAME independent_owner_client_startup_boundary_synthetic
  COMMAND powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_SOURCE_DIR}/Test-OwnerClientStartupBoundary.ps1"
    -Wrapper "${CMAKE_CURRENT_SOURCE_DIR}/Run-OwnerClientStartupBoundary.ps1")

# No original binary or retail process: exercise exact phase selection and
# refusal of forged, stale, incomplete or cross-session owner evidence.
add_test(NAME independent_owner_filesystem_gate_synthetic
  COMMAND powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_SOURCE_DIR}/Test-OwnerFileSystemRetailGate.ps1"
    -Gate "${CMAKE_CURRENT_SOURCE_DIR}/Invoke-OwnerFileSystemRetailGate.ps1")

# One-click user package: public Windows CI verifies only dry-run and
# original-game safety preflight. Never copy/run owner game binaries in CI.
add_test(NAME independent_owner_oneclick_package_synthetic
  COMMAND powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_SOURCE_DIR}/Test-SiNOneClickPackage.ps1"
    -Runner "${CMAKE_CURRENT_SOURCE_DIR}/Start-SiNFileSystemTest.ps1")

# The owner observed 0x53494E6B from real retail IFileSystem; only the
# disposable-copy cleanup was refused. Synthetic WIN32 tests of all recovery
# paths use fabricated client/server bytes with replacement SHA constants.
add_test(NAME independent_owner_disposable_recovery_synthetic
  COMMAND powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_SOURCE_DIR}/Test-SiNRetainedCopyRecovery.ps1"
    -RecoveryScript "${CMAKE_CURRENT_SOURCE_DIR}/Recover-SiNRetainedTestCopy.ps1")

# Session-isolated owner-engine failure classification; synthetic logs only.
add_test(NAME independent_owner_startup_verdict
  COMMAND powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_SOURCE_DIR}/Test-OwnerIndependentStartupVerdict.ps1"
    -Classifier "${CMAKE_CURRENT_SOURCE_DIR}/Get-OwnerIndependentStartupVerdict.ps1")

# Actual owner game exit classification, exercised only with synthetic statuses
# in public CI. Real retail process exit is never fabricated.
add_test(NAME independent_owner_engine_exit_diagnosis
  COMMAND powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_SOURCE_DIR}/Test-OwnerEngineExitDiagnosis.ps1"
    -Classifier "${CMAKE_CURRENT_SOURCE_DIR}/Get-OwnerEngineExitDiagnosis.ps1"
    -Launcher "${CMAKE_CURRENT_SOURCE_DIR}/Invoke-OwnerIndependentEngineProbe.ps1")

# Original server.dll is owner-private. CI tests only the SHA-gated
# metadata parser with an invented PE32 image, never commercial game code.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_client_console_inventory_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalClientConsole.py"
      --self-test)
  add_test(NAME independent_server_extended_cvar_metadata_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalExtendedCvars.py"
      --self-test)
  add_test(NAME independent_server_batch_cvar_metadata_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalBatchCvars.py"
      --self-test)
  add_test(NAME independent_server_console_inventory_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalConsole.py"
      --self-test)
  add_test(NAME independent_server_send_table_inventory_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalSendTables.py"
      --self-test)
  add_test(NAME independent_server_class_inventory_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalServerClasses.py"
      --self-test)
  add_test(NAME independent_client_class_inventory_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalClientClasses.py"
      --self-test)
  add_test(NAME independent_user_message_metadata_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalUserMessages.py"
      --self-test)
  add_test(NAME independent_server_original_metadata_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalServerPE.py"
      --self-test)
  add_test(NAME independent_client_original_metadata_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/Inspect-OwnerOriginalClientPE.py"
      --self-test)
  add_test(NAME independent_original_filesystem_steam_vtable_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_filesystem_steam.py"
      --self-test)
  add_test(NAME independent_original_stats_registry_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_stats_registry.py"
      --self-test)
  add_test(NAME independent_original_stats_message_hooks_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_stats_message_hooks.py"
      --self-test)
  add_test(NAME independent_original_stat_value_factory_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_stat_value_factory.py"
      --self-test)
  add_test(NAME independent_original_stat_value_mutators_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_stat_value_mutators.py"
      --self-test)
  add_test(NAME independent_original_stats_dynamic_lookup_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_stats_dynamic_lookup.py"
      --self-test)
  add_test(NAME independent_original_stats_reset_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_stats_reset.py"
      --self-test)
endif()

# Source SDK 2004-compatible ServerGameEnts001 is now represented as a
# seven-slot typed MSVC x86 ABI, validated with a synthetic object only.
# Do NOT attach the unimplemented interface to independent server.dll yet.
add_executable(sin_server_gameents_abi_test test_server_gameents_abi.cpp)
target_compile_features(sin_server_gameents_abi_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_7slot_native_abi
  COMMAND sin_server_gameents_abi_test)

# Original 221e9380 ServerGameEnts001 wrapper: edict resolution, 0x54-byte
# initialized trace, second-first dirty origin refresh and helper handoff.
# Host owns all Source services; no retail interface factory is enabled.
add_executable(sin_server_gameents_touch_entry_test
  test_server_gameents_touch_entry_core.cpp)
target_compile_features(sin_server_gameents_touch_entry_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_touch_entry_native
  COMMAND sin_server_gameents_touch_entry_test)

# Original ServerGameEnts001::MarkEntitiesAsTouching entry composed with
# the existing independently owned reciprocal touch graph. All Source
# edicts, origins, trace initialization and contact allocators stay host-owned.
add_executable(sin_server_gameents_touch_contact_bridge_test
  test_server_gameents_touch_contact_bridge.cpp)
target_compile_features(sin_server_gameents_touch_contact_bridge_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_touch_contact_bridge_native
  COMMAND sin_server_gameents_touch_contact_bridge_test)

# Original ServerGameEnts001 +0x08 touch entry -> +0x0c FreeContainingEntity
# lifecycle. Exercise actual newly allocated reciprocal links and all three
# cleanup stages, not manually preseeded fixture contact nodes. MSVC x86 only.
add_executable(sin_server_gameents_touch_release_lifecycle_test
  test_server_gameents_touch_release_lifecycle.cpp)
target_compile_features(sin_server_gameents_touch_release_lifecycle_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_touch_release_lifecycle_native
  COMMAND sin_server_gameents_touch_release_lifecycle_test)

# Original ServerGameEnts001 seven-slot concrete x86 vtable, with host-owned
# bounded edicts/entities, touch graph, transmit policy, and removal callbacks.
# Diagnostic object ONLY: never registered with retail CreateInterface.
add_executable(sin_server_gameents_bounded_dispatch_test
  test_server_gameents_bounded_dispatch.cpp)
target_compile_features(sin_server_gameents_bounded_dispatch_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_bounded_dispatch_native
  COMMAND sin_server_gameents_bounded_dispatch_test)

# Host-owned generation and lease bookkeeping, without original game memory.
add_executable(sin_server_gameents_owner_lifetime_registry_test
  test_server_gameents_owner_registry.cpp)
target_compile_features(sin_server_gameents_owner_lifetime_registry_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_owner_registry_native
  COMMAND sin_server_gameents_owner_lifetime_registry_test)

# Owner-authenticated engine.dll edict array layout and post-GameEnts cleanup
# ordering: original-free synthetic 0x14-byte PE32 records only.
add_executable(sin_server_gameents_engine_edict_retire_test
  test_server_gameents_engine_edict_retire.cpp)
target_compile_features(sin_server_gameents_engine_edict_retire_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_engine_edict_retire_native
  COMMAND sin_server_gameents_engine_edict_retire_test)

# Authenticated original engine.dll 0x20110FB0 edict reuse transition:
# slot-3 callback, reserved indices, x87 reuse-time, owner epoch separate
# from per-edict retail serial. Original-free, non-retail C++17 fixture.
add_executable(sin_server_gameents_engine_edict_reuse_test
  test_server_gameents_engine_edict_reuse.cpp)
target_compile_features(sin_server_gameents_engine_edict_reuse_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_engine_edict_reuse_native
  COMMAND sin_server_gameents_engine_edict_reuse_test)

# 2006 engine.dll negative-index edict selection at 0x20110ECC:
# source-verified 2.0/1.0 age gates, 0x14 record stride and capacity growth.
# Host-provided ownership; no original engine DLL is loaded by the fixture.
add_executable(sin_server_gameents_engine_edict_select_test
  test_server_gameents_engine_edict_select.cpp)
target_compile_features(sin_server_gameents_engine_edict_select_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_engine_edict_select_native
  COMMAND sin_server_gameents_engine_edict_select_test)

# Host-owned physical pin, authenticated 0x14-byte array descriptor and
# count/epoch commit around the original engine selection + reuse path.
# The fixture also tests reentrancy, a competing thread and quarantine.
# No retail allocator or ServerGameEnts001 factory registration is enabled.
add_executable(sin_server_gameents_engine_edict_pinned_owner_adapter_test
  test_server_gameents_engine_edict_pinned_owner_adapter.cpp)
target_compile_features(sin_server_gameents_engine_edict_pinned_owner_adapter_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_engine_edict_pinned_owner_adapter_native
  COMMAND sin_server_gameents_engine_edict_pinned_owner_adapter_test)

# Source-authenticated reciprocal CBaseEntity/CServerNetworkProperty
# pointers (+0x168/+0x16c), edict unknown (+0x0c) and deferred activation.
# The trusted synthetic host pins edict/entity/touch simultaneously; this
# native test never reads the original DLL or registers ServerGameEnts001.
add_executable(sin_server_gameents_pinned_original_link_attacher_test
  test_server_gameents_pinned_original_link_attacher.cpp)
target_compile_features(sin_server_gameents_pinned_original_link_attacher_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_pinned_original_link_attacher_native
  COMMAND sin_server_gameents_pinned_original_link_attacher_test)

# Win32 owner-controlled VirtualAlloc/VirtualFree backing. A real recursive
# lock remains held throughout engine allocator callbacks and later entity
# attachment: physically non-moving, not just a synthetic pin boolean.
# Original-free test; not a retail engine allocator or live startup proof.
add_executable(sin_server_gameents_win32_owned_pin_integration_test
  test_server_gameents_win32_owned_pin_integration.cpp)
target_compile_features(sin_server_gameents_win32_owned_pin_integration_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_win32_owned_pin_integration_native
  COMMAND sin_server_gameents_win32_owned_pin_integration_test)

# Read-only owner-local live engine.dll edict-global monitor:
# in public CI ONLY run synthetic RVA/snapshot/self-test, never open a game
# process. The live --pid mode is explicit owner opt-in and SHA-pinned.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_engine_edict_owner_observer_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/observe_sin_original_engine_edict_owner.py"
      --self-test)
endif()

# Optional, explicitly selected original PE32 edict record reads.
# On CI this is synthetic-only; real Windows owner PID is never opened.
# Source-verified fields +0 flags, +4 serial and +0x10 reuse float bits.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_engine_edict_record_observer_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/observe_sin_original_engine_edict_records.py"
      --self-test)
endif()

# SHA-backed original 2006 PE32 allocator instruction witness gate.
# Native CTest uses invented x86 code/relocations, never a retail process.
# The shared observer invokes the same verifier on owner-local loaded code.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_engine_loaded_allocator_code_attestation_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/attest_sin_original_engine_live_allocator_code.py"
      --self-test)
endif()

# Original 2006 PE32 server.dll static InterfaceReg constructor, exact
# three game-facing registrations, singleton creators and error-code ABI.
# The native fixture uses fake byte windows: NO retail game DLL is loaded.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_server_interfacereg_abi_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_server_interfacereg_abi.py"
      --self-test)
endif()

# Original 2006 PE32 VClient011 singleton factory and ALL 48 ABI slots.
# Owner-only SHA-pinned mode inspects original client.dll off-CI; public CI
# exercises invented full-pointer tables and corruption/fail-closed cases.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_vclient011_complete_vtable_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_vclient011_complete_vtable.py"
      --self-test)
endif()

# Phase 1653: read-only, SHA-gated authentic 2006 PE32
# client/server InterfaceReg post-DllMain snapshots. This C++ source builds
# in native CI but is NEVER executed on commercial DLLs by CI. The snapshot
# library is tested independently using entirely invented DWORD/byte memory.
add_executable(sin_original_interfacereg_owner_probe
  ../../research/tools/sin_win32_factory_probe_phase657.cpp)
target_compile_features(sin_original_interfacereg_owner_probe PRIVATE cxx_std_17)
target_link_libraries(sin_original_interfacereg_owner_probe PRIVATE bcrypt)
set_target_properties(sin_original_interfacereg_owner_probe PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# The original DLLs remain outside CI. This only tests the guardrails of
# the packaged owner-original factory probe launcher.
add_test(NAME independent_owner_original_factory_package_guardrails
  COMMAND powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass
    -File "${CMAKE_CURRENT_SOURCE_DIR}/Run-OwnerOriginalInterfaceFactoryProbe.ps1"
    -SelfTest)

add_executable(sin_original_interfacereg_readonly_snapshot_test
  test_original_interfacereg_readonly_snapshot.cpp)
target_compile_features(sin_original_interfacereg_readonly_snapshot_test PRIVATE cxx_std_17)
add_test(NAME independent_original_interfacereg_readonly_snapshot_native
  COMMAND sin_original_interfacereg_readonly_snapshot_test)

# Phase 1654: SHA-pinned original PE32 GameClientExports001 four-slot
# virtual ABI. The Python audit uses invented x86 snippets in public CI,
# while the native C++ test calls only its own compiler-generated fake
# object. No original DLL is ever linked, loaded or executed.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_gameclientexports_abi_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_gameclientexports_abi.py"
      --self-test)
endif()
add_executable(sin_original_gameclientexports_abi_test
  test_original_gameclientexports_abi.cpp)
target_compile_features(sin_original_gameclientexports_abi_test PRIVATE cxx_std_17)
add_test(NAME independent_original_gameclientexports_4slot_native_abi
  COMMAND sin_original_gameclientexports_abi_test)

# Phase 1655: exact original ServerGameClients003 15-slot ABI and
# the already implemented native server GetPlayerLimits ret 0x0C boundary.
# Public CI uses only invented PE32 pointer records and machine words.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_server_gameclients15_playerlimits_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_server_gameclients_playerlimits.py"
      --self-test)
endif()

# Original CheckTransmit entry, with host-owned stable PE32 table and
# bitset mappings. Shares the existing transmit policy; factory disabled.
add_executable(sin_server_gameents_transmit_entry_test
  test_server_gameents_transmit_entry_core.cpp)
target_compile_features(sin_server_gameents_transmit_entry_test PRIVATE cxx_std_17)
add_test(NAME independent_server_gameents_transmit_entry_native
  COMMAND sin_server_gameents_transmit_entry_test)

# The first independently reconstructed real server entity-method behavior,
# validated against synthetic x86 Source object layouts. Not exported yet:
# MarkEntitiesAsTouching, FreeContainingEntity and CheckTransmit still need
# the full game-side entity graph before ServerGameEnts001 is safe to expose.
add_executable(sin_server_entity_conversion_test
  test_server_entity_conversion_core.cpp)
target_compile_features(sin_server_entity_conversion_test PRIVATE cxx_std_17)
add_test(NAME independent_server_entity_conversion_native
  COMMAND sin_server_entity_conversion_test)

# Original-guided FreeContainingEntity detach and cleanup callback-order core.
# Unit test uses synthetic edicts; original cleanup routines are still
# unidentified, so this is not exported as a playable ServerGameEnts001.
add_executable(sin_server_entity_release_test test_server_entity_release_core.cpp)
target_compile_features(sin_server_entity_release_test PRIVATE cxx_std_17)
add_test(NAME independent_server_entity_release_native
  COMMAND sin_server_entity_release_test)

# Original contact cleanup uses a generation-checked entity handle lookup.
# This portable independent component also checks the PE32 record shape
# when compiled as native MSVC x86. Does not export a new game interface.
add_executable(sin_server_entity_handle_test test_server_entity_handle_core.cpp)
target_compile_features(sin_server_entity_handle_test PRIVATE cxx_std_17)
add_test(NAME independent_server_entity_handle_native
  COMMAND sin_server_entity_handle_test)

# Independently owned touch/ground cleanup traversal (no retail object layout).
add_executable(sin_server_contact_cleanup_test test_server_contact_cleanup_core.cpp)
target_compile_features(sin_server_contact_cleanup_test PRIVATE cxx_std_17)
add_test(NAME independent_server_contact_cleanup_native
  COMMAND sin_server_contact_cleanup_test)

# Reciprocal unlink and contact callbacks in a native independently-owned list.
add_executable(sin_server_reciprocal_contact_test test_server_reciprocal_contact_core.cpp)
target_compile_features(sin_server_reciprocal_contact_test PRIVATE cxx_std_17)
add_test(NAME independent_server_reciprocal_contact_native
  COMMAND sin_server_reciprocal_contact_test)

# Exercise bulk and reciprocal cleanup together, including shared counters.
add_executable(sin_server_contact_pair_test test_server_contact_pair_cleanup.cpp)
target_compile_features(sin_server_contact_pair_test PRIVATE cxx_std_17)
add_test(NAME independent_server_contact_pair_native
  COMMAND sin_server_contact_pair_test)

# Independent immediate-deletion lifecycle and deferred routing.
add_executable(sin_server_immediate_removal_test test_server_entity_immediate_removal_core.cpp)
target_compile_features(sin_server_immediate_removal_test PRIVATE cxx_std_17)
add_test(NAME independent_server_immediate_removal_native
  COMMAND sin_server_immediate_removal_test)

# Full detach + reciprocal contact cleanup + deletion in an owned synthetic world.
add_executable(sin_server_full_teardown_test test_server_entity_full_teardown.cpp)
target_compile_features(sin_server_full_teardown_test PRIVATE cxx_std_17)
add_test(NAME independent_server_full_teardown_native
  COMMAND sin_server_full_teardown_test)

# Deferred entity queue with FIFO releases and generation invalidation.
add_executable(sin_server_deferred_queue_test test_server_deferred_entity_queue.cpp)
target_compile_features(sin_server_deferred_queue_test PRIVATE cxx_std_17)
add_test(NAME independent_server_deferred_queue_native
  COMMAND sin_server_deferred_queue_test)

# Independently owned contact creation, refresh, unlink and recreation.
add_executable(sin_server_touch_mark_test test_server_touch_mark_core.cpp)
target_compile_features(sin_server_touch_mark_test PRIVATE cxx_std_17)
add_test(NAME independent_server_touch_mark_native
  COMMAND sin_server_touch_mark_test)

# Bounded original-guided entity transmit decisions with synthetic PVS.
add_executable(sin_server_transmit_policy_test test_server_transmit_policy_core.cpp)
target_compile_features(sin_server_transmit_policy_test PRIVATE cxx_std_17)
add_test(NAME independent_server_transmit_policy_native
  COMMAND sin_server_transmit_policy_test)

# Opt-in extended server factory boundary; all terminal guards tested in
# synthetic child processes, never in a retail executable.
add_executable(sin_server_factory_probe_test test_server_factory_probe.cpp)
target_compile_features(sin_server_factory_probe_test PRIVATE cxx_std_17)
# The test-only vstdlib provider MUST be outside bin/ and never packaged.
add_library(sin_test_commandline_fixture SHARED test_server_commandline_fixture.cpp)
target_compile_features(sin_test_commandline_fixture PRIVATE cxx_std_17)
set_target_properties(sin_test_commandline_fixture PROPERTIES
  OUTPUT_NAME "vstdlib" PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")
add_test(NAME independent_server_factory_probe_native
  COMMAND sin_server_factory_probe_test "$<TARGET_FILE:sin_slot0_server>"
    "$<TARGET_FILE:sin_test_commandline_fixture>")
set_tests_properties(independent_server_factory_probe_native PROPERTIES TIMEOUT 180)

# First real post-factory virtual call, exercised by owned fixtures only.
# Neither synthetic Connect DLL is a distributable owner game binary.
add_executable(sin_sound_connect_core_test test_sound_emitter_connect_core.cpp)
target_compile_features(sin_sound_connect_core_test PRIVATE cxx_std_17)
add_test(NAME independent_sound_connect_core_native COMMAND sin_sound_connect_core_test)
foreach(role IN ITEMS client server)
  add_library(sin_fixture_connect_${role} SHARED slot0.cpp)
  target_compile_features(sin_fixture_connect_${role} PRIVATE cxx_std_17)
  target_compile_definitions(sin_fixture_connect_${role} PRIVATE
    SIN_ROLE_${role}=1 SIN_SYNTHETIC_SOUND_CONNECT=1)
  set_target_properties(sin_fixture_connect_${role} PROPERTIES
    OUTPUT_NAME "sin_fixture_connect_${role}" PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")
  add_executable(sin_fixture_connect_${role}_test test_slot0.cpp)
  target_compile_features(sin_fixture_connect_${role}_test PRIVATE cxx_std_17)
  target_compile_definitions(sin_fixture_connect_${role}_test PRIVATE
    SIN_ROLE_${role}=1 SIN_SYNTHETIC_SOUND_CONNECT=1)
  add_test(NAME independent_${role}_synthetic_full_prefix_connect
    COMMAND sin_fixture_connect_${role}_test "$<TARGET_FILE:sin_fixture_connect_${role}>")
endforeach()

# Production server opt-in only, controlled synthetic child fixtures.
add_executable(sin_server_sound_probe_test test_server_sound_probe.cpp)
target_compile_features(sin_server_sound_probe_test PRIVATE cxx_std_17)
add_test(NAME independent_server_sound_probe_native
  COMMAND sin_server_sound_probe_test "$<TARGET_FILE:sin_slot0_server>")
set_tests_properties(independent_server_sound_probe_native PROPERTIES TIMEOUT 90)

# Original x86 data-table property construction and SE1Proxy fixture.
add_executable(sin_server_send_datatable_test test_server_send_datatable_core.cpp)
target_compile_features(sin_server_send_datatable_test PRIVATE cxx_std_17)
add_test(NAME independent_server_send_datatable_native COMMAND sin_server_send_datatable_test)

# Scalar independently owned startup math tables, not original SIMD pointers.
add_executable(sin_server_math_tables_test test_server_math_tables_core.cpp)
target_compile_features(sin_server_math_tables_test PRIVATE cxx_std_17)
add_test(NAME independent_server_math_tables_native COMMAND sin_server_math_tables_test)

# Independently owned console registration after post-Connect event load.
add_executable(sin_server_cvar_registration_test test_server_cvar_registration_core.cpp)
target_compile_features(sin_server_cvar_registration_test PRIVATE cxx_std_17)
add_test(NAME independent_server_cvar_registration_native COMMAND sin_server_cvar_registration_test)

add_executable(sin_server_console_value_test test_server_console_value_core.cpp)
target_compile_features(sin_server_console_value_test PRIVATE cxx_std_17)
add_test(NAME independent_server_console_value_native COMMAND sin_server_console_value_test)

# Original console-object x86 layouts, actual vtable calls, owned fixture.
add_executable(sin_server_console_abi_test test_server_console_object_abi.cpp)
target_compile_features(sin_server_console_abi_test PRIVATE cxx_std_17)
add_test(NAME independent_server_console_abi_native COMMAND sin_server_console_abi_test)

# Original VEngineCvar002 slot order and native independently owned roots.
add_executable(sin_native_cvar_registration_test test_server_native_cvar_registration.cpp)
target_compile_features(sin_native_cvar_registration_test PRIVATE cxx_std_17)
add_test(NAME independent_server_native_cvar_registration_native COMMAND sin_native_cvar_registration_test)

# Original save block and game-system startup ordering, native ABI.
add_executable(sin_server_save_system_lifecycle_test test_server_save_system_lifecycle.cpp)
target_compile_features(sin_server_save_system_lifecycle_test PRIVATE cxx_std_17)
add_test(NAME independent_server_save_system_lifecycle_native COMMAND sin_server_save_system_lifecycle_test)

# Test-only VGUI provider, never included in owner artifacts.
add_library(sin_test_vgui_fixture SHARED test_client_vgui_fixture.cpp)
target_compile_features(sin_test_vgui_fixture PRIVATE cxx_std_17)
set_target_properties(sin_test_vgui_fixture PROPERTIES ARCHIVE_OUTPUT_NAME "vgui2_fixture_import"
  OUTPUT_NAME "vgui2" PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")
# Loaded-module refusal fixture: deliberately exports no CreateInterface.
add_library(sin_test_vgui_missing_factory SHARED test_client_vgui_missing_factory.cpp)
target_compile_features(sin_test_vgui_missing_factory PRIVATE cxx_std_17)
set_target_properties(sin_test_vgui_missing_factory PROPERTIES ARCHIVE_OUTPUT_NAME "vgui2_missing_factory_import"
  OUTPUT_NAME "vgui2" PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-missing")
add_executable(sin_client_vgui_vtable_probe_test test_client_vgui_vtable_core.cpp)
target_compile_features(sin_client_vgui_vtable_probe_test PRIVATE cxx_std_17)
add_test(NAME independent_client_vgui_vtable_probe_native COMMAND
  sin_client_vgui_vtable_probe_test "$<TARGET_FILE:sin_test_vgui_fixture>")
add_executable(sin_client_engine_vgui_slot1_test test_client_engine_vgui_slot1.cpp)
target_compile_features(sin_client_engine_vgui_slot1_test PRIVATE cxx_std_17)
add_test(NAME independent_client_engine_vgui_slot1_native COMMAND
  sin_client_engine_vgui_slot1_test)
add_executable(sin_client_vgui_controls_bootstrap_test test_client_vgui_controls_bootstrap.cpp)
target_compile_features(sin_client_vgui_controls_bootstrap_test PRIVATE cxx_std_17)
add_test(NAME independent_client_vgui_controls_bootstrap_native COMMAND
  sin_client_vgui_controls_bootstrap_test)
add_executable(sin_client_mat_surface_query_test test_client_mat_surface_query.cpp)
target_compile_features(sin_client_mat_surface_query_test PRIVATE cxx_std_17)
add_test(NAME independent_client_mat_surface_query_native
  COMMAND sin_client_mat_surface_query_test)
add_executable(sin_client_dynamic_difficulty_init_test test_client_dynamic_difficulty_init.cpp)
target_compile_features(sin_client_dynamic_difficulty_init_test PRIVATE cxx_std_17)
add_test(NAME independent_client_dynamic_difficulty_init_native
  COMMAND sin_client_dynamic_difficulty_init_test)
add_executable(sin_client_original_gamesystem_sequence_test
  test_client_original_gamesystem_sequence.cpp)
target_compile_features(sin_client_original_gamesystem_sequence_test PRIVATE cxx_std_17)
add_test(NAME independent_client_original_gamesystem_sequence_native
  COMMAND sin_client_original_gamesystem_sequence_test)
add_executable(sin_client_known_constructed_gamesystem_init_test
  test_client_known_constructed_gamesystem_init.cpp)
target_compile_features(sin_client_known_constructed_gamesystem_init_test PRIVATE cxx_std_17)
add_test(NAME independent_client_known_constructed_gamesystem_init_native
  COMMAND sin_client_known_constructed_gamesystem_init_test)
add_executable(sin_client_known_gamesystem_init_test test_client_known_gamesystem_init.cpp)
target_compile_features(sin_client_known_gamesystem_init_test PRIVATE cxx_std_17)
add_test(NAME independent_client_known_gamesystem_init_native
  COMMAND sin_client_known_gamesystem_init_test)
add_executable(sin_client_shadow_mgr_init_test test_client_shadow_mgr_init.cpp)
target_compile_features(sin_client_shadow_mgr_init_test PRIVATE cxx_std_17)
add_test(NAME independent_client_shadow_mgr_init_native
  COMMAND sin_client_shadow_mgr_init_test)
add_executable(sin_client_stats_asset_loader_test test_client_stats_asset_loader.cpp)
target_compile_features(sin_client_stats_asset_loader_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_asset_loader_native
  COMMAND sin_client_stats_asset_loader_test)

add_executable(sin_client_stats_live_asset_probe_test test_client_stats_live_asset_probe.cpp)
target_compile_features(sin_client_stats_live_asset_probe_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_live_asset_probe_native
  COMMAND sin_client_stats_live_asset_probe_test)

add_executable(sin_client_engine_fs_read_test test_client_engine_filesystem_read.cpp)
target_compile_features(sin_client_engine_fs_read_test PRIVATE cxx_std_17)
add_test(NAME independent_client_engine_filesystem_read_native
  COMMAND sin_client_engine_fs_read_test)

add_executable(sin_client_stats_engine_fs_coordinator_test test_client_stats_engine_fs_coordinator.cpp)
target_compile_features(sin_client_stats_engine_fs_coordinator_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_engine_fs_coordinator_native
  COMMAND sin_client_stats_engine_fs_coordinator_test)
add_executable(sin_client_stats_script_parser_test test_client_stats_script_parser.cpp)
target_compile_features(sin_client_stats_script_parser_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_script_parser_native
  COMMAND sin_client_stats_script_parser_test)
add_executable(sin_client_stats_coordinator_test test_client_stats_coordinator.cpp)
target_compile_features(sin_client_stats_coordinator_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_coordinator_native
  COMMAND sin_client_stats_coordinator_test)
add_executable(sin_client_stats_catalog_init_test test_client_stats_catalog_init.cpp)
target_compile_features(sin_client_stats_catalog_init_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_catalog_init_native
  COMMAND sin_client_stats_catalog_init_test)
add_executable(sin_client_stats_original_id_map_test
  test_client_stats_original_id_map.cpp)
target_compile_features(sin_client_stats_original_id_map_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_original_id_map_native
  COMMAND sin_client_stats_original_id_map_test)
# Owner-original 2006 CUserMessages::HookMessage registrations for
# StaticStat (27), DynamicStat (28), ResetHUD (5), and bf_read 16-bit IDs.
# Synthetic MSVC x86 only: no raw game packets or original handlers.
add_executable(sin_client_stats_user_message_hooks_test
  test_client_stats_user_message_hooks.cpp)
target_compile_features(sin_client_stats_user_message_hooks_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_user_message_hooks_native
  COMMAND sin_client_stats_user_message_hooks_test)

# No proprietary bitbuf object is cast/invoked. An independent bounded,
# Source LSB-first cursor inspects recovered 16-bit Stats user-message IDs
# even when the initial packet cursor is not byte-aligned.
add_executable(sin_client_stats_bitbuf_cursor_test
  test_client_stats_bitbuf_cursor.cpp)
target_compile_features(sin_client_stats_bitbuf_cursor_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_bitbuf_cursor_native
  COMMAND sin_client_stats_bitbuf_cursor_test)

# Original SHA-grounded CStat value-type factory contains 16 cases
# with different +0x4c virtual-method to reader-slot forwarding
# routes. Native synthetic test rejects unknown type discriminants.
add_executable(sin_client_stats_value_factory_test
  test_client_stats_value_factory_contract.cpp)
target_compile_features(sin_client_stats_value_factory_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_value_factory_native
  COMMAND sin_client_stats_value_factory_test)
# Original CStatReader virtual slots each request one or two known
# Source bf_read 32-bit primitive fields. The test extracts bounded raw
# frames and does NOT call the original vtables or change game stats.
add_executable(sin_client_stats_wire_value_decoder_test
  test_client_stats_wire_value_decoder.cpp)
target_compile_features(sin_client_stats_wire_value_decoder_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_wire_value_decoder_native
  COMMAND sin_client_stats_wire_value_decoder_test)
# Verify all 66 ID/type associations recovered from the original
# compiled 12-byte stat registry, plus end-to-end bounded wire reads.
add_executable(sin_client_stats_original_type_registry_test
  test_client_stats_original_type_registry.cpp)
target_compile_features(sin_client_stats_original_type_registry_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_original_type_registry_native
  COMMAND sin_client_stats_original_type_registry_test)
# SHA-pinned 16 original value-object setters and their data-field
# mutation semantics, implemented ONLY in independent owned state.
# Verify all 55 static records with x87 narrowing, pairs and extrema.
add_executable(sin_client_stats_owned_value_mutation_test
  test_client_stats_owned_value_mutation.cpp)
target_compile_features(sin_client_stats_owned_value_mutation_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_owned_value_mutation_native
  COMMAND sin_client_stats_owned_value_mutation_test)

# Original DynamicStat uses a different name-keyed hierarchy. Verify
# exact 256-byte "%s%i" keys, missing/create semantics, atomic updates.
add_executable(sin_client_stats_owned_dynamic_values_test
  test_client_stats_owned_dynamic_values.cpp)
target_compile_features(sin_client_stats_owned_dynamic_values_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_owned_dynamic_values_native
  COMMAND sin_client_stats_owned_dynamic_values_test)

# Original SHA-pinned ResetHUD cleanup/rebuild sequence. Pure owned
# StaticStat/DynamicStat->ResetHUD->update simulation, never original
# game message dispatch or raw bf_read native pointer ABI.
add_executable(sin_client_stats_owned_message_runtime_test
  test_client_stats_owned_message_runtime.cpp)
target_compile_features(sin_client_stats_owned_message_runtime_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_owned_message_runtime_native
  COMMAND sin_client_stats_owned_message_runtime_test)

# Owned-only delivery boundary: the original dispatcher gives each hook a
# separate 24-byte bf_read copy. This fixture uses independent Cursor
# copies, NEVER the 2006 bf_read object or live VClient011 slot33.
add_executable(sin_client_stats_owned_dispatcher_test
  test_client_stats_owned_dispatcher.cpp)
target_compile_features(sin_client_stats_owned_dispatcher_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_owned_dispatcher_native
  COMMAND sin_client_stats_owned_dispatcher_test)

# Original SHA-grounded 24-byte Win32 bf_read candidate and owned-only
# trusted-storage snapshot boundary. No actual game bf_read* is cast,
# dereferenced or passed to VClient011::DispatchUserMessage.
add_executable(sin_client_bf_read_candidate_layout_test
  test_client_bf_read_candidate_layout.cpp)
target_compile_features(sin_client_bf_read_candidate_layout_test PRIVATE cxx_std_17)
add_test(NAME independent_client_bf_read_candidate_layout_native
  COMMAND sin_client_bf_read_candidate_layout_test)

# Public CI cannot access commercial game DLLs: only synthetic PE-section
# mapping tests run here. The SHA-pinned full original audit is private.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_bf_read_candidate_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_bf_read_candidate_layout.py"
      --self-test)
endif()

# Test-only MSVC x86 VClient011 slot33 implementation with explicit
# trusted owned reader. This target is NEVER deployed as client.dll.
# Production sin_slot0_client remains fail-closed and is separately
# loaded by the fixture to verify the boundary has not been loosened.
add_library(sin_slot33_owned_fixture SHARED slot0.cpp)
target_compile_features(sin_slot33_owned_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot33_owned_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_SLOT33_OWNED=1)
set_target_properties(sin_slot33_owned_fixture PROPERTIES
  OUTPUT_NAME "sin_slot33_owned_fixture" PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-bf-read")
add_executable(sin_slot33_owned_fixture_test
  test_client_slot33_synthetic_reader.cpp)
target_compile_features(sin_slot33_owned_fixture_test PRIVATE cxx_std_17)
add_test(NAME independent_client_slot33_trusted_synthetic_native
  COMMAND sin_slot33_owned_fixture_test
    "$<TARGET_FILE:sin_slot33_owned_fixture>"
    "$<TARGET_FILE:sin_slot0_client>")

# SHA-pinned original CClientShadowMgr::Init top-level side effects.
# Independent callbacks preserve order and original numeric bit patterns;
# no actual renderer or original engine callback gets invoked.
add_executable(sin_client_shadow_mgr_known_init_sequence_test
  test_client_shadow_mgr_known_init_sequence.cpp)
target_compile_features(sin_client_shadow_mgr_known_init_sequence_test PRIVATE cxx_std_17)
add_test(NAME independent_client_shadow_mgr_known_init_sequence_native
  COMMAND sin_client_shadow_mgr_known_init_sequence_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_shadow_mgr_known_init_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_shadow_mgr_known_init.py"
      --self-test)
endif()

# SHA-authenticated original VClient011 post-AutoGameSystem registration
# tail callsites: 14 direct + 12 virtual, with 2 explicit failure gates.
# Only independently injected callbacks; never original pointers.
add_executable(sin_client_original_init_tail_gates_test
  test_client_original_init_tail_gates.cpp)
target_compile_features(sin_client_original_init_tail_gates_test PRIVATE cxx_std_17)
add_test(NAME independent_client_original_init_tail_gates_native
  COMMAND sin_client_original_init_tail_gates_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_init_tail_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_client_init_tail_gates.py"
      --self-test)
endif()

# Original SHA-pinned C_SoundscapeSystem::Init manifest contract,
# including the shipped misspelled root and seven file records.
# Native fixture only, no original soundscape resources shipped in CI.
add_executable(sin_client_soundscape_manifest_owned_test
  test_client_soundscape_manifest_owned.cpp)
target_compile_features(sin_client_soundscape_manifest_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_manifest_owned_native
  COMMAND sin_client_soundscape_manifest_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_manifest_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_manifest.py"
      --self-test)
endif()

# Owned soundscape definition trees + playsoundscape cross-file graph:
# native synthetic test plus private SHA-original inventory's public
# --self-test (no retail scripts or game DLLs in CI).
add_executable(sin_client_soundscape_catalog_owned_test
  test_client_soundscape_catalog_owned.cpp)
target_compile_features(sin_client_soundscape_catalog_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_catalog_owned_native
  COMMAND sin_client_soundscape_catalog_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_catalog_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_catalog.py"
      --self-test)
endif()

# Original 2006 soundscape loader: the manifest uses rb/GAME,
# but the per-script helper uses rb/null pathID. Two original complete
# method SHA checks (343B + 233B) have source-free fabricated CI tests.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_dual_pathid_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_pathid.py"
      --self-test)
endif()

# Original KeyValues::LoadFromFile dual-pathID soundscape through
# SDK2004 VFileSystem012 slots, tested ONLY with fabricated Win32 objects.
# Never wire into production VClient011::Init without live ABI validation.
add_executable(sin_client_soundscape_engine_fs_bridge_test
  test_client_soundscape_engine_fs_bridge.cpp)
target_compile_features(sin_client_soundscape_engine_fs_bridge_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_engine_fs_bridge_native
  COMMAND sin_client_soundscape_engine_fs_bridge_test)

# Phase 495: independent source-equivalent original C_SoundscapeSystem
# Init policy. Returns true on missing manifest or partial resource
# loads, handles optional per-map soundscape and suppresses duplicated
# fallback, WITHOUT changing the strict owner diagnostic gate.
add_executable(sin_client_soundscape_original_bootstrap_owned_test
  test_client_soundscape_original_bootstrap_owned.cpp)
target_compile_features(sin_client_soundscape_original_bootstrap_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_original_bootstrap_owned_native
  COMMAND sin_client_soundscape_original_bootstrap_owned_test)

# Phase 496: source-authenticated original C_SoundscapeSystem vtable
# slot3 caches snd_soundmixer and dsp_volume through original
# VEngineCvar002 FindVar virtual slot3. Fixture uses a fake engine.
add_executable(sin_client_soundscape_original_convar_cache_test
  test_client_soundscape_original_convar_cache.cpp)
target_compile_features(sin_client_soundscape_original_convar_cache_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_original_convar_cache_native
  COMMAND sin_client_soundscape_original_convar_cache_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_cvar_slot3_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_cvar_slot3.py"
      --self-test)
endif()

# Phase 499: original 2006 C_SoundscapeSystem 120-byte constructor
# (20 known zero DWORDs, two -1 fields, embedded vptr), full
# 12-slot vtable, original 12-byte slot7 global+4 copy. Source-free
# Win32 fixture and SHA method/slot audit, NO retail engine objects.
add_executable(sin_client_soundscape_original_object_ctor_test
  test_client_soundscape_original_object_ctor.cpp)
target_compile_features(sin_client_soundscape_original_object_ctor_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_original_object_ctor_native
  COMMAND sin_client_soundscape_original_object_ctor_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_object_ctor_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_object_ctor.py"
      --self-test)
endif()

# Phase 500: authenticated original C_SoundscapeSystem 223-byte
# auxiliary teardown and 5-byte vtable slot5 direct tail JMP.
# Bounded native two-phase fake handle/buffer cleanup, NEVER
# the original game's handle table/allocator/embedded virtual calls.
add_executable(sin_client_soundscape_original_aux_cleanup_owned_test
  test_client_soundscape_original_aux_cleanup_owned.cpp)
target_compile_features(sin_client_soundscape_original_aux_cleanup_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_original_aux_cleanup_owned_native
  COMMAND sin_client_soundscape_original_aux_cleanup_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_aux_cleanup_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_aux_cleanup.py"
      --self-test)
endif()

# SHA-authenticated original 2006 SoundscapeSystem virtual slot2
# shutdown-init-tail call ordering and slot11 deleting-destructor
# child/base lifetime with optional flag-bit0 allocator call.
# Owned synthetic events ONLY, never invoke real Source function pointers.
add_executable(sin_client_soundscape_original_vtable_lifecycle_owned_test
  test_client_soundscape_original_vtable_lifecycle_owned.cpp)
target_compile_features(sin_client_soundscape_original_vtable_lifecycle_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_original_vtable_lifecycle_owned_native
  COMMAND sin_client_soundscape_original_vtable_lifecycle_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_vtable_lifecycle_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_vtable_lifecycle.py"
      --self-test)
endif()

# Three SHA-verified 2006 C_SoundscapeSystem child-array teardown
# functions, identical 83-byte method bodies except allocator
# free CALL rel32 at two positions. Native owned field-policy
# regression and synthetic whole-method-normalization audit.
add_executable(sin_client_soundscape_original_child_array_owned_test
  test_client_soundscape_original_child_array_owned.cpp)
target_compile_features(sin_client_soundscape_original_child_array_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_original_child_array_owned_native
  COMMAND sin_client_soundscape_original_child_array_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_child_cleanup_trio_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_child_cleanup_trio.py"
      --self-test)
endif()

# Source-original SoundscapeSystem shared field alias contract:
# auxiliary cleanup 0x240F3D10 and child helper 83B at +A0/+B4
# must never independently free the same owned resource twice.
add_executable(sin_client_soundscape_original_array_overlap_owned_test
  test_client_soundscape_original_array_overlap_owned.cpp)
target_compile_features(sin_client_soundscape_original_array_overlap_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_original_array_overlap_owned_native
  COMMAND sin_client_soundscape_original_array_overlap_owned_test)

# Original 2006 AutoGameSystem base destructor writes its base
# vptr and removes FIRST matching pointer from global registry.
# Authenticated 26-byte dtor and 90-byte erase method; synthetic
# owned registry only, no real game pointer calls or allocations.
add_executable(sin_client_original_autogamesystem_registry_remove_test
  test_client_original_autogamesystem_registry_remove.cpp)
target_compile_features(sin_client_original_autogamesystem_registry_remove_test PRIVATE cxx_std_17)
add_test(NAME independent_client_original_autogamesystem_registry_remove_native
  COMMAND sin_client_original_autogamesystem_registry_remove_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_autogamesystem_registry_remove_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_autogamesystem_registry_remove.py"
      --self-test)
endif()

# 2006 source original 100-byte AutoGameSystem ordered registry
# insert and 17-byte append wrapper (uses count as index).
# Real allocator growth is NOT modeled; independent owner capacity
# is bounded. Native Win32 fixture plus source-free method auditor.
add_executable(sin_client_original_autogamesystem_registry_insert_test
  test_client_original_autogamesystem_registry_insert.cpp)
target_compile_features(sin_client_original_autogamesystem_registry_insert_test PRIVATE cxx_std_17)
add_test(NAME independent_client_original_autogamesystem_registry_insert_native
  COMMAND sin_client_original_autogamesystem_registry_insert_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_autogamesystem_registry_insert_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_autogamesystem_registry_insert.py"
      --self-test)
endif()

# Original 2006 VClient011::Init final mandatory physics factory
# helper 0x24182C60, complete 97B SHA-pinned in Phase 180.
# Tests only real function-pointer query ABI with FAKE Win32 engine.
# No unknown 0x241927A0 physics coupling or positive game Init.
add_executable(sin_client_original_physics_factory_probe_test
  test_client_original_physics_factory_probe.cpp)
target_compile_features(sin_client_original_physics_factory_probe_test PRIVATE cxx_std_17)
add_test(NAME independent_client_original_physics_factory_probe_native
  COMMAND sin_client_original_physics_factory_probe_test)

# Original 2006 physics surfaceprops::Init at 0x241927A0,
# 247-byte SHA-pinned source manifest rb/GAME, then two source
# scripts rb/nullptr via 0x24191EC0. Native source-free parser
# and real-call-capable fake-engine VFileSystem012 tests. NEVER
# invoke original VPhysicsSurfaceProps001 registration slot1.
add_executable(sin_client_original_surfaceprops_manifest_owned_test
  test_client_original_surfaceprops_manifest_owned.cpp)
target_compile_features(sin_client_original_surfaceprops_manifest_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_original_surfaceprops_manifest_owned_native
  COMMAND sin_client_original_surfaceprops_manifest_owned_test)
add_executable(sin_client_original_surfaceprops_engine_fs_bridge_test
  test_client_original_surfaceprops_engine_fs_bridge.cpp)
target_compile_features(sin_client_original_surfaceprops_engine_fs_bridge_test PRIVATE cxx_std_17)
add_test(NAME independent_client_original_surfaceprops_engine_fs_bridge_native
  COMMAND sin_client_original_surfaceprops_engine_fs_bridge_test)

# Original SHA-verified CPerfVisualBenchmark::Init: 22 ordered
# descriptors inserted through a six-DWORD x86 vector helper.
# Entirely independently owned, no real engine ConVars or graphics.
add_executable(sin_client_perf_visual_benchmark_owned_test
  test_client_perf_visual_benchmark_owned.cpp)
target_compile_features(sin_client_perf_visual_benchmark_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_perf_visual_benchmark_owned_native
  COMMAND sin_client_perf_visual_benchmark_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_perf_visual_benchmark_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_perf_visual_benchmark.py"
      --self-test)
endif()

# Optional owner-retail phase after Stats 27:28:5 proof: read original
# soundscape scripts through Source2004 VFileSystem012, validate 7/301/242/3.
# Public CI uses synthetic native engine/vtable and synthetic documents.
add_executable(sin_client_soundscape_retail_gate_test
  test_client_soundscape_retail_gate.cpp)
target_compile_features(sin_client_soundscape_retail_gate_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_retail_gate_native
  COMMAND sin_client_soundscape_retail_gate_test)

# SHA-derived original 301-node acyclic soundscape reference graph.
# Win32 fixture is fully invented, preserving no original audio bytes.
add_executable(sin_client_soundscape_graph_owned_test
  test_client_soundscape_graph_owned.cpp)
target_compile_features(sin_client_soundscape_graph_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_graph_owned_native
  COMMAND sin_client_soundscape_graph_owned_test)

if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_graph_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_graph.py"
      --self-test)
endif()

# Independently owned soundscape wave declarations: original SHA-derived
# 281 loop blocks, 150 random groups, 1224 WAV/MP3 path occurrences.
# Native fixture uses invented audio names only. No mixer is called.
add_executable(sin_client_soundscape_wave_inventory_owned_test
  test_client_soundscape_wave_inventory_owned.cpp)
target_compile_features(sin_client_soundscape_wave_inventory_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_wave_inventory_owned_native
  COMMAND sin_client_soundscape_wave_inventory_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_waves_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_waves.py"
      --self-test)
endif()

# Phase 489: SHA-authenticated original 2006 soundscape Shutdown
# (40-byte entries, reverse stop loop, dual engine routes, KeyValues cleanup).
# No engine sound methods are called. All native fixture state is invented.
add_executable(sin_client_soundscape_original_shutdown_owned_test
  test_client_soundscape_original_shutdown_owned.cpp)
target_compile_features(sin_client_soundscape_original_shutdown_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_original_shutdown_owned_native
  COMMAND sin_client_soundscape_original_shutdown_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_soundscape_shutdown_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_soundscape_shutdown.py"
      --self-test)
endif()

# Phase 490: exact original CClientShadowMgr::Init 146-byte method:
# decals/simpleshadow resource, 3 virtual settings and callback slot116.
# Public CI never calls the renderer or original game DLL.
add_executable(sin_client_shadow_original_init_owned_test
  test_client_shadow_original_init_owned.cpp)
target_compile_features(sin_client_shadow_original_init_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_shadow_original_init_owned_native
  COMMAND sin_client_shadow_original_init_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_shadow_init_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_client_shadow_init.py"
      --self-test)
endif()

# Phase 491: source-authenticated ShadowMgr::refresh helper at
# 0x24115E80 (125B) iterates 120-byte linked shadow records with 16-bit
# next indices. Pure fake state, no original renderer or actual callbacks.
add_executable(sin_client_shadow_original_refresh_owned_test
  test_client_shadow_original_refresh_owned.cpp)
target_compile_features(sin_client_shadow_original_refresh_owned_test PRIVATE cxx_std_17)
add_test(NAME independent_client_shadow_original_refresh_owned_native
  COMMAND sin_client_shadow_original_refresh_owned_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_shadow_refresh_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_shadow_refresh.py"
      --self-test)
endif()

# Owner-retail 0x53494E76/77 soundscape refusal reason reporting:
# compiled exact formatter has no path/resource/pointer string inputs.
add_executable(sin_client_soundscape_diagnostic_formatter_test
  test_client_soundscape_diagnostic_formatter.cpp)
target_compile_features(sin_client_soundscape_diagnostic_formatter_test PRIVATE cxx_std_17)
add_test(NAME independent_client_soundscape_diagnostic_formatter_native
  COMMAND sin_client_soundscape_diagnostic_formatter_test)

add_executable(sin_client_stats_two_stage_test
  test_client_stats_two_stage_init.cpp)
target_compile_features(sin_client_stats_two_stage_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_two_stage_native
  COMMAND sin_client_stats_two_stage_test)
add_executable(sin_client_stats_atomic_publication_test
  test_client_stats_atomic_publication.cpp)
target_compile_features(sin_client_stats_atomic_publication_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_atomic_publication_native
  COMMAND sin_client_stats_atomic_publication_test)
add_executable(sin_client_stats_storage_init_test test_client_stats_storage_init.cpp)
target_compile_features(sin_client_stats_storage_init_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_storage_init_native
  COMMAND sin_client_stats_storage_init_test)
add_executable(sin_client_stats_system_init_test test_client_stats_system_init.cpp)
target_compile_features(sin_client_stats_system_init_test PRIVATE cxx_std_17)
add_test(NAME independent_client_stats_system_init_native
  COMMAND sin_client_stats_system_init_test)
add_executable(sin_client_auto_gamesystem_init_test test_client_auto_gamesystem_init_core.cpp)
target_compile_features(sin_client_auto_gamesystem_init_test PRIVATE cxx_std_17)
add_test(NAME independent_client_auto_gamesystem_init_native
  COMMAND sin_client_auto_gamesystem_init_test)
add_executable(sin_client_hud_texture_registration_test test_client_hud_texture_registration.cpp)
target_compile_features(sin_client_hud_texture_registration_test PRIVATE cxx_std_17)
add_test(NAME independent_client_hud_texture_registration_native
  COMMAND sin_client_hud_texture_registration_test)
add_executable(sin_client_hud_texture_converter_abi_test test_client_hud_texture_converter_abi.cpp)
target_compile_features(sin_client_hud_texture_converter_abi_test PRIVATE cxx_std_17)
add_test(NAME independent_client_hud_texture_converter_ms_vtable_native
  COMMAND sin_client_hud_texture_converter_abi_test)
add_executable(sin_client_hud_texture_converter_test test_client_hud_texture_converter_core.cpp)
target_compile_features(sin_client_hud_texture_converter_test PRIVATE cxx_std_17)
add_test(NAME independent_client_hud_texture_converter_core_native
  COMMAND sin_client_hud_texture_converter_test)
add_executable(sin_client_sound_probe_test test_client_sound_probe.cpp)
target_compile_features(sin_client_sound_probe_test PRIVATE cxx_std_17)
add_test(NAME independent_client_sound_probe_native
  COMMAND sin_client_sound_probe_test "$<TARGET_FILE:sin_slot0_client>"
    "$<TARGET_FILE:sin_test_commandline_fixture>" "$<TARGET_FILE:sin_test_vgui_fixture>"
    "$<TARGET_FILE:sin_test_vgui_missing_factory>")
set_tests_properties(independent_client_sound_probe_native PROPERTIES TIMEOUT 180)

add_executable(sin_client_screen_random_test test_client_screen_random_core.cpp)
target_compile_features(sin_client_screen_random_test PRIVATE cxx_std_17)
add_test(NAME independent_client_screen_random_native COMMAND sin_client_screen_random_test)

add_executable(sin_server_extended_cvar_catalog_test test_server_extended_cvar_catalog.cpp)
target_compile_features(sin_server_extended_cvar_catalog_test PRIVATE cxx_std_17)
add_test(NAME independent_server_extended_cvar_catalog_native COMMAND sin_server_extended_cvar_catalog_test)

add_executable(sin_client_object_initializer_test test_client_object_initializer_core.cpp)
target_compile_features(sin_client_object_initializer_test PRIVATE cxx_std_17)
add_test(NAME independent_client_object_initializer_native COMMAND sin_client_object_initializer_test)

add_executable(sin_client_console_registration_test test_client_console_registration_core.cpp)
target_compile_features(sin_client_console_registration_test PRIVATE cxx_std_17)
add_test(NAME independent_client_console_registration_native COMMAND sin_client_console_registration_test)

# Independently owned particle-bucket boundary; synthetic backend only.
add_executable(sin_client_particle_bucket_test test_client_particle_bucket_core.cpp)
target_compile_features(sin_client_particle_bucket_test PRIVATE cxx_std_17)
add_test(NAME independent_client_particle_bucket_native COMMAND sin_client_particle_bucket_test)

# Combined independent native post-console startup fixture (no engine callbacks).
add_executable(sin_client_post_console_startup_test test_client_post_console_startup_core.cpp)
target_compile_features(sin_client_post_console_startup_test PRIVATE cxx_std_17)
target_include_directories(sin_client_post_console_startup_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../include")
add_test(NAME independent_client_post_console_startup_native COMMAND sin_client_post_console_startup_test)

add_executable(sin_client_particle_pool_test test_client_particle_pool_core.cpp)
target_compile_features(sin_client_particle_pool_test PRIVATE cxx_std_17)
add_test(NAME independent_client_particle_pool_native COMMAND sin_client_particle_pool_test)

add_executable(sin_client_post_console_pool_test test_client_post_console_pool.cpp)
target_compile_features(sin_client_post_console_pool_test PRIVATE cxx_std_17)
target_include_directories(sin_client_post_console_pool_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../include")
add_test(NAME independent_client_post_console_pool_native COMMAND sin_client_post_console_pool_test)


# Phase 515: real MSVC x86 vtable-slot1 surface data handoff ABI.
# Runs only invented FileSystem and PhysicsSurfaceProps objects in CI;
# original engine mutation remains an explicit owner-side opt-in.
add_executable(sin_client_surfaceprops_registration_test
  test_client_original_surfaceprops_registration.cpp)
target_compile_features(sin_client_surfaceprops_registration_test PRIVATE cxx_std_17)
add_test(NAME independent_client_surfaceprops_registration_native
  COMMAND sin_client_surfaceprops_registration_test)


# Phase 516: test-only SDK2004 VPhysicsSurfaceProps001 vslot2/vslot3
# readback with independently invented data, no retail engine calls.
add_executable(sin_client_surfaceprops_readback_test
  test_client_original_surfaceprops_readback.cpp)
target_compile_features(sin_client_surfaceprops_readback_test PRIVATE cxx_std_17)
add_test(NAME independent_client_surfaceprops_readback_native
  COMMAND sin_client_surfaceprops_readback_test)
# Phase522: Source2004 5-float surfacephysicsparams_t and both original
# SiN DLLs vslot5; read-only data from an already populated engine table.
add_executable(sin_client_surfacephysics_data_test
  test_client_original_surfacephysics_data_probe.cpp)
target_compile_features(sin_client_surfacephysics_data_test PRIVATE cxx_std_17)
add_test(NAME independent_client_surfacephysics_data_readonly_native
  COMMAND sin_client_surfacephysics_data_test)


# SHA-witness audit of owner-authenticated 2006 client vslot3 callsites.
# Public CI exercises only invented bytecode witnesses and mutations.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_surfaceprops_index_calls_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_surfaceprops_index_calls.py"
      --self-test)
endif()


# Phase 517: exact original 2006 server physics factory order differs from
# client. Native fake factory only; no real engine or vphysics mutation in CI.
add_executable(sin_server_original_physics_factory_test
  test_server_original_physics_factory_probe.cpp)
target_compile_features(sin_server_original_physics_factory_test PRIVATE cxx_std_17)
add_test(NAME independent_server_original_physics_factory_native
  COMMAND sin_server_original_physics_factory_test)
# Original server 2006 rb/GAME surface manifest and two rb/null scripts
# via the independent, role-neutral, bounded VFileSystem012 parser.
add_executable(sin_server_original_surfaceprops_readonly_test
  test_server_original_surfaceprops_readonly.cpp)
target_compile_features(sin_server_original_surfaceprops_readonly_test PRIVATE cxx_std_17)
add_test(NAME independent_server_original_surfaceprops_readonly_native
  COMMAND sin_server_original_surfaceprops_readonly_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_server_physics_bootstrap_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/audit_sin_original_server_physics_bootstrap.py"
      --self-test)
endif()

# Phase666: link one genuine owned difficulty service into the shipped
# non-forwarding diagnostic server.dll. No original PE32 address binding.
add_subdirectory(../magnum_core ${CMAKE_CURRENT_BINARY_DIR}/magnum_core)
target_link_libraries(sin_slot0_server PRIVATE sin_magnum_core)
target_sources(sin_slot0_server PRIVATE
  server_fixed_difficulty_service.cpp
  ../../src/fixed_difficulty_phase663.cpp
  ../../src/original_sin_trigger_entities.cpp
  ../../src/fixed_difficulty_trigger_phase663.cpp
  ../../src/original_ar_grenade_runtime.cpp
  ../../src/original_ar_grenade_touch.cpp)
target_include_directories(sin_slot0_server PRIVATE ../../include ../../third_party/research)
add_executable(sin_native_fixed_difficulty_service_test
  test_server_fixed_difficulty_service.cpp
  ../../src/source_bsp_entities.cpp
  ../../src/source_map_runtime.cpp)
target_include_directories(sin_native_fixed_difficulty_service_test PRIVATE ../../include)
target_compile_features(sin_native_fixed_difficulty_service_test PRIVATE cxx_std_17)
add_dependencies(sin_native_fixed_difficulty_service_test sin_slot0_server)
add_test(NAME independent_native_fixed_difficulty_service
  COMMAND sin_native_fixed_difficulty_service_test "$<TARGET_FILE:sin_slot0_server>")

# W1: actual independent Magnum secondary attack + shared ammo service,
# with locally owned clip/reserve/timer state and explicit engine leaves.
add_executable(sin_native_magnum_owned_state_test
  test_native_magnum_owned_state.cpp
  ../../src/original_bullet_target_dispatch.cpp
  ../../src/original_alive_damage.cpp)
target_include_directories(sin_native_magnum_owned_state_test PRIVATE ../../include)
target_compile_features(sin_native_magnum_owned_state_test PRIVATE cxx_std_17)
add_dependencies(sin_native_magnum_owned_state_test sin_slot0_server)
add_test(NAME independent_native_magnum_owned_state
  COMMAND sin_native_magnum_owned_state_test "$<TARGET_FILE:sin_slot0_server>")

# Isolate the shared inventory ownership contract from the full DLL test.
add_executable(sin_magnum_inventory_contract_test test_magnum_inventory_contract.cpp)
target_include_directories(sin_magnum_inventory_contract_test PRIVATE ../../include)
target_compile_features(sin_magnum_inventory_contract_test PRIVATE cxx_std_17)
add_test(NAME independent_magnum_inventory_contract COMMAND sin_magnum_inventory_contract_test)

# Phase691: compare both actual loaded PE32 DLLs' shared ammo metadata.
add_executable(sin_native_ammo_definition_pair_test test_original_ammo_definition_pair.cpp)
target_compile_features(sin_native_ammo_definition_pair_test PRIVATE cxx_std_17)
add_dependencies(sin_native_ammo_definition_pair_test sin_slot0_client sin_slot0_server)
add_dependencies(sin_native_fixed_difficulty_service_test sin_native_ammo_definition_pair_test)
add_test(NAME independent_native_ammo_definition_pair
  COMMAND sin_native_ammo_definition_pair_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

# Phase990: persistent raw scene owner drives actual loaded native ensure.
add_executable(sin_raw_scene_cache_owner_test test_server_raw_scene_cache_owner.cpp)
target_compile_features(sin_raw_scene_cache_owner_test PRIVATE cxx_std_17)
add_dependencies(sin_raw_scene_cache_owner_test sin_slot0_server)
add_test(NAME independent_native_raw_scene_cache_owner
 COMMAND sin_raw_scene_cache_owner_test "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_client_overlay_watchers_test test_native_client_overlay_watchers.cpp)
target_compile_features(sin_client_overlay_watchers_test PRIVATE cxx_std_17)
add_test(NAME independent_client_overlay_watchers_native COMMAND sin_client_overlay_watchers_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_client_overlay_history_test test_native_client_overlay_history.cpp)
target_compile_features(sin_client_overlay_history_test PRIVATE cxx_std_17)
add_test(NAME independent_client_overlay_history_native COMMAND sin_client_overlay_history_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_client_overlay_interpolate_test test_native_client_overlay_interpolate.cpp)
target_compile_features(sin_client_overlay_interpolate_test PRIVATE cxx_std_17)
add_test(NAME independent_client_overlay_interpolate_native COMMAND sin_client_overlay_interpolate_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_client_overlay_pool_test test_native_client_overlay_pool.cpp)
target_compile_features(sin_client_overlay_pool_test PRIVATE cxx_std_17)
add_test(NAME independent_client_overlay_pool_native COMMAND sin_client_overlay_pool_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_client_overlay_entity_test test_native_client_overlay_entity.cpp)
target_compile_features(sin_client_overlay_entity_test PRIVATE cxx_std_17)
add_test(NAME independent_client_overlay_entity_native COMMAND sin_client_overlay_entity_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_client_overlay_events_test test_native_client_overlay_events.cpp)
target_compile_features(sin_client_overlay_events_test PRIVATE cxx_std_17)
add_test(NAME independent_client_overlay_events_native COMMAND sin_client_overlay_events_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_animation_events_test test_native_server_animation_events.cpp)
target_compile_features(sin_server_animation_events_test PRIVATE cxx_std_17)
add_test(NAME independent_server_animation_events_native COMMAND sin_server_animation_events_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_grunt_animation_test test_native_server_grunt_animation.cpp)
target_compile_features(sin_server_grunt_animation_test PRIVATE cxx_std_17)
add_test(NAME independent_server_grunt_animation_native COMMAND sin_server_grunt_animation_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_run_animation_test test_native_server_npc_run_animation.cpp)
target_compile_features(sin_server_npc_run_animation_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_run_animation_native COMMAND sin_server_npc_run_animation_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_sequence_reset_test test_native_server_sequence_reset.cpp)
target_compile_features(sin_server_sequence_reset_test PRIVATE cxx_std_17)
add_test(NAME independent_server_sequence_reset_native COMMAND sin_server_sequence_reset_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_sequence_choice_test test_native_server_sequence_choice.cpp)
target_compile_features(sin_server_sequence_choice_test PRIVATE cxx_std_17)
add_test(NAME independent_server_sequence_choice_native COMMAND sin_server_sequence_choice_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_studio_event_registration_test test_native_server_studio_event_registration.cpp)
target_compile_features(sin_server_studio_event_registration_test PRIVATE cxx_std_17)
add_test(NAME independent_server_studio_event_registration_native COMMAND sin_server_studio_event_registration_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_event_dictionary_test test_native_server_event_dictionary.cpp)
target_compile_features(sin_server_event_dictionary_test PRIVATE cxx_std_17)
add_test(NAME independent_server_event_dictionary_native COMMAND sin_server_event_dictionary_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_activity_dictionary_test test_native_server_activity_dictionary.cpp)
target_compile_features(sin_server_activity_dictionary_test PRIVATE cxx_std_17)
add_test(NAME independent_server_activity_dictionary_native COMMAND sin_server_activity_dictionary_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_activity_metadata_test test_native_server_activity_metadata.cpp)
target_compile_features(sin_server_activity_metadata_test PRIVATE cxx_std_17)
add_test(NAME independent_server_activity_metadata_native COMMAND sin_server_activity_metadata_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_activity_translate_test test_native_server_activity_translate.cpp)
target_compile_features(sin_server_activity_translate_test PRIVATE cxx_std_17)
add_test(NAME independent_server_activity_translate_native COMMAND sin_server_activity_translate_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_activity_assignment_test test_native_server_activity_assignment.cpp)
target_compile_features(sin_server_activity_assignment_test PRIVATE cxx_std_17)
add_test(NAME independent_server_activity_assignment_native COMMAND sin_server_activity_assignment_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_activity_transition_test test_native_server_activity_transition.cpp)
target_compile_features(sin_server_activity_transition_test PRIVATE cxx_std_17)
add_test(NAME independent_server_activity_transition_native COMMAND sin_server_activity_transition_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_animation_tick_test test_native_server_animation_tick.cpp)
target_compile_features(sin_server_animation_tick_test PRIVATE cxx_std_17)
add_test(NAME independent_server_animation_tick_native COMMAND sin_server_animation_tick_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_weapon_activity_test test_native_server_weapon_activity.cpp)
target_compile_features(sin_server_weapon_activity_test PRIVATE cxx_std_17)
add_test(NAME independent_server_weapon_activity_native COMMAND sin_server_weapon_activity_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_inherited_activity_test test_native_server_inherited_activity.cpp)
target_compile_features(sin_server_inherited_activity_test PRIVATE cxx_std_17)
add_test(NAME independent_server_inherited_activity_native COMMAND sin_server_inherited_activity_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_weapon_animation_test test_native_server_weapon_animation.cpp)
target_compile_features(sin_server_weapon_animation_test PRIVATE cxx_std_17)
add_test(NAME independent_server_weapon_animation_native COMMAND sin_server_weapon_animation_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_base_animation_frame_test test_native_server_base_animation_frame.cpp)
target_compile_features(sin_server_base_animation_frame_test PRIVATE cxx_std_17)
add_test(NAME independent_server_base_animation_frame_native COMMAND sin_server_base_animation_frame_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_weapon_post_frame_test test_native_server_weapon_post_frame.cpp)
target_compile_features(sin_server_weapon_post_frame_test PRIVATE cxx_std_17)
add_test(NAME independent_server_weapon_post_frame_native COMMAND sin_server_weapon_post_frame_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_weapon_runtime_test test_native_server_npc_weapon_runtime.cpp)
target_compile_features(sin_server_npc_weapon_runtime_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_weapon_runtime_native COMMAND sin_server_npc_weapon_runtime_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_weapon_event_sound_test test_native_server_weapon_event_sound.cpp)
target_compile_features(sin_server_weapon_event_sound_test PRIVATE cxx_std_17)
add_test(NAME independent_server_weapon_event_sound_native COMMAND sin_server_weapon_event_sound_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_weapon_event_route_test test_native_server_weapon_event_route.cpp)
target_compile_features(sin_server_weapon_event_route_test PRIVATE cxx_std_17)
add_test(NAME independent_server_weapon_event_route_native COMMAND sin_server_weapon_event_route_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_weapon_script_view_test test_native_server_weapon_script_view.cpp)
target_compile_features(sin_server_weapon_script_view_test PRIVATE cxx_std_17)
add_test(NAME independent_server_weapon_script_view_native COMMAND sin_server_weapon_script_view_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_condition_test test_native_server_npc_condition.cpp)
target_compile_features(sin_server_npc_condition_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_condition_native COMMAND sin_server_npc_condition_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_reload_services_test test_native_server_npc_reload_services.cpp)
target_compile_features(sin_server_npc_reload_services_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_reload_services_native COMMAND sin_server_npc_reload_services_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_schedule_state_test test_native_server_npc_schedule_state.cpp)
target_compile_features(sin_server_npc_schedule_state_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_schedule_state_native COMMAND sin_server_npc_schedule_state_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_behavior_selection_test test_native_server_npc_behavior_selection.cpp)
target_compile_features(sin_server_npc_behavior_selection_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_behavior_selection_native COMMAND sin_server_npc_behavior_selection_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_grunt_schedule_selector_test test_native_server_grunt_schedule_selector.cpp)
target_compile_features(sin_server_grunt_schedule_selector_test PRIVATE cxx_std_17)
add_test(NAME independent_server_grunt_schedule_selector_native COMMAND sin_server_grunt_schedule_selector_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_schedule_validity_test test_native_server_npc_schedule_validity.cpp)
target_compile_features(sin_server_npc_schedule_validity_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_schedule_validity_native COMMAND sin_server_npc_schedule_validity_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_state_reconsider_test test_native_server_npc_state_reconsider.cpp)
target_compile_features(sin_server_npc_state_reconsider_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_state_reconsider_native COMMAND sin_server_npc_state_reconsider_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

# Original bytes are never required in public CI. The owner can supply an authenticated server.dll.
add_executable(sin_server_npc_cone_distance_audit test_original_npc_cone_distance.cpp)
target_compile_features(sin_server_npc_cone_distance_audit PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_cone_distance_math COMMAND sin_server_npc_cone_distance_audit --self-test)

# Optional owner original ammo differential; CI runs only the reconstructed DLL matrix.
add_executable(sin_server_npc_weapon_ammo_audit test_original_npc_weapon_ammo.cpp)
target_compile_features(sin_server_npc_weapon_ammo_audit PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_weapon_ammo_matrix COMMAND sin_server_npc_weapon_ammo_audit --self-test "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_weapon_melee_audit test_original_npc_weapon_melee.cpp)
target_compile_features(sin_server_npc_weapon_melee_audit PRIVATE cxx_std_17)
set_target_properties(sin_server_npc_weapon_ammo_audit sin_server_npc_weapon_melee_audit PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
add_test(NAME independent_server_npc_weapon_melee_matrix COMMAND sin_server_npc_weapon_melee_audit --self-test "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_schedule_resolution_test test_native_server_npc_schedule_resolution.cpp)
target_compile_features(sin_server_npc_schedule_resolution_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_schedule_resolution_native COMMAND sin_server_npc_schedule_resolution_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_schedule_maintenance_test test_native_server_npc_schedule_maintenance.cpp)
target_compile_features(sin_server_npc_schedule_maintenance_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_schedule_maintenance_native COMMAND sin_server_npc_schedule_maintenance_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_task_lifecycle_test test_native_server_npc_task_lifecycle.cpp)
target_compile_features(sin_server_npc_task_lifecycle_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_task_lifecycle_native COMMAND sin_server_npc_task_lifecycle_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_grunt_task_dispatch_test test_native_server_grunt_task_dispatch.cpp)
target_compile_features(sin_server_grunt_task_dispatch_test PRIVATE cxx_std_17)
add_test(NAME independent_server_grunt_task_dispatch_native COMMAND sin_server_grunt_task_dispatch_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_jetpack_task_test test_native_server_jetpack_task.cpp)
target_compile_features(sin_server_jetpack_task_test PRIVATE cxx_std_17)
add_test(NAME independent_server_jetpack_task_native COMMAND sin_server_jetpack_task_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_elite_task_test test_native_server_elite_task.cpp)
target_compile_features(sin_server_elite_task_test PRIVATE cxx_std_17)
add_test(NAME independent_server_elite_task_native COMMAND sin_server_elite_task_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_jetpack_selector_test test_native_server_jetpack_schedule_selector.cpp)
target_compile_features(sin_server_jetpack_selector_test PRIVATE cxx_std_17)
add_test(NAME independent_server_jetpack_selector_native COMMAND sin_server_jetpack_selector_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_special_schedule_test test_native_server_npc_special_schedule.cpp)
target_compile_features(sin_server_npc_special_schedule_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_special_schedule_native COMMAND sin_server_npc_special_schedule_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_class_schedule_translation_test test_native_server_npc_class_schedule_translation.cpp)
target_compile_features(sin_server_npc_class_schedule_translation_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_class_schedule_translation_native COMMAND sin_server_npc_class_schedule_translation_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_inherited_schedule_test test_native_server_npc_inherited_schedule.cpp)
target_compile_features(sin_server_npc_inherited_schedule_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_inherited_schedule_native COMMAND sin_server_npc_inherited_schedule_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_schedule_catalog_test test_native_server_npc_schedule_catalog.cpp)
target_compile_features(sin_server_npc_schedule_catalog_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_schedule_catalog_native COMMAND sin_server_npc_schedule_catalog_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_schedule_image_test test_native_server_npc_schedule_image.cpp)
target_compile_features(sin_server_npc_schedule_image_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_schedule_image_native COMMAND sin_server_npc_schedule_image_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_grunt_combat_task_test test_native_server_grunt_combat_task.cpp)
target_compile_features(sin_server_grunt_combat_task_test PRIVATE cxx_std_17)
add_test(NAME independent_server_grunt_combat_task_native COMMAND sin_server_grunt_combat_task_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_grunt_injury_task_test test_native_server_grunt_injury_task.cpp)
target_compile_features(sin_server_grunt_injury_task_test PRIVATE cxx_std_17)
add_test(NAME independent_server_grunt_injury_task_native COMMAND sin_server_grunt_injury_task_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_grunt_helper_task_test test_native_server_grunt_helper_task.cpp)
target_compile_features(sin_server_grunt_helper_task_test PRIVATE cxx_std_17)
add_test(NAME independent_server_grunt_helper_task_native COMMAND sin_server_grunt_helper_task_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_shared_task_test test_native_server_npc_shared_task.cpp)
target_compile_features(sin_server_npc_shared_task_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_shared_task_native COMMAND sin_server_npc_shared_task_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_npc_shared_attack_test test_native_server_npc_shared_attack.cpp)
target_compile_features(sin_server_npc_shared_attack_test PRIVATE cxx_std_17)
add_test(NAME independent_server_npc_shared_attack_native COMMAND sin_server_npc_shared_attack_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_dynamic_resupply_test test_native_server_dynamic_resupply.cpp)
target_compile_features(sin_server_dynamic_resupply_test PRIVATE cxx_std_17)
add_test(NAME independent_server_dynamic_resupply_native COMMAND sin_server_dynamic_resupply_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_game_frame_test test_native_server_game_frame.cpp)
target_compile_features(sin_server_game_frame_test PRIVATE cxx_std_17)
add_test(NAME independent_server_game_frame_native COMMAND sin_server_game_frame_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_startup_test test_native_server_startup.cpp)
target_compile_features(sin_server_startup_test PRIVATE cxx_std_17)
add_test(NAME independent_server_startup_native COMMAND sin_server_startup_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_level_test test_native_server_level.cpp)
target_compile_features(sin_server_level_test PRIVATE cxx_std_17)
add_test(NAME independent_server_level_native COMMAND sin_server_level_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_map_entity_test test_native_server_map_entity.cpp)
target_compile_features(sin_server_map_entity_test PRIVATE cxx_std_17)
add_test(NAME independent_server_map_entity_native COMMAND sin_server_map_entity_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_policy_test test_native_server_recombinant_policy.cpp)
target_compile_features(sin_server_recombinant_policy_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_policy_native COMMAND sin_server_recombinant_policy_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_decision_test test_native_server_recombinant_decision.cpp)
target_compile_features(sin_server_recombinant_decision_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_decision_native COMMAND sin_server_recombinant_decision_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_damage_test test_native_server_recombinant_damage.cpp)
target_compile_features(sin_server_recombinant_damage_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_damage_native COMMAND sin_server_recombinant_damage_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_preschedule_test test_native_server_recombinant_preschedule.cpp)
target_compile_features(sin_server_recombinant_preschedule_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_preschedule_native COMMAND sin_server_recombinant_preschedule_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_minor_test test_native_server_recombinant_minor.cpp)
target_compile_features(sin_server_recombinant_minor_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_minor_native COMMAND sin_server_recombinant_minor_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_minor_touch_test test_native_server_recombinant_minor_touch.cpp)
target_compile_features(sin_server_recombinant_minor_touch_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_minor_touch_native COMMAND sin_server_recombinant_minor_touch_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_task_test test_native_server_recombinant_task.cpp)
target_compile_features(sin_server_recombinant_task_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_task_native COMMAND sin_server_recombinant_task_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_minor_task_test test_native_server_recombinant_minor_task.cpp)
target_compile_features(sin_server_recombinant_minor_task_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_minor_task_native COMMAND sin_server_recombinant_minor_task_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_launch_test test_native_server_recombinant_launch.cpp)
target_compile_features(sin_server_recombinant_launch_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_launch_native COMMAND sin_server_recombinant_launch_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_dispatch_test test_native_server_recombinant_dispatch.cpp)
target_compile_features(sin_server_recombinant_dispatch_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_dispatch_native COMMAND sin_server_recombinant_dispatch_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_schedule_test test_native_server_recombinant_schedule.cpp)
target_compile_features(sin_server_recombinant_schedule_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_schedule_native COMMAND sin_server_recombinant_schedule_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_session_test test_native_server_recombinant_session.cpp)
target_compile_features(sin_server_recombinant_session_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_session_native COMMAND sin_server_recombinant_session_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_registration_test test_native_server_recombinant_registration.cpp)
target_compile_features(sin_server_recombinant_registration_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_registration_native COMMAND sin_server_recombinant_registration_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_events_test test_native_server_recombinant_events.cpp)
target_compile_features(sin_server_recombinant_events_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_events_native COMMAND sin_server_recombinant_events_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_major_events_test test_native_server_recombinant_major_events.cpp)
target_compile_features(sin_server_recombinant_major_events_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_major_events_native COMMAND sin_server_recombinant_major_events_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_spit_test test_native_server_recombinant_spit.cpp)
target_compile_features(sin_server_recombinant_spit_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_spit_native COMMAND sin_server_recombinant_spit_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_attack_gate_test test_native_server_recombinant_attack_gate.cpp)
target_compile_features(sin_server_recombinant_attack_gate_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_attack_gate_native COMMAND sin_server_recombinant_attack_gate_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_airborne_test test_native_server_recombinant_airborne.cpp)
target_compile_features(sin_server_recombinant_airborne_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_airborne_native COMMAND sin_server_recombinant_airborne_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_mutant_spit_entity_test test_native_server_mutant_spit_entity.cpp)
target_compile_features(sin_server_mutant_spit_entity_test PRIVATE cxx_std_17)
add_test(NAME independent_server_mutant_spit_entity_native COMMAND sin_server_mutant_spit_entity_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_pounce_test test_native_server_recombinant_pounce.cpp)
target_compile_features(sin_server_recombinant_pounce_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_pounce_native COMMAND sin_server_recombinant_pounce_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_melee_test test_native_server_recombinant_melee.cpp)
target_compile_features(sin_server_recombinant_melee_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_melee_native COMMAND sin_server_recombinant_melee_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_event_session_test test_native_server_recombinant_event_session.cpp)
target_compile_features(sin_server_recombinant_event_session_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_event_session_native COMMAND sin_server_recombinant_event_session_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_major_event_session_test test_native_server_recombinant_major_event_session.cpp)
target_compile_features(sin_server_recombinant_major_event_session_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_major_event_session_native COMMAND sin_server_recombinant_major_event_session_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_activity_transition_test test_native_server_recombinant_activity_transition.cpp)
target_compile_features(sin_server_recombinant_activity_transition_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_activity_transition_native COMMAND sin_server_recombinant_activity_transition_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_recombinant_minor_damage_gate_test test_native_server_recombinant_minor_damage_gate.cpp)
target_compile_features(sin_server_recombinant_minor_damage_gate_test PRIVATE cxx_std_17)
add_test(NAME independent_server_recombinant_minor_damage_gate_native COMMAND sin_server_recombinant_minor_damage_gate_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")

add_executable(sin_server_grenade_spit_detonation_test test_native_server_grenade_spit_detonation.cpp)
target_compile_features(sin_server_grenade_spit_detonation_test PRIVATE cxx_std_17)
add_test(NAME independent_server_grenade_spit_detonation_native COMMAND sin_server_grenade_spit_detonation_test "$<TARGET_FILE:sin_slot0_client>" "$<TARGET_FILE:sin_slot0_server>")


# Phase 1656: prior original phases 226/228/229/230/231 cross-checked as a
# separate nine-virtual secondary client entity interface at owner+0x10014.
# Owner-only SHA gate audits genuine PE32 off-CI. Public CI uses only invented
# vtable-pointer windows; the C++ test calls only its own MSVC x86 vftables.
# It does NOT enable VClientEntityList003 in the replacement client factory.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_entitylist_secondary_9slot_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_entitylist_secondary_abi.py"
      --self-test)
endif()
add_executable(sin_original_client_entitylist_secondary_abi_test
  test_original_client_entitylist_secondary_abi.cpp)
target_compile_features(sin_original_client_entitylist_secondary_abi_test PRIVATE cxx_std_17)
add_test(NAME independent_original_client_entitylist_secondary_9slot_native_abi
  COMMAND sin_original_client_entitylist_secondary_abi_test)


# Phase 1656: test the exact read-only owner probe against fabricated
# independent PE32 pointer records. No original DLLs loaded in CI.
add_executable(sin_original_client_entitylist_readonly_snapshot_test
  test_original_client_entitylist_readonly_snapshot.cpp)
target_compile_features(sin_original_client_entitylist_readonly_snapshot_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_entitylist_owner_readonly_snapshot_native
  COMMAND sin_original_client_entitylist_readonly_snapshot_test)


# Phase 1657: a host-owned, original-free nine-method IClientEntityList
# reader using the verified Source 2006 PE32 slot ordering. The fixture
# dispatches all nine real MSVC x86 virtuals, but never exposes them as a
# retail CreateInterface registration or borrows original engine entities.
add_executable(sin_client_entitylist_nine_method_bounded_reads_test
  test_native_client_entitylist_bounded_reads.cpp)
target_compile_features(sin_client_entitylist_nine_method_bounded_reads_test
  PRIVATE cxx_std_17)
add_test(NAME independent_client_entitylist_nine_method_bounded_reads_native
  COMMAND sin_client_entitylist_nine_method_bounded_reads_test)


# Phase 1657: four original client entity-list singleton startup counters,
# observed read-only after SHA-gated original DllMain in owner mode.
# CI uses ONLY invented DWORD memory and bounds/failure mutations.
add_executable(sin_original_client_entitylist_startup_state_test
  test_original_client_entitylist_state_snapshot.cpp)
target_compile_features(sin_original_client_entitylist_startup_state_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_entitylist_startup_state_snapshot_native
  COMMAND sin_original_client_entitylist_startup_state_test)


# Phase 1658: SHA-authenticated original VClientPrediction001 23-slot PE32
# vtable and the REAL engine's prediction-before-entitylist startup callsite.
# Public CI only runs invented x86/windows and fake-memory tests.
# The separate owner-live factory diagnostic remains explicit/off-by-default
# and may run original DllMain only under the disposable-copy owner guard.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_prediction23_abi_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_prediction23_abi.py"
      --self-test)
endif()
add_executable(sin_original_client_prediction23_init_abi_test
  test_original_client_prediction23_init_abi.cpp)
target_compile_features(sin_original_client_prediction23_init_abi_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_prediction23_init_native_abi
  COMMAND sin_original_client_prediction23_init_abi_test)

add_executable(sin_original_client_prediction23_readonly_snapshot_test
  test_original_client_prediction23_readonly_snapshot.cpp)
target_compile_features(sin_original_client_prediction23_readonly_snapshot_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_prediction23_readonly_snapshot_native
  COMMAND sin_original_client_prediction23_readonly_snapshot_test)


# Phase1658: direct source-authenticated cl_predict ConVar m_pParent
# (+0x18) and m_nValue (+0x2C) startup-state readback. Public CI uses
# fabricated 32-bit DWORD memory; no original DLL or virtuals invoked.
add_executable(sin_original_cl_predict_convar_readonly_snapshot_test
  test_original_client_prediction_convar_readonly_snapshot.cpp)
target_compile_features(sin_original_cl_predict_convar_readonly_snapshot_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_cl_predict_convar_readonly_snapshot_native
  COMMAND sin_original_cl_predict_convar_readonly_snapshot_test)


# Phase1659: authenticated retail CPrediction slots8/13 host-side scalar
# and out-pointer 3-DWORD vector reads. The native fixture owns all data,
# never invokes original game code or registers VClientPrediction001.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_prediction_host_view_abi_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_prediction_view_readers.py"
      --self-test)
endif()
add_executable(sin_original_client_prediction_host_view_slots_test
  test_original_client_prediction_host_view_slots.cpp)
target_compile_features(sin_original_client_prediction_host_view_slots_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_prediction_host_view_slots8_13_native
  COMMAND sin_original_client_prediction_host_view_slots_test)


# Phase1660: post-DllMain exact local C_BasePlayer pointer and its
# source-authenticated prediction scalar/view offsets. Read-only,
# no original vcall, fake-memory-only in public CI; first normal
# owner-DllMain snapshot has no current local player.
add_executable(sin_original_client_local_player_readonly_snapshot_test
  test_original_client_local_player_readonly_snapshot.cpp)
target_compile_features(sin_original_client_local_player_readonly_snapshot_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_local_player_readonly_snapshot_native
  COMMAND sin_original_client_local_player_readonly_snapshot_test)


# Phase1661: exact-original SHA-authenticated CPrediction slots9-12
# C_BasePlayer virtual return/send and mirrored triple-DWORD callbacks.
# Public CI uses only invented x86 opcode windows and owned C++ mocks.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_prediction_player_orientation_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_prediction_player_orientation_slots.py"
      --self-test)
endif()
add_executable(sin_original_client_prediction_player_orientation_slots_test
  test_original_client_prediction_player_orientation_slots.cpp)
target_compile_features(sin_original_client_prediction_player_orientation_slots_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_prediction_player_orientation_slots_native
  COMMAND sin_original_client_prediction_player_orientation_slots_test)


# Phase1662: exact original C_BasePlayer primary-vtable orientation
# slots57-60 and 23-slot prediction -> 61-slot player original-free
# x86 call chain, x87 float comparison, dirty/mirror/notify ordering.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_cbaseplayer_orientation_61_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_cbaseplayer_orientation_native_methods.py"
      --self-test)
endif()
add_executable(sin_original_client_player_orientation_61_chain_test
  test_original_client_player_orientation_61_chain.cpp)
target_compile_features(sin_original_client_player_orientation_61_chain_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_player_orientation_61_chain_native
  COMMAND sin_original_client_player_orientation_61_chain_test)


# Phase1663: original CPrediction vtable slot14 guarded current-player
# view writer and previous slot13 OUT getter share player+0xF04
# through original-free owned memory. No original DLL/engine is loaded.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_view_setter_slot14_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_view_setter_slot14.py"
      --self-test)
endif()
add_executable(sin_original_prediction_view_setter_slot14_test
  test_original_client_prediction_view_setter_slot14.cpp)
target_compile_features(sin_original_prediction_view_setter_slot14_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_prediction_view_setter_slot14_native
  COMMAND sin_original_prediction_view_setter_slot14_test)


# Phase1664: original SHA-authenticated CPrediction::Update
# slot3 four-arg RET16, 11 DWORD pointer-backed scoped work buffer,
# virtual slot22 boundary and restore after opaque callback.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_update_slot3_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_update_slot3_scratch.py"
      --self-test)
endif()
add_executable(sin_original_prediction_update_slot3_scratch_test
  test_original_client_prediction_update_slot3_scratch.cpp)
target_compile_features(sin_original_prediction_update_slot3_scratch_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_prediction_update_slot3_scratch_native
  COMMAND sin_original_prediction_update_slot3_scratch_test)


# Phase1665: authentic original 2006 CPrediction slots4/5 packet
# entity lifecycle; original-free SHA audit and actual Win32 x86
# two-argument PRE RET8 / zero-argument POST RET0 ABI regressions.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_packet_entity_pair_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_packet_entity_pair.py"
      --self-test)
endif()
add_executable(sin_original_prediction_packet_entity_pair_test
  test_original_client_prediction_packet_entity_pair.cpp)
target_compile_features(sin_original_prediction_packet_entity_pair_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_prediction_packet_pair_native
  COMMAND sin_original_prediction_packet_entity_pair_test)


# Phase1666: original CPrediction disabled-cl_predict direct fallback
# 0x24195720, native backward client entity cleanup and two counters.
# Tests only synthetic owned entities/vtables and original SHA witnesses.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_disabled_shutdown_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_disabled_fallback.py"
      --self-test)
endif()
add_executable(sin_original_prediction_disabled_shutdown_test
  test_original_prediction_disabled_shutdown.cpp)
target_compile_features(sin_original_prediction_disabled_shutdown_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_prediction_disabled_shutdown_native
  COMMAND sin_original_prediction_disabled_shutdown_test)


# Phase1667: exact original C_BaseEntity 0x240CA9F0 predictable
# cleanup, handle+0xB4, flag+0x2E8 and 18-slot virtual callback +0x44.
# Connect a host-owned instance to Phase1666 reverse entity fallback.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_predictable_entity_teardown_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_predictable_entity_teardown.py"
      --self-test)
endif()
add_executable(sin_original_predictable_entity_teardown_test
  test_original_predictable_entity_teardown.cpp)
target_compile_features(sin_original_predictable_entity_teardown_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_predictable_entity_teardown_native
  COMMAND sin_original_predictable_entity_teardown_test)


# Phase1668: original client SHA pinned 1039-byte CPrediction
# PostNetworkDataReceived slot6. A separate original-free native MSVC
# x86 test exercises ONLY the entry/predictable reconciliation prefix;
# later retail debug/correction branches are intentionally OPAQUE.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_postnetwork_slot6_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_postnetwork_slot6.py"
      --self-test)
endif()
add_executable(sin_original_prediction_postnetwork_slot6_test
  test_original_client_prediction_postnetwork_slot6.cpp)
target_compile_features(sin_original_prediction_postnetwork_slot6_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_prediction_postnetwork_slot6_native
  COMMAND sin_original_prediction_postnetwork_slot6_test)


# Phase1669: original 192B C_BaseEntity PostNetworkDataReceived
# callee 0x240C6900, 90-slot history ring and primary vcall +0x40
# with opaque native comparison count. All public tests are
# original-free synthetic; real MSVC x86 nested vtable calls only.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_entity_compare_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_entity_compare.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_entity_compare_chain_test
  test_original_postnetwork_entity_compare_chain.cpp)
target_compile_features(sin_original_postnetwork_entity_compare_chain_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_entity_compare_chain_native
  COMMAND sin_original_postnetwork_entity_compare_chain_test)


# Phase1670: exact original 104B PostNetwork ten-arg comparison
# context initializer and 71B 3-arg result/counter wrapper.
# Public source-only SHA audit and actual Win32 x86 original-free
# RET40/RET12 ABI and opaque child-call ordering regressions.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_compare_helpers_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_compare_helpers.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_compare_helpers_test
  test_original_postnetwork_compare_helpers.cpp)
target_compile_features(sin_original_postnetwork_compare_helpers_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_compare_helpers_native
  COMMAND sin_original_postnetwork_compare_helpers_test)


# Phase1671: original 139B nonvirtual diagnostic gate
# __thiscall three DWORD RET12 and 65B linked-list finalizer
# two DWORD RET8. Public CI uses only original-free invented
# callback functions and SHA-gated sparse Python audit.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_diagnostic_core_finalizer_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_diagnostic_core_finalizer.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_diagnostic_core_finalizer_test
  test_original_postnetwork_diagnostic_core_finalizer.cpp)
target_compile_features(sin_original_postnetwork_diagnostic_core_finalizer_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_diagnostic_core_finalizer_native
  COMMAND sin_original_postnetwork_diagnostic_core_finalizer_test)


# Phase1672: original 1036-byte typed PostNetwork per-node dispatch,
# source whole-native SHA, 13-entry HIGHLOW jump table, 27-byte
# type aliases, four-native-DWORD __thiscall RET16/0x34 record stride.
# Every specialized comparison case is injected OPAQUE, and all
# public CI tests use invented original-free native Win32 x86 objects.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_type_switch_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_type_dispatch_13case.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_type_switch_test
  test_original_postnetwork_type_switch.cpp)
target_compile_features(sin_original_postnetwork_type_switch_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_type_switch_native
  COMMAND sin_original_postnetwork_type_switch_test)


# Phase1673: original 56-byte native PostNetwork byte comparison
# 0x24197A90, authentic source REPZ CMPSB this+0x14 and
# record+0x13 gate, two case8/case9 direct callsites, real
# MSVC x86 RET12 native helper. Test nested native finalizer
# RET8 -> typed dispatcher RET16 -> source compare RET12.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_case8_case9_bytecmp_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_case8_case9_bytecmp.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_case8_case9_bytecmp_test
  test_original_postnetwork_case8_case9_bytecmp.cpp)
target_compile_features(sin_original_postnetwork_case8_case9_bytecmp_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_case8_case9_bytecmp_native
  COMMAND sin_original_postnetwork_case8_case9_bytecmp_test)


# Phase1674: authentic ORIGINAL case8/case9 inline conditional copy
# regions in 1036B PostNetwork typed dispatcher, this+0x2C
# correction gate and (EAX!=1) REP MOVSD/REP MOVSB RIGHT->LEFT.
# Two original SHA-bounded regions, NOT two new retail functions;
# all x86 native and Python audits are original-free synthetic.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_case8_case9_copy_fixup_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_case8_case9_copy_fixup.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_case8_case9_copy_fixup_test
  test_original_postnetwork_case8_case9_copy_fixup.cpp)
target_compile_features(sin_original_postnetwork_case8_case9_copy_fixup_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_case8_case9_copy_fixup_native
  COMMAND sin_original_postnetwork_case8_case9_copy_fixup_test)


# Phase1675: original complete 30B binary and 33B signed-short
# PostNetwork case diagnostic formatter gates 0x24198360/0x24198380,
# authentic this+0x34 versus this+0x18 and four-arg RET16.
# All original-free native Win32 x86 tests use safe synthetic
# format callbacks, never original engine string routines.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_scalar_formatters_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_scalar_formatters.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_scalar_formatters_test
  test_original_postnetwork_scalar_formatters.cpp)
target_compile_features(sin_original_postnetwork_scalar_formatters_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_scalar_formatters_native
  COMMAND sin_original_postnetwork_scalar_formatters_test)


# Phase1676: compose the independently original-SHA-reviewed type7
# signed-short compare, conditional word copy and diagnostics model
# (Phase218) with Phase1672 MSVC x86 typed dispatcher and Phase1675
# native RET16 selected-record short preview. This is original-free
# integration coverage, NOT newly reverse-engineered original bytes.
add_executable(sin_original_postnetwork_type7_integrated_test
  test_original_postnetwork_type7_integrated.cpp)
target_compile_features(sin_original_postnetwork_type7_integrated_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_postnetwork_type7_integrated_test
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../include")
add_test(NAME independent_original_postnetwork_type7_integrated_native
  COMMAND sin_original_postnetwork_type7_integrated_test)


# Phase1677: original-free native type8 (integer N-byte) and type9
# (binary 4*N-byte) full source-ordered reconciliation integration:
# native MSVC x86 RET12 compare, inline correction, prior Phase217
# portable diagnostic model and native RET16 selected preview.
# No original retail engine code executed by tests.
add_executable(sin_original_postnetwork_case8_case9_integrated_test
  test_original_postnetwork_case8_case9_integrated.cpp)
target_compile_features(sin_original_postnetwork_case8_case9_integrated_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_postnetwork_case8_case9_integrated_test
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../include")
add_test(NAME independent_original_postnetwork_case8_case9_integrated_native
  COMMAND sin_original_postnetwork_case8_case9_integrated_test)


# Phase1678: SHA-authenticated original 93-byte 0x24197FE0
# CDECL RET0 formatter. Native original-free Win32 x86 verifies
# nested RET16 -> CDECL stack and safe synthetic Q_vsnprintf/Msg
# callback, original this+0x38 and selected record+0x04 identity.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_cdecl_msg_formatter_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_cdecl_msg_formatter.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_cdecl_msg_formatter_test
  test_original_postnetwork_cdecl_msg_formatter.cpp)
target_compile_features(sin_original_postnetwork_cdecl_msg_formatter_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_cdecl_msg_formatter_native
  COMMAND sin_original_postnetwork_cdecl_msg_formatter_test)


# Phase1679: new original-retail complete 121B CDECL record-name
# lookup at 0x24197ED0. Native synthetic test wires the lookup
# result directly to this+0x34 selected-record diagnostics and
# original-free RET16 typed dispatcher/RET16 scalar/cdecl Msg path.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_record_name_lookup_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_record_name_lookup.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_record_name_lookup_test
  test_original_postnetwork_record_name_lookup.cpp)
target_compile_features(sin_original_postnetwork_record_name_lookup_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_record_name_lookup_native
  COMMAND sin_original_postnetwork_record_name_lookup_test)


# Phase1680: whole-SHA original 121B CDECL preflight at 0x24197F50,
# source original node+0x10 visit flag, record+0x12 flag0x80,
# recursive type10 and conditional record+0x28 alias resolution
# through Phase1679; native original-free typed dispatch readback.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_preflight_alias_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_preflight_alias.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_preflight_alias_test
  test_original_postnetwork_preflight_alias.cpp)
target_compile_features(sin_original_postnetwork_preflight_alias_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_preflight_alias_native
  COMMAND sin_original_postnetwork_preflight_alias_test)


# Phase1681: original 67-byte locale-gated CDECL name comparator
# 0x2425F81B and its original 78-byte ASCII-fast tail target
# 0x24261C60. Owner-original SHA/relocation/rel32 audit plus
# actual Win32 x86 native two-arg CDECL path into the existing
# recursive name finder, alias preflight and selected record.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_postnetwork_casefold_comparator_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_postnetwork_casefold_comparator.py"
      --self-test)
endif()
add_executable(sin_original_postnetwork_casefold_comparator_test
  test_original_postnetwork_casefold_comparator.cpp)
target_compile_features(sin_original_postnetwork_casefold_comparator_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_postnetwork_casefold_comparator_native
  COMMAND sin_original_postnetwork_casefold_comparator_test)


# Phase1682: SHA-authenticated original CPrediction slot6 1039B
# tail 0x2419646B..0x241964A4 transition. Test-only opt-in,
# actual native MSVC x86 vtable slot6 RET4 state transitions,
# original-free opaque reenable callback; no retail game execution.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_postnetwork_tail_transition_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_postnetwork_tail_transition.py"
      --self-test)
endif()
add_executable(sin_original_prediction_postnetwork_tail_transition_test
  test_original_prediction_postnetwork_tail_transition.cpp)
target_compile_features(sin_original_prediction_postnetwork_tail_transition_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_prediction_postnetwork_tail_transition_native
  COMMAND sin_original_prediction_postnetwork_tail_transition_test)


# Phase1683: original 110B CPrediction ReinitPredictables helper
# __thiscall no-args RET0, invoked during Phase1682 native slot6
# disabled->enabled tail before prediction-state reset. Entire
# owner-original SHA and callsites pinned, game engine callbacks
# replaced with owned synthetic indexed registry and Count/Msg.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_reinit_predictables_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_reinit_predictables.py"
      --self-test)
endif()
add_executable(sin_original_prediction_reinit_predictables_test
  test_original_prediction_reinit_predictables.cpp)
target_compile_features(sin_original_prediction_reinit_predictables_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_prediction_reinit_predictables_native
  COMMAND sin_original_prediction_reinit_predictables_test)


# Phase1684: complete original client.dll 126B entity reinit guard
# __thiscall single-pointer RET4, plus complete 7B/8B embedded
# state helpers. Tests the source-cl_predict/global-mode/two
# virtual gates, field+0xC0 latch and +0x454, and native
# CPrediction slot6 RET4 -> batch RET0 -> entity RET4 chain.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_entity_reinit_guard_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_entity_reinit_guard.py"
      --self-test)
endif()
add_executable(sin_original_prediction_entity_reinit_guard_test
  test_original_prediction_entity_reinit_guard.cpp)
target_compile_features(sin_original_prediction_entity_reinit_guard_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_prediction_entity_reinit_guard_native
  COMMAND sin_original_prediction_entity_reinit_guard_test)


# Phase1685: whole original 90B InitPredictable __thiscall noarg
# RET0, exact field+0x2E8 flag +0xB4 handle, five engine call
# boundaries and fixed 90-entry InitPredictable loop. Native
# x86 test composes prediction slot6 RET4 -> batch RET0 ->
# entity guard RET4 -> InitPredictable RET0 with original-free
# synthetic objects and source-gated whole-retail SHA audit.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_prediction_initpredictable_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_prediction_initpredictable.py"
      --self-test)
endif()
add_executable(sin_original_prediction_initpredictable_test
  test_original_prediction_initpredictable.cpp)
target_compile_features(sin_original_prediction_initpredictable_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_prediction_initpredictable_native
  COMMAND sin_original_prediction_initpredictable_test)

# Phase1686: this is NOT another fixture-only prediction helper.
# Load the actual independent shipping client.dll as native PE32,
# call its real CreateInterface("VClient011"), run 21 source-
# authenticated engine factory requests, then opt in to the
# VEngineCvar002-backed VClientPrediction001 factory. Check the
# genuine 23 native vtable entries, original known slot1/2/7/
# 15/16/17 ABI, parent ConVar numeric, session isolation,
# bounded missing/forged pointers and child-process fatal guard.
# Default distribution remains fail-closed and game boot unproven.
add_executable(sin_client_prediction_factory_boundary_test
  test_client_prediction_factory_boundary.cpp)
target_compile_features(sin_client_prediction_factory_boundary_test
  PRIVATE cxx_std_17)
add_dependencies(sin_client_prediction_factory_boundary_test
  sin_slot0_client)
add_test(NAME independent_client_prediction_factory_actual_dll_native
  COMMAND sin_client_prediction_factory_boundary_test
    "$<TARGET_FILE:sin_slot0_client>")
set_tests_properties(
  independent_client_prediction_factory_actual_dll_native
  PROPERTIES TIMEOUT 90)



# Phase1689: independent production PE32 client.dll entity-list
# integration, not the standalone original-free Phase1657 fixture.
# Real LoadLibrary / real CreateInterface / real 21-dependency
# VClient011.Init / native VClientPrediction001 and
# original 9-slot VClientEntityList003 secondary C++ layout at
# +0x10014 with separate 3-slot parent. All actual native
# method calls check MSVC __thiscall ESP callee cleanup and
# source-backed empty array/counter fields. Child-process
# attempts to register entities via PRIMARY virtual slot0
# must terminate rather than conjure original entity ownership.
add_executable(sin_original_client_entitylist_factory_actual_dll_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_entitylist_factory_actual_dll_test
  PRIVATE cxx_std_17)
add_dependencies(sin_original_client_entitylist_factory_actual_dll_test
  sin_slot0_client)
add_test(NAME independent_client_entitylist_factory_actual_dll_native
  COMMAND sin_original_client_entitylist_factory_actual_dll_test
    "$<TARGET_FILE:sin_slot0_client>")
set_tests_properties(
  independent_client_entitylist_factory_actual_dll_native
  PROPERTIES TIMEOUT 90)


# Phase1746: compile a SECOND DLL from the same real slot0.cpp client
# source, but with the one-entity live fixture compile flag. This fixture
# MUST remain outside the shipping bin/ directory. The standard client.dll
# target above continues to abort on ALL primary entity registrations.
# It is not a retail engine interface, a playable DLL or a forwarding proxy.
add_library(sin_slot0_client_phase1746_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1746_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1746_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1)
target_include_directories(sin_slot0_client_phase1746_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1746_fixture PROPERTIES
  OUTPUT_NAME "client_entitylist_fixture_phase1746"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_entitylist_phase1746_actual_dll_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_entitylist_phase1746_actual_dll_test
  PRIVATE cxx_std_17)
add_dependencies(sin_original_client_entitylist_phase1746_actual_dll_test
  sin_slot0_client_phase1746_fixture)
add_test(NAME independent_client_entitylist_live_fixture_phase1746_native
  COMMAND sin_original_client_entitylist_phase1746_actual_dll_test
    "$<TARGET_FILE:sin_slot0_client_phase1746_fixture>"
    --fixture-live-phase1746)
set_tests_properties(independent_client_entitylist_live_fixture_phase1746_native
  PROPERTIES TIMEOUT 90)

# Phase1747: same actual client DLL fixture, with the original 13th
# SpatialPartition001 factory result now retained ONLY in synthetic build.
# Test passes an executable-owned native MSVC x86 interface pointer through
# VClient011.Init; the loaded DLL later calls virtual+4/+8 against it.
# Absolutely no such pointer is persisted in the production client.dll.
add_executable(sin_original_client_entitylist_phase1747_spatial_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_entitylist_phase1747_spatial_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_entitylist_phase1747_spatial_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1)
target_include_directories(sin_original_client_entitylist_phase1747_spatial_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_entitylist_phase1747_spatial_test
  sin_slot0_client_phase1746_fixture)
add_test(NAME independent_client_entitylist_spatial_handoff_phase1747_native
  COMMAND sin_original_client_entitylist_phase1747_spatial_test
    "$<TARGET_FILE:sin_slot0_client_phase1746_fixture>"
    --fixture-spatial-phase1747)
set_tests_properties(independent_client_entitylist_spatial_handoff_phase1747_native
  PROPERTIES TIMEOUT 90)

# Phase1748: exact original CWorld SetRefEHandle (15B virtual+4 RET4)
# and GetRefEHandle (7B virtual+8 RET0) are enabled exclusively in
# the already isolated fixture, never in the published client.dll.
# The same actual DLL's primary entity-list methods now call these
# source virtuals on their one trusted internally owned CWorld object.
add_executable(sin_original_client_entitylist_phase1748_handle_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_entitylist_phase1748_handle_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_entitylist_phase1748_handle_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1)
target_include_directories(sin_original_client_entitylist_phase1748_handle_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_entitylist_phase1748_handle_test
  sin_slot0_client_phase1746_fixture)
add_test(NAME independent_client_entitylist_world_refhandle_phase1748_native
  COMMAND sin_original_client_entitylist_phase1748_handle_test
    "$<TARGET_FILE:sin_slot0_client_phase1746_fixture>"
    --fixture-refhandle-phase1748)
set_tests_properties(independent_client_entitylist_world_refhandle_phase1748_native
  PROPERTIES TIMEOUT 90)

# Phase1749: original source CWorld no-argument virtual getters
# at source primary vtable bytes +0x0C/+0x10/+0x14/+0x18/+0x1C/+0x20.
# Only the separately-built native fixture compiles those leaf methods.
# The ordinary production client.dll stays abort-only for live entities.
add_executable(sin_original_client_entitylist_phase1749_getters_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_entitylist_phase1749_getters_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_entitylist_phase1749_getters_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1)
target_include_directories(sin_original_client_entitylist_phase1749_getters_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_entitylist_phase1749_getters_test
  sin_slot0_client_phase1746_fixture)
add_test(NAME independent_client_entitylist_world_getters_phase1749_native
  COMMAND sin_original_client_entitylist_phase1749_getters_test
    "$<TARGET_FILE:sin_slot0_client_phase1746_fixture>"
    --fixture-world-getters-phase1749)
set_tests_properties(independent_client_entitylist_world_getters_phase1749_native
  PROPERTIES TIMEOUT 90)

# Phase1750: distinct fixture-only DLL whose *primary manager virtuals*
# implement OnAddEntity/OnRemoveEntity callbacks, rather than incorrectly
# doing base registry insertion. Base 4096x16 list insert/removal is
# separately staged via synthetic exports and source CWorld SetRef handle.
# NEVER copy this DLL over the original game client.dll.
add_library(sin_slot0_client_phase1750_manager_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1750_manager_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1750_manager_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1)
target_include_directories(sin_slot0_client_phase1750_manager_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1750_manager_fixture PROPERTIES
  OUTPUT_NAME "client_source_manager_fixture_phase1750"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_manager_phase1750_actual_dll_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_manager_phase1750_actual_dll_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_manager_phase1750_actual_dll_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1)
target_include_directories(sin_original_client_manager_phase1750_actual_dll_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_manager_phase1750_actual_dll_test
  sin_slot0_client_phase1750_manager_fixture)
add_test(NAME independent_client_manager_callbacks_phase1750_actual_dll_native
  COMMAND sin_original_client_manager_phase1750_actual_dll_test
    "$<TARGET_FILE:sin_slot0_client_phase1750_manager_fixture>"
    --fixture-manager-phase1750)
set_tests_properties(independent_client_manager_callbacks_phase1750_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1751: independent bounded source 8B renderable list fixture.
# Unlike Phase1750's synthetic fixed 0x0052 index, this version
# allocates an original-format 16-bit list node, unlinks it, pushes
# it to the free stack and REUSES its index on the second registration.
# This DLL is test-only, NEVER installed over the game client.dll.
add_library(sin_slot0_client_phase1751_render_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1751_render_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1751_render_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1)
target_include_directories(sin_slot0_client_phase1751_render_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1751_render_fixture PROPERTIES
  OUTPUT_NAME "client_render_list_fixture_phase1751"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_manager_phase1751_render_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_manager_phase1751_render_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_manager_phase1751_render_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1)
target_include_directories(sin_original_client_manager_phase1751_render_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_manager_phase1751_render_test
  sin_slot0_client_phase1751_render_fixture)
add_test(NAME independent_client_render_list_phase1751_actual_dll_native
  COMMAND sin_original_client_manager_phase1751_render_test
    "$<TARGET_FILE:sin_slot0_client_phase1751_render_fixture>"
    --fixture-render-list-phase1751)
set_tests_properties(independent_client_render_list_phase1751_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1752: original 116B 8-byte-node capacity growth with actual
# host new(nothrow) reallocations. Separate fixture-only PE32 output.
# Production independent client.dll never sees this host allocator.
add_library(sin_slot0_client_phase1752_growth_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1752_growth_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1752_growth_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1)
target_include_directories(sin_slot0_client_phase1752_growth_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1752_growth_fixture PROPERTIES
  OUTPUT_NAME "client_render_growth_fixture_phase1752"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_manager_phase1752_growth_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_manager_phase1752_growth_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_manager_phase1752_growth_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1)
target_include_directories(sin_original_client_manager_phase1752_growth_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_manager_phase1752_growth_test
  sin_slot0_client_phase1752_growth_fixture)
add_test(NAME independent_client_render_growth_phase1752_actual_dll_native
  COMMAND sin_original_client_manager_phase1752_growth_test
    "$<TARGET_FILE:sin_slot0_client_phase1752_growth_fixture>"
    --fixture-render-growth-phase1752)
set_tests_properties(independent_client_render_growth_phase1752_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1753: original 40B ClientClass network creator and 44B CWorld
# virtual+0x94 native x86 RET8 ABI in isolated fixture-only DLL.
# The original engine-calling 75B initializer stays BLOCKED.
add_library(sin_slot0_client_phase1753_creator_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1753_creator_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1753_creator_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1)
target_include_directories(sin_slot0_client_phase1753_creator_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1753_creator_fixture PROPERTIES
  OUTPUT_NAME "client_class_creator_fixture_phase1753"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_class_phase1753_creator_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_class_phase1753_creator_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_class_phase1753_creator_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1)
target_include_directories(sin_original_client_class_phase1753_creator_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_class_phase1753_creator_test
  sin_slot0_client_phase1753_creator_fixture)
add_test(NAME independent_client_class_creator_phase1753_actual_dll_native
  COMMAND sin_original_client_class_phase1753_creator_test
    "$<TARGET_FILE:sin_slot0_client_phase1753_creator_fixture>"
    --fixture-class-creator-phase1753)
set_tests_properties(independent_client_class_creator_phase1753_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1754: exact 24B original ClientClass .data layout plus
# genuine CWorld+8 IClientNetworkable third vtable source GetClientClass.
# The static source RecvTable at original 0x2433F3FC is NOT ported and
# fixture deliberately stores nullptr: no real game registration.
add_library(sin_slot0_client_phase1754_descriptor_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1754_descriptor_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1754_descriptor_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1)
target_include_directories(sin_slot0_client_phase1754_descriptor_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1754_descriptor_fixture PROPERTIES
  OUTPUT_NAME "client_class_descriptor_fixture_phase1754"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_class_phase1754_descriptor_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_class_phase1754_descriptor_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_class_phase1754_descriptor_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1)
target_include_directories(sin_original_client_class_phase1754_descriptor_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_class_phase1754_descriptor_test
  sin_slot0_client_phase1754_descriptor_fixture)
add_test(NAME independent_client_class_descriptor_phase1754_actual_dll_native
  COMMAND sin_original_client_class_phase1754_descriptor_test
    "$<TARGET_FILE:sin_slot0_client_phase1754_descriptor_fixture>"
    --fixture-class-descriptor-phase1754)
set_tests_properties(independent_client_class_descriptor_phase1754_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1755: complete 342B static DT_World setup and 34B
# RecvTable constructor SOURCE METADATA only. The test DLL exposes
# nine name/owner-offset labels, never actual RecvProp proxies or the
# commercial RecvTable instance; ClientClass.recvTable remains nullptr.
add_library(sin_slot0_client_phase1755_metadata_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1755_metadata_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1755_metadata_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1)
target_include_directories(sin_slot0_client_phase1755_metadata_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1755_metadata_fixture PROPERTIES
  OUTPUT_NAME "client_world_recvtable_metadata_phase1755"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_world_phase1755_metadata_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_world_phase1755_metadata_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_world_phase1755_metadata_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1)
target_include_directories(sin_original_client_world_phase1755_metadata_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_world_phase1755_metadata_test
  sin_slot0_client_phase1755_metadata_fixture)
add_test(NAME independent_client_world_metadata_phase1755_actual_dll_native
  COMMAND sin_original_client_world_phase1755_metadata_test
    "$<TARGET_FILE:sin_slot0_client_phase1755_metadata_fixture>"
    --fixture-recvtable-metadata-phase1755)
set_tests_properties(independent_client_world_metadata_phase1755_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1756: source 60B RecvProp typed constructors and executable
# CDECL float, Vec3 and int8 receive proxies, in a separate original
# Win32 client.dll source fixture. This is NOT a real engine table.
# Baseclass subtable, decoder and ClientClass.recvTable remain NULL.
add_library(sin_slot0_client_phase1756_recvprops_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1756_recvprops_fixture PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1756_recvprops_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1)
target_include_directories(sin_slot0_client_phase1756_recvprops_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1756_recvprops_fixture PROPERTIES
  OUTPUT_NAME "client_world_recvprops_fixture_phase1756"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_world_phase1756_recvprops_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_world_phase1756_recvprops_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_world_phase1756_recvprops_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1)
target_include_directories(sin_original_client_world_phase1756_recvprops_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_world_phase1756_recvprops_test
  sin_slot0_client_phase1756_recvprops_fixture)
add_test(NAME independent_client_world_recvprops_phase1756_actual_dll_native
  COMMAND sin_original_client_world_phase1756_recvprops_test
    "$<TARGET_FILE:sin_slot0_client_phase1756_recvprops_fixture>"
    --fixture-recvprops-phase1756)
set_tests_properties(independent_client_world_recvprops_phase1756_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1758: real original 748B DT_BaseEntity 24x60B source
# table inherited by CWorld only in a SEPARATE host diagnostic DLL.
# Nested datatables, custom EHANDLE/PVS setters and the real client
# ClientClass.recvTable remain disabled; no retail game registration.
add_library(sin_slot0_client_phase1758_baseentity_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1758_baseentity_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1758_baseentity_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1)
target_include_directories(sin_slot0_client_phase1758_baseentity_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1758_baseentity_fixture PROPERTIES
  OUTPUT_NAME "client_baseentity_recvtable_fixture_phase1758"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1758_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1758_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1758_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1)
target_include_directories(sin_original_client_baseentity_phase1758_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1758_test
  sin_slot0_client_phase1758_baseentity_fixture)
add_test(NAME independent_client_baseentity_phase1758_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1758_test
    "$<TARGET_FILE:sin_slot0_client_phase1758_baseentity_fixture>"
    --fixture-baseentity-phase1758)
set_tests_properties(independent_client_baseentity_phase1758_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1759: source 96B/118B/288B nested DT_BaseEntity RecvTable
# initializers, respectively 1+2+8 native 60B RecvProps. The
# game-facing ClientClass.recvTable and custom/side-effect proxies
# remain NULL even in this separately compiled diagnostic DLL.
add_library(sin_slot0_client_phase1759_nested_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1759_nested_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1759_nested_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1)
target_include_directories(sin_slot0_client_phase1759_nested_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1759_nested_fixture PROPERTIES
  OUTPUT_NAME "client_baseentity_nested_fixture_phase1759"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1759_nested_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1759_nested_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1759_nested_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1)
target_include_directories(sin_original_client_baseentity_phase1759_nested_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1759_nested_test
  sin_slot0_client_phase1759_nested_fixture)
add_test(NAME independent_client_nested_phase1759_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1759_nested_test
    "$<TARGET_FILE:sin_slot0_client_phase1759_nested_fixture>"
    --fixture-baseentity-nested-phase1759)
set_tests_properties(independent_client_nested_phase1759_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1760: original nested animation/prediction leaf proxies in a
# SEPARATELY compiled host-only PE32 diagnostic. Collision callback
# paths stay disabled; game-facing ClientClass.recvTable stays NULL.
add_library(sin_slot0_client_phase1760_leaf_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1760_leaf_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1760_leaf_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1)
target_include_directories(sin_slot0_client_phase1760_leaf_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1760_leaf_fixture PROPERTIES
  OUTPUT_NAME "client_nested_leaf_proxies_fixture_phase1760"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1760_leaves_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1760_leaves_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1760_leaves_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1)
target_include_directories(sin_original_client_baseentity_phase1760_leaves_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1760_leaves_test
  sin_slot0_client_phase1760_leaf_fixture)
add_test(NAME independent_client_nested_leaves_phase1760_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1760_leaves_test
    "$<TARGET_FILE:sin_slot0_client_phase1760_leaf_fixture>"
    --fixture-nested-leaves-phase1760)
set_tests_properties(independent_client_nested_leaves_phase1760_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Phase1761: four original collision change/dirty predicates in a
# separate MSVC PE32 diagnostic. Real collision engine callbacks
# remain unported; ClientClass.recvTable stays NULL.
add_library(sin_slot0_client_phase1761_collision_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1761_collision_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1761_collision_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1)
target_include_directories(sin_slot0_client_phase1761_collision_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1761_collision_fixture PROPERTIES
  OUTPUT_NAME "client_collision_change_fixture_phase1761"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1761_collision_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1761_collision_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1761_collision_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1)
target_include_directories(sin_original_client_baseentity_phase1761_collision_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1761_collision_test
  sin_slot0_client_phase1761_collision_fixture)
add_test(NAME independent_client_collision_phase1761_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1761_collision_test
    "$<TARGET_FILE:sin_slot0_client_phase1761_collision_fixture>"
    --fixture-collision-change-phase1761)
set_tests_properties(independent_client_collision_phase1761_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Portable collision change predicate and ordered event test also runs MSVC.
add_executable(sin_original_client_collision_change_phase1761_test
  ../../tests/test_original_client_collision_change_phase1761.cpp)
target_compile_features(sin_original_client_collision_change_phase1761_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_collision_change_phase1761_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_collision_change_phase1761_native
  COMMAND sin_original_client_collision_change_phase1761_test)

# Phase1762: original solidflags WORD writes and two independent side-
# effect request masks in separate Win32 diagnostic; no original engine
# or physics calls, ClientClass.recvTable stays NULL.
add_library(sin_slot0_client_phase1762_solidflags_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1762_solidflags_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1762_solidflags_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1)
target_include_directories(sin_slot0_client_phase1762_solidflags_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1762_solidflags_fixture PROPERTIES
  OUTPUT_NAME "client_solidflags_fixture_phase1762"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1762_solidflags_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1762_solidflags_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1762_solidflags_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1)
target_include_directories(sin_original_client_baseentity_phase1762_solidflags_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1762_solidflags_test
  sin_slot0_client_phase1762_solidflags_fixture)
add_test(NAME independent_client_solidflags_phase1762_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1762_solidflags_test
    "$<TARGET_FILE:sin_slot0_client_phase1762_solidflags_fixture>"
    --fixture-solidflags-phase1762)
set_tests_properties(independent_client_solidflags_phase1762_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original solidflags change-mask exhaustive test also runs MSVC.
add_executable(sin_original_client_collision_solidflags_phase1762_test
  ../../tests/test_original_client_collision_solidflags_phase1762.cpp)
target_compile_features(sin_original_client_collision_solidflags_phase1762_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_collision_solidflags_phase1762_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_collision_solidflags_phase1762_native
  COMMAND sin_original_client_collision_solidflags_phase1762_test)

# Phase1763: original solid DWORD setter with owner-handle serial probe
# controlled by test-owned records. NO actual original registry/virtuals.
# Retains Phase1762 callbacks; ClientClass.recvTable still NULL.
add_library(sin_slot0_client_phase1763_solid_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1763_solid_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1763_solid_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1
  SIN_SOURCE_COLLISION_SOLID_PHASE1763=1)
target_include_directories(sin_slot0_client_phase1763_solid_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1763_solid_fixture PROPERTIES
  OUTPUT_NAME "client_solid_fixture_phase1763"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1763_solid_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1763_solid_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1763_solid_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1
          SIN_PHASE1763_TEST_SOLID=1)
target_include_directories(sin_original_client_baseentity_phase1763_solid_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1763_solid_test
  sin_slot0_client_phase1763_solid_fixture)
add_test(NAME independent_client_solid_phase1763_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1763_solid_test
    "$<TARGET_FILE:sin_slot0_client_phase1763_solid_fixture>"
    --fixture-solid-phase1763)
set_tests_properties(independent_client_solid_phase1763_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original solid owner-handle decision model also runs MSVC.
add_executable(sin_original_client_collision_solid_phase1763_test
  ../../tests/test_original_client_collision_solid_phase1763.cpp)
target_compile_features(sin_original_client_collision_solid_phase1763_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_collision_solid_phase1763_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_collision_solid_phase1763_native
  COMMAND sin_original_client_collision_solid_phase1763_test)

# Phase1764: original bounded min/max source getter geometry in a separate
# Win32 fixture. Radius is host-approved, not unknown source imported sqrt.
# All 8 collision callbacks test-only; engine RecvTable still NULL.
add_library(sin_slot0_client_phase1764_bounds_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1764_bounds_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1764_bounds_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1
  SIN_SOURCE_COLLISION_SOLID_PHASE1763=1
  SIN_SOURCE_COLLISION_BOUNDS_PHASE1764=1)
target_include_directories(sin_slot0_client_phase1764_bounds_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1764_bounds_fixture PROPERTIES
  OUTPUT_NAME "client_bounds_fixture_phase1764"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1764_bounds_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1764_bounds_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1764_bounds_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1
          SIN_PHASE1763_TEST_SOLID=1
          SIN_PHASE1764_TEST_BOUNDS=1)
target_include_directories(sin_original_client_baseentity_phase1764_bounds_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1764_bounds_test
  sin_slot0_client_phase1764_bounds_fixture)
add_test(NAME independent_client_bounds_phase1764_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1764_bounds_test
    "$<TARGET_FILE:sin_slot0_client_phase1764_bounds_fixture>"
    --fixture-bounds-phase1764)
set_tests_properties(independent_client_bounds_phase1764_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original collision min/max bounded source model also runs MSVC.
add_executable(sin_original_client_collision_bounds_phase1764_test
  ../../tests/test_original_client_collision_bounds_phase1764.cpp)
target_compile_features(sin_original_client_collision_bounds_phase1764_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_collision_bounds_phase1764_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_collision_bounds_phase1764_native
  COMMAND sin_original_client_collision_bounds_phase1764_test)

# Phase1765: seven source default DWORD and one BYTE BaseEntity primitive
# receive leaves in separate Win32 diagnostic; retains complete Phase1764
# collision subtree, game-facing ClientClass.recvTable still NULL.
add_library(sin_slot0_client_phase1765_defaults_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1765_defaults_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1765_defaults_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1
  SIN_SOURCE_COLLISION_SOLID_PHASE1763=1
  SIN_SOURCE_COLLISION_BOUNDS_PHASE1764=1
  SIN_SOURCE_BASEENTITY_DEFAULT_INTS_PHASE1765=1)
target_include_directories(sin_slot0_client_phase1765_defaults_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1765_defaults_fixture PROPERTIES
  OUTPUT_NAME "client_baseentity_default_int_fixture_phase1765"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1765_defaults_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1765_defaults_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1765_defaults_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1
          SIN_PHASE1763_TEST_SOLID=1
          SIN_PHASE1764_TEST_BOUNDS=1
          SIN_PHASE1765_TEST_DEFAULTS=1)
target_include_directories(sin_original_client_baseentity_phase1765_defaults_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1765_defaults_test
  sin_slot0_client_phase1765_defaults_fixture)
add_test(NAME independent_client_baseentity_defaults_phase1765_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1765_defaults_test
    "$<TARGET_FILE:sin_slot0_client_phase1765_defaults_fixture>"
    --fixture-baseentity-defaults-phase1765)
set_tests_properties(independent_client_baseentity_defaults_phase1765_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original BaseEntity default integer 8-leaf model also runs MSVC.
add_executable(sin_original_client_baseentity_default_int_phase1765_test
  ../../tests/test_original_client_baseentity_default_int_phase1765.cpp)
target_compile_features(sin_original_client_baseentity_default_int_phase1765_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_baseentity_default_int_phase1765_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_baseentity_defaults_phase1765_native
  COMMAND sin_original_client_baseentity_default_int_phase1765_test)

# Phase1766: original 141-byte simulation-time callback in separate
# Win32 fixture, reusing Phase1760 host clock and tick decoder.
# Retains Phase1765 primitives; retail ClientClass.recvTable stays NULL.
add_library(sin_slot0_client_phase1766_simtime_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1766_simtime_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1766_simtime_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1
  SIN_SOURCE_COLLISION_SOLID_PHASE1763=1
  SIN_SOURCE_COLLISION_BOUNDS_PHASE1764=1
  SIN_SOURCE_BASEENTITY_DEFAULT_INTS_PHASE1765=1
  SIN_SOURCE_BASEENTITY_SIMTIME_PHASE1766=1)
target_include_directories(sin_slot0_client_phase1766_simtime_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1766_simtime_fixture PROPERTIES
  OUTPUT_NAME "client_simtime_fixture_phase1766"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1766_simtime_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1766_simtime_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1766_simtime_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1
          SIN_PHASE1763_TEST_SOLID=1
          SIN_PHASE1764_TEST_BOUNDS=1
          SIN_PHASE1765_TEST_DEFAULTS=1
          SIN_PHASE1766_TEST_SIMTIME=1)
target_include_directories(sin_original_client_baseentity_phase1766_simtime_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1766_simtime_test
  sin_slot0_client_phase1766_simtime_fixture)
add_test(NAME independent_client_simtime_phase1766_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1766_simtime_test
    "$<TARGET_FILE:sin_slot0_client_phase1766_simtime_fixture>"
    --fixture-simtime-phase1766)
set_tests_properties(independent_client_simtime_phase1766_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original simulation-time receive field model also runs MSVC.
add_executable(sin_original_client_baseentity_simtime_phase1766_test
  ../../tests/test_original_client_baseentity_simtime_phase1766.cpp)
target_compile_features(sin_original_client_baseentity_simtime_phase1766_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_baseentity_simtime_phase1766_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_baseentity_simtime_phase1766_native
  COMMAND sin_original_client_baseentity_simtime_phase1766_test)

# Phase1767: original 18B m_fEffects CDECL and 20B comparison setter
# in separate Win32 host-only DLL, recording the original 107B renderer
# invalidation as an inert request; ClientClass.recvTable stays NULL.
add_library(sin_slot0_client_phase1767_effects_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1767_effects_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1767_effects_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1
  SIN_SOURCE_COLLISION_SOLID_PHASE1763=1
  SIN_SOURCE_COLLISION_BOUNDS_PHASE1764=1
  SIN_SOURCE_BASEENTITY_DEFAULT_INTS_PHASE1765=1
  SIN_SOURCE_BASEENTITY_SIMTIME_PHASE1766=1
  SIN_SOURCE_BASEENTITY_EFFECTS_PHASE1767=1)
target_include_directories(sin_slot0_client_phase1767_effects_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1767_effects_fixture PROPERTIES
  OUTPUT_NAME "client_effects_fixture_phase1767"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1767_effects_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1767_effects_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1767_effects_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1
          SIN_PHASE1763_TEST_SOLID=1
          SIN_PHASE1764_TEST_BOUNDS=1
          SIN_PHASE1765_TEST_DEFAULTS=1
          SIN_PHASE1766_TEST_SIMTIME=1
          SIN_PHASE1767_TEST_EFFECTS=1)
target_include_directories(sin_original_client_baseentity_phase1767_effects_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1767_effects_test
  sin_slot0_client_phase1767_effects_fixture)
add_test(NAME independent_client_effects_phase1767_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1767_effects_test
    "$<TARGET_FILE:sin_slot0_client_phase1767_effects_fixture>"
    --fixture-effects-phase1767)
set_tests_properties(independent_client_effects_phase1767_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original effects receive comparison and event witness runs on MSVC.
add_executable(sin_original_client_baseentity_effects_phase1767_test
  ../../tests/test_original_client_baseentity_effects_phase1767.cpp)
target_compile_features(sin_original_client_baseentity_effects_phase1767_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_baseentity_effects_phase1767_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_baseentity_effects_phase1767_native
  COMMAND sin_original_client_baseentity_effects_phase1767_test)

# Phase1768: two authentic every-tick custom receive BYTE callbacks in
# separate MSVC Win32 DLL. Original virtual+0x44 and 90B dependent
# refresh only RECORD requests; retail ClientClass.recvTable remains NULL.
add_library(sin_slot0_client_phase1768_everytick_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1768_everytick_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1768_everytick_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1
  SIN_SOURCE_COLLISION_SOLID_PHASE1763=1
  SIN_SOURCE_COLLISION_BOUNDS_PHASE1764=1
  SIN_SOURCE_BASEENTITY_DEFAULT_INTS_PHASE1765=1
  SIN_SOURCE_BASEENTITY_SIMTIME_PHASE1766=1
  SIN_SOURCE_BASEENTITY_EFFECTS_PHASE1767=1
  SIN_SOURCE_BASEENTITY_EVERYTICK_PHASE1768=1)
target_include_directories(sin_slot0_client_phase1768_everytick_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1768_everytick_fixture PROPERTIES
  OUTPUT_NAME "client_everytick_fixture_phase1768"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1768_everytick_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1768_everytick_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1768_everytick_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1
          SIN_PHASE1763_TEST_SOLID=1
          SIN_PHASE1764_TEST_BOUNDS=1
          SIN_PHASE1765_TEST_DEFAULTS=1
          SIN_PHASE1766_TEST_SIMTIME=1
          SIN_PHASE1767_TEST_EFFECTS=1
          SIN_PHASE1768_TEST_EVERYTICK=1)
target_include_directories(sin_original_client_baseentity_phase1768_everytick_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1768_everytick_test
  sin_slot0_client_phase1768_everytick_fixture)
add_test(NAME independent_client_everytick_phase1768_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1768_everytick_test
    "$<TARGET_FILE:sin_slot0_client_phase1768_everytick_fixture>"
    --fixture-everytick-phase1768)
set_tests_properties(independent_client_everytick_phase1768_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original normalized-bool compare versus raw BYTE copy runs on MSVC.
add_executable(sin_original_client_baseentity_everytick_phase1768_test
  ../../tests/test_original_client_baseentity_everytick_phase1768.cpp)
target_compile_features(sin_original_client_baseentity_everytick_phase1768_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_baseentity_everytick_phase1768_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_baseentity_everytick_phase1768_native
  COMMAND sin_original_client_baseentity_everytick_phase1768_test)

# Phase1769: exact original movetype and movecollide custom source 28B/18B
# CDECL callbacks in separate MSVC PE32. No engine side effects needed;
# source movetype reset of movecollide is mandatory. Retail table NULL.
add_library(sin_slot0_client_phase1769_move_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1769_move_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1769_move_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1
  SIN_SOURCE_COLLISION_SOLID_PHASE1763=1
  SIN_SOURCE_COLLISION_BOUNDS_PHASE1764=1
  SIN_SOURCE_BASEENTITY_DEFAULT_INTS_PHASE1765=1
  SIN_SOURCE_BASEENTITY_SIMTIME_PHASE1766=1
  SIN_SOURCE_BASEENTITY_EFFECTS_PHASE1767=1
  SIN_SOURCE_BASEENTITY_EVERYTICK_PHASE1768=1
  SIN_SOURCE_BASEENTITY_MOVE_PHASE1769=1)
target_include_directories(sin_slot0_client_phase1769_move_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1769_move_fixture PROPERTIES
  OUTPUT_NAME "client_move_fixture_phase1769"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1769_move_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1769_move_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1769_move_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1
          SIN_PHASE1763_TEST_SOLID=1
          SIN_PHASE1764_TEST_BOUNDS=1
          SIN_PHASE1765_TEST_DEFAULTS=1
          SIN_PHASE1766_TEST_SIMTIME=1
          SIN_PHASE1767_TEST_EFFECTS=1
          SIN_PHASE1768_TEST_EVERYTICK=1
          SIN_PHASE1769_TEST_MOVE=1)
target_include_directories(sin_original_client_baseentity_phase1769_move_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1769_move_test
  sin_slot0_client_phase1769_move_fixture)
add_test(NAME independent_client_move_phase1769_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1769_move_test
    "$<TARGET_FILE:sin_slot0_client_phase1769_move_fixture>"
    --fixture-move-phase1769)
set_tests_properties(independent_client_move_phase1769_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original ordered move type/collide write and reset tests run on MSVC.
add_executable(sin_original_client_baseentity_move_phase1769_test
  ../../tests/test_original_client_baseentity_move_phase1769.cpp)
target_compile_features(sin_original_client_baseentity_move_phase1769_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_baseentity_move_phase1769_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_baseentity_move_phase1769_native
  COMMAND sin_original_client_baseentity_move_phase1769_test)

# Phase1770: 3 original 49B EHANDLE custom source CDECL callbacks, 2
# byte-identical implementations, complete all 24 test-only BaseEntity
# RecvProxies. The retail engine ClientClass.recvTable remains NULL.
add_library(sin_slot0_client_phase1770_handles_fixture SHARED
  slot0.cpp original_ammo_definitions.cpp weapon_network_contract.cpp
  native_weapon_datatables.cpp
  native_client_overlay_watchers.cpp native_client_overlay_history.cpp
  native_client_overlay_interpolate.cpp native_client_overlay_pool.cpp
  native_client_overlay_events.cpp native_client_vgui_button.cpp)
target_compile_features(sin_slot0_client_phase1770_handles_fixture
  PRIVATE cxx_std_17)
target_compile_definitions(sin_slot0_client_phase1770_handles_fixture PRIVATE
  SIN_ROLE_client=1 SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE=1
  SIN_SYNTHETIC_CLIENT_SPATIAL_HANDOFF_PHASE1747=1
  SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748=1
  SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749=1
  SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750=1
  SIN_SOURCE_RENDER_LIST_PHASE1751=1
  SIN_SOURCE_RENDER_GROWTH_PHASE1752=1
  SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753=1
  SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754=1
  SIN_SOURCE_WORLD_RECVTABLE_METADATA_PHASE1755=1
  SIN_SOURCE_WORLD_RECVPROP_CONSTRUCTORS_PHASE1756=1
  SIN_SOURCE_BASEENTITY_RECVTABLE_PHASE1758=1
  SIN_SOURCE_BASEENTITY_NESTED_TABLES_PHASE1759=1
  SIN_SOURCE_BASEENTITY_PROXY_LEAVES_PHASE1760=1
  SIN_SOURCE_COLLISION_CHANGE_PHASE1761=1
  SIN_SOURCE_COLLISION_SOLIDFLAGS_PHASE1762=1
  SIN_SOURCE_COLLISION_SOLID_PHASE1763=1
  SIN_SOURCE_COLLISION_BOUNDS_PHASE1764=1
  SIN_SOURCE_BASEENTITY_DEFAULT_INTS_PHASE1765=1
  SIN_SOURCE_BASEENTITY_SIMTIME_PHASE1766=1
  SIN_SOURCE_BASEENTITY_EFFECTS_PHASE1767=1
  SIN_SOURCE_BASEENTITY_EVERYTICK_PHASE1768=1
  SIN_SOURCE_BASEENTITY_MOVE_PHASE1769=1
  SIN_SOURCE_BASEENTITY_HANDLE_PROXIES_PHASE1770=1)
target_include_directories(sin_slot0_client_phase1770_handles_fixture
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
set_target_properties(sin_slot0_client_phase1770_handles_fixture PROPERTIES
  OUTPUT_NAME "client_handles_fixture_phase1770"
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixture-only")

add_executable(sin_original_client_baseentity_phase1770_handles_test
  test_original_client_entitylist_factory_actual_dll.cpp)
target_compile_features(sin_original_client_baseentity_phase1770_handles_test
  PRIVATE cxx_std_17)
target_compile_definitions(sin_original_client_baseentity_phase1770_handles_test
  PRIVATE SIN_PHASE1747_TEST_SPATIAL=1 SIN_PHASE1748_TEST_HANDLE=1
          SIN_PHASE1749_TEST_WORLD_GETTERS=1
          SIN_PHASE1750_TEST_MANAGER=1 SIN_PHASE1751_TEST_RENDER=1
          SIN_PHASE1752_TEST_GROWTH=1 SIN_PHASE1753_TEST_CREATOR=1
          SIN_PHASE1754_TEST_DESCRIPTOR=1 SIN_PHASE1755_TEST_METADATA=1
          SIN_PHASE1756_TEST_RECVPROPS=1
          SIN_PHASE1758_TEST_BASEENTITY=1
          SIN_PHASE1759_TEST_NESTED=1
          SIN_PHASE1760_TEST_LEAVES=1
          SIN_PHASE1761_TEST_COLLISION=1
          SIN_PHASE1762_TEST_SOLIDFLAGS=1
          SIN_PHASE1763_TEST_SOLID=1
          SIN_PHASE1764_TEST_BOUNDS=1
          SIN_PHASE1765_TEST_DEFAULTS=1
          SIN_PHASE1766_TEST_SIMTIME=1
          SIN_PHASE1767_TEST_EFFECTS=1
          SIN_PHASE1768_TEST_EVERYTICK=1
          SIN_PHASE1769_TEST_MOVE=1
          SIN_PHASE1770_TEST_HANDLES=1)
target_include_directories(sin_original_client_baseentity_phase1770_handles_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_dependencies(sin_original_client_baseentity_phase1770_handles_test
  sin_slot0_client_phase1770_handles_fixture)
add_test(NAME independent_client_handles_phase1770_actual_dll_native
  COMMAND sin_original_client_baseentity_phase1770_handles_test
    "$<TARGET_FILE:sin_slot0_client_phase1770_handles_fixture>"
    --fixture-handles-phase1770)
set_tests_properties(independent_client_handles_phase1770_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Original exhaustive 21-bit owner/effect/moveparent handle decoding on MSVC.
add_executable(sin_original_client_baseentity_handle_receive_phase1770_test
  ../../tests/test_original_client_baseentity_handle_receive_phase1770.cpp)
target_compile_features(sin_original_client_baseentity_handle_receive_phase1770_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_baseentity_handle_receive_phase1770_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_baseentity_handles_phase1770_native
  COMMAND sin_original_client_baseentity_handle_receive_phase1770_test)

# Phase1771: source-authenticated VClient011 slot5 class-head enumeration
# and 66 static 21B linked-list registrars, PORTABLE/Win32 test-only.
# This does NOT register any ClientClass with a game engine.
add_executable(sin_original_client_class_head_phase1771_test
  ../../tests/test_original_client_class_head_phase1771.cpp)
target_compile_features(sin_original_client_class_head_phase1771_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_class_head_phase1771_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_class_head_phase1771_native
  COMMAND sin_original_client_class_head_phase1771_test)

# Phase1772: all source 191 21B/61B direct client class registrars,
# in the original CRT startup array's relative order. Inert source labels.
# Test-only, NO VClient011.slot5 retail engine callback publication.
add_executable(sin_original_client_class_191_registrars_phase1772_test
  ../../tests/test_original_client_class_191_registrars_phase1772.cpp)
target_compile_features(sin_original_client_class_191_registrars_phase1772_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_class_191_registrars_phase1772_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_class_191_registrars_phase1772_native
  COMMAND sin_original_client_class_191_registrars_phase1772_test)

# Phase1773: source-backed engine-side class traversal and RecvTable
# recursion with host-owned 32-bit indices. Retail VClient011.slot5 OFF.
add_executable(sin_original_engine_class_collector_phase1773_test
  ../../tests/test_original_engine_class_collector_phase1773.cpp)
target_compile_features(sin_original_engine_class_collector_phase1773_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_engine_class_collector_phase1773_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_class_engine_collector_phase1773_native
  COMMAND sin_original_engine_class_collector_phase1773_test)

# Phase1774: independently SHA-pinned original engine 102-byte RecvTable
# list insertion, with host-owned 8-byte nodes and 16-bit source indices.
# Never connect to the retail engine allocator or network tables.
add_executable(sin_original_engine_recvtable_registry_phase1774_test
  ../../tests/test_original_engine_recvtable_registry_phase1774.cpp)
target_compile_features(sin_original_engine_recvtable_registry_phase1774_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_engine_recvtable_registry_phase1774_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_class_engine_recvtable_registry_phase1774_native
  COMMAND sin_original_engine_recvtable_registry_phase1774_test)

# Phase1775: whole-original 157B allocator and 122B unlink source audit
# with a safe independent host-only indexed unlink fixture. Retail OFF.
add_executable(sin_original_engine_recvtable_unlink_phase1775_test
  ../../tests/test_original_engine_recvtable_unlink_phase1775.cpp)
target_compile_features(sin_original_engine_recvtable_unlink_phase1775_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_engine_recvtable_unlink_phase1775_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_class_engine_recvtable_unlink_phase1775_native
  COMMAND sin_original_engine_recvtable_unlink_phase1775_test)

# Phase1776: owner-original 105B engine indexed capacity grow and twin
# 81B free-chain resets, modeled with host-owned 8B slots/16-bit indexes.
# No production heap, RecvTable* or VClient011.slot5 publication.
add_executable(sin_original_engine_recvtable_allocator_phase1776_test
  ../../tests/test_original_engine_recvtable_allocator_phase1776.cpp)
target_compile_features(sin_original_engine_recvtable_allocator_phase1776_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_engine_recvtable_allocator_phase1776_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_class_engine_recvtable_allocator_phase1776_native
  COMMAND sin_original_engine_recvtable_allocator_phase1776_test)

# Phase1777: SHA-pinned original engine recursive RecvTable teardown and
# registry cleanup, with host-owned 32-bit test labels and no retail ABI.
add_executable(sin_original_engine_recvtable_teardown_phase1777_test
  ../../tests/test_original_engine_recvtable_teardown_phase1777.cpp)
target_compile_features(sin_original_engine_recvtable_teardown_phase1777_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_engine_recvtable_teardown_phase1777_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_class_engine_recvtable_teardown_phase1777_native
  COMMAND sin_original_engine_recvtable_teardown_phase1777_test)

# Phase1778: source-authenticated two original zero-property ClientClass
# creator functions. Test-only 16B/0x480B object layouts, NO factory exports.
add_executable(sin_original_client_zero_prop_creators_phase1778_test
  ../../tests/test_original_client_zero_prop_creators_phase1778.cpp)
target_compile_features(sin_original_client_zero_prop_creators_phase1778_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_zero_prop_creators_phase1778_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_zero_prop_creators_phase1778_native
  COMMAND sin_original_client_zero_prop_creators_phase1778_test)

# Phase1779: source-verified 19B CBaseTempEntity second list and
# 75B GameRulesProxy +0x50 effect. No original vtable callback is invoked.
add_executable(sin_original_client_zero_prop_virtuals_phase1779_test
  ../../tests/test_original_client_zero_prop_virtuals_phase1779.cpp)
target_compile_features(sin_original_client_zero_prop_virtuals_phase1779_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_zero_prop_virtuals_phase1779_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_zero_prop_virtuals_phase1779_native
  COMMAND sin_original_client_zero_prop_virtuals_phase1779_test)

# Phase1780 integrates the source-authenticated 191 ClientClass roots /
# 224 reachable RecvTables with the original 8B engine indexed allocator.
# Original overlay type5 child remains unresolved; retail slot5 stays OFF.
add_executable(sin_original_client_engine_224_table_lifecycle_phase1780_test
  ../../tests/test_original_client_engine_224_table_lifecycle_phase1780.cpp)
target_compile_features(sin_original_client_engine_224_table_lifecycle_phase1780_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_engine_224_table_lifecycle_phase1780_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_engine_224_table_lifecycle_phase1780_native
  COMMAND sin_original_client_engine_224_table_lifecycle_phase1780_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")

# Phase1781: source-authenticated original engine 283B ClassInfo name
# matcher assigns ClientClass+0x14 from incoming SERVER network ordinal,
# using case-insensitive class and table names. No network decoder enabled.
add_executable(sin_original_engine_client_class_ids_phase1781_test
  ../../tests/test_original_engine_client_class_ids_phase1781.cpp)
target_compile_features(sin_original_engine_client_class_ids_phase1781_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_engine_client_class_ids_phase1781_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_engine_client_class_ids_phase1781_native
  COMMAND sin_original_engine_client_class_ids_phase1781_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")

# Phase1782: the original 149B ServerClass ctor sorts 164 static
# classes case-insensitively; original engine 111B AssignClassIds enumerates
# that sorted head. Compare with all 191 genuine client class names.
add_executable(sin_original_server_client_class_id_join_phase1782_test
  ../../tests/test_original_server_client_class_id_join_phase1782.cpp)
target_compile_features(sin_original_server_client_class_id_join_phase1782_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_server_client_class_id_join_phase1782_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_original_server_client_class_id_join_phase1782_native
  COMMAND sin_original_server_client_class_id_join_phase1782_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_server_source_class_ids_phase1782.csv")

# Phase1783: validate ALL original 164 server SendTable names/counts
# against genuine 191 ClientClass + RecvTable source metadata. Phase1782
# mirrored-client stand-ins are replaced with actual server name data.
add_executable(sin_original_server_client_send_recv_pairs_phase1783_test
  ../../tests/test_original_server_client_send_recv_pairs_phase1783.cpp)
target_compile_features(sin_original_server_client_send_recv_pairs_phase1783_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_server_client_send_recv_pairs_phase1783_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_original_server_client_send_recv_pairs_phase1783_native
  COMMAND sin_original_server_client_send_recv_pairs_phase1783_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_server_source_class_ids_phase1782.csv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_server_sendtable_names_phase1783.csv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_server_client_extra_recvprops_phase1783.csv")

# Phase1784: SHA-authenticated 621B original m_AnimOverlay builder
# graph projection adds 2 source-generated tables and the real previously
# unreachable DT_Animationlayer to 191-class-root host metadata. Retail OFF.
add_executable(sin_original_client_special_overlay_graph_phase1784_test
  ../../tests/test_original_client_special_overlay_graph_phase1784.cpp)
target_compile_features(sin_original_client_special_overlay_graph_phase1784_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_special_overlay_graph_phase1784_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_special_overlay_graph_phase1784_native
  COMMAND sin_original_client_special_overlay_graph_phase1784_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")

# Phase1785: source-authenticated 28-byte m_AnimOverlay helper offset
# fields, 15 proxy arithmetic paths, synthetic owned lifecycle and negative
# bounds tests. No 2006 PE32 callback addresses are executable.
add_executable(sin_original_client_overlay_aux_context_phase1785_test
  ../../tests/test_original_client_overlay_aux_context_phase1785.cpp)
target_compile_features(sin_original_client_overlay_aux_context_phase1785_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_overlay_aux_context_phase1785_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_overlay_aux_context_phase1785_native
  COMMAND sin_original_client_overlay_aux_context_phase1785_test)

# Phase1786: original 2006 PE32 28B helper has six attested writes;
# type5 leaves helper+4 unwritten. Exact CDECL dispatch frames, NO calls.
add_executable(sin_original_client_overlay_original_helper_phase1786_test
  ../../tests/test_original_client_overlay_original_helper_phase1786.cpp)
target_compile_features(sin_original_client_overlay_original_helper_phase1786_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_overlay_original_helper_phase1786_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_overlay_original_helper_phase1786_native
  COMMAND sin_original_client_overlay_original_helper_phase1786_test)

# Phase1787: source 65B overlay array-prep callback and 79B vector
# capacity helper. Preserve native size vs capacity; no retail allocator.
add_executable(sin_original_client_overlay_prepare_array_phase1787_test
  ../../tests/test_original_client_overlay_prepare_array_phase1787.cpp)
target_compile_features(sin_original_client_overlay_prepare_array_phase1787_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_overlay_prepare_array_phase1787_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_overlay_prepare_array_phase1787_native
  COMMAND sin_original_client_overlay_prepare_array_phase1787_test)

# Phase1788: source 353B AnimOverlay count-change handler call order,
# 111B detacher, 149B companion removal, 32B/68B vectors. No gameplay.
add_executable(sin_original_client_overlay_length_transition_phase1788_test
  ../../tests/test_original_client_overlay_length_transition_phase1788.cpp)
target_compile_features(sin_original_client_overlay_length_transition_phase1788_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_overlay_length_transition_phase1788_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_overlay_length_transition_phase1788_native
  COMMAND sin_original_client_overlay_length_transition_phase1788_test)

# Phase1789: 5 original 621B overlay direct allocator callsites,
# 16 descriptors sharing ONE 28B helper, reuse Phase205 tier0 model.
add_executable(sin_original_client_overlay_shared_allocator_phase1789_test
  ../../tests/test_original_client_overlay_shared_allocator_phase1789.cpp)
target_compile_features(sin_original_client_overlay_shared_allocator_phase1789_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_overlay_shared_allocator_phase1789_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_overlay_shared_allocator_phase1789_native
  COMMAND sin_original_client_overlay_shared_allocator_phase1789_test)

# Phase1790: materialize original 16+1 60-byte RecvProps and two
# 20-byte specialized RecvTables directly in the existing host PE32 arena.
# Original parent now has a host-owned child; retail slot5 is STILL OFF.
add_executable(sin_original_client_overlay_native32_image_phase1790_test
  ../../tests/test_original_client_overlay_native32_image_phase1790.cpp)
target_compile_features(sin_original_client_overlay_native32_image_phase1790_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_overlay_native32_image_phase1790_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_overlay_native32_image_phase1790_native
  COMMAND sin_original_client_overlay_native32_image_phase1790_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")

# Phase1791: actual original 2006 PE32 211 STATIC RecvTable name
# pointers (+0x0C), 191 class roots + 20 auxiliary and 164 source
# SendTable-name class-ID regression, no original DLL or retail ABI.
add_executable(sin_original_client_static_table_names_phase1791_test
  ../../tests/test_original_client_static_table_names_phase1791.cpp)
target_compile_features(sin_original_client_static_table_names_phase1791_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_static_table_names_phase1791_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_static_table_names_phase1791_native
  COMMAND sin_original_client_static_table_names_phase1791_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_static_recvtable_names_phase1791.csv")

# Phase1792: opt-in 191 original ClientClass 24B native32 records
# with source server ClassInfo 16B order and class ID field +0x14.
# No actual VClient011.slot5, networking, class creators or x86 callbacks.
add_executable(sin_original_client_classinfo_native32_phase1792_test
  ../../tests/test_original_client_classinfo_native32_phase1792.cpp)
target_compile_features(sin_original_client_classinfo_native32_phase1792_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_classinfo_native32_phase1792_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_classinfo_native32_phase1792_native
  COMMAND sin_original_client_classinfo_native32_phase1792_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_server_source_class_ids_phase1782.csv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_server_sendtable_names_phase1783.csv")

# Phase1793: strict source identity verification on the *actual* 227
# host-native32 RecvTable graph, 191 roots, all 211 static type/link/name
# metadata and fourteen generated dynamic array shapes. Retail OFF.
add_executable(sin_original_client_native32_source_integrity_phase1793_test
  ../../tests/test_original_client_native32_source_integrity_phase1793.cpp)
target_compile_features(sin_original_client_native32_source_integrity_phase1793_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_native32_source_integrity_phase1793_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_native32_source_integrity_phase1793_native
  COMMAND sin_original_client_native32_source_integrity_phase1793_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_static_recvprops_phase1704.csv")

# Phase1794 original 351B generic builder generates fourteen RecvTable
# names at +0x0C from the caller's outer property name, distinct from
# the formatted _LPT_/_ST_ specialized overlay table names. Retail OFF.
add_executable(sin_original_client_generated_recvtable_names_phase1794_test
  ../../tests/test_original_client_generated_recvtable_names_phase1794.cpp)
target_compile_features(sin_original_client_generated_recvtable_names_phase1794_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_generated_recvtable_names_phase1794_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_generated_recvtable_names_phase1794_native
  COMMAND sin_original_client_generated_recvtable_names_phase1794_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_static_recvprops_phase1704.csv")

# Phase1795 original 2006 PE32 .data shared 256-element numeric
# name-pointer table is copied ONCE as host-owned 32-bit tokens and
# reused by all 691 generic plus 15 overlay indexed RecvProps.
add_executable(sin_original_client_shared_numeric_names_phase1795_test
  ../../tests/test_original_client_shared_numeric_names_phase1795.cpp)
target_compile_features(sin_original_client_shared_numeric_names_phase1795_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_shared_numeric_names_phase1795_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_shared_numeric_names_phase1795_native
  COMMAND sin_original_client_shared_numeric_names_phase1795_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_static_recvprops_phase1704.csv")

# Execute original-source CDECL adapters against host-owned memory only.
add_executable(sin_original_client_nested_leaf_proxies_phase1760_test
  test_original_client_nested_leaf_proxies_phase1760.cpp)
target_compile_features(sin_original_client_nested_leaf_proxies_phase1760_test
  PRIVATE cxx_std_17)
target_include_directories(sin_original_client_nested_leaf_proxies_phase1760_test
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
add_test(NAME independent_client_nested_leaf_proxies_phase1760_native
  COMMAND sin_original_client_nested_leaf_proxies_phase1760_test)

# Phase1689 original-source gate is separate from the loaded
# replacement DLL regression: public CI uses ONLY invented
# sparse opcode windows and mutation tests. The owner-only
# --archive/--engine mode pins whole retail engine/client SHAs,
# exact 100-byte post-prediction interface request window,
# original relocated 9+3 vtables, native secondary factory and
# original RTTI parent displacement +0x10014.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_engine_entitylist_factory_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_engine_entitylist_factory_boundary.py"
      --self-test)
endif()


# Phase1690: actual shipping independent client.dll cold-state
# VCENTERPRINT002 8-slot source-authenticated MSVC x86 ABI.
# Real LoadLibrary + exported CreateInterface, original 21 engine
# app factory requests, prediction/entity-list prerequisites,
# source 8 virtual entries and native RET16/4/4/20/20/0/[4]/0.
# Original slot6 backing GUI service constructor is intentionally
# terminal and a child process must prove fatal shutdown.
# No UI renderer, original gameplay, or actual game boot.
add_executable(sin_original_client_centerprint_factory_actual_dll_test
  test_original_client_centerprint_factory_actual_dll.cpp)
target_compile_features(sin_original_client_centerprint_factory_actual_dll_test
  PRIVATE cxx_std_17)
add_dependencies(sin_original_client_centerprint_factory_actual_dll_test
  sin_slot0_client)
add_test(NAME independent_client_centerprint_cold_factory_actual_dll_native
  COMMAND sin_original_client_centerprint_factory_actual_dll_test
    "$<TARGET_FILE:sin_slot0_client>")
set_tests_properties(
  independent_client_centerprint_cold_factory_actual_dll_native
  PROPERTIES TIMEOUT 90)

# All original functions and engine xrefs are validated only in
# owner-original --archive/--engine mode, with both FULL retail
# source DLL SHA256s verified. Public CI --self-test uses invented
# sparse ABI byte windows and mutations only.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_centerprint_cold_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_centerprint_cold_factory.py"
      --self-test)
endif()


# Phase1692: CGameStringPool is now an owned string service, not
# just a true-returning game-system Init. Test the identical
# portable implementation with native MSVC x86 and source audit.
add_executable(sin_original_client_game_string_pool_native_test
  ../../tests/test_original_client_game_string_pool.cpp)
target_include_directories(sin_original_client_game_string_pool_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_game_string_pool_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_game_string_pool_native
  COMMAND sin_original_client_game_string_pool_native_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_game_string_pool_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_game_string_pool.py"
      --self-test)
endif()

# Phase1694: actual original 2006 PE32 client audio name/pool callchain:
# three complete original methods are privately SHA-authenticated. Public
# source audit only mutates synthetic CALLs/branches, no commercial DLL.
add_executable(sin_original_client_sound_name_native_test
  ../../tests/test_original_client_sound_name.cpp)
target_include_directories(sin_original_client_sound_name_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_sound_name_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_sound_name_native
  COMMAND sin_original_client_sound_name_native_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_sound_name_source_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_sound_name_pool.py"
      --self-test)
endif()

# Phase1695 owner-observed retail ClientLeafSystem001 after prediction,
# entity list and cold centerprint. Assert exact 22/12/1 native x86
# source vtable counts on REAL independent client.dll; every virtual
# method is terminal, no rendering or leaf-manager implementation.
add_executable(sin_original_client_leaf_factory_actual_dll_test
  test_original_client_leaf_factory_actual_dll.cpp)
target_compile_features(sin_original_client_leaf_factory_actual_dll_test
  PRIVATE cxx_std_17)
add_dependencies(sin_original_client_leaf_factory_actual_dll_test
  sin_slot0_client)
add_test(NAME independent_client_leaf_factory_actual_dll_native
  COMMAND sin_original_client_leaf_factory_actual_dll_test
    "$<TARGET_FILE:sin_slot0_client>")
set_tests_properties(independent_client_leaf_factory_actual_dll_native
  PROPERTIES TIMEOUT 90)

# Only private --bin-zip/--engine authenticates commercial game code.
# Public CI checks invented vtable pointers and refusal on mutations.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_leaf_factory_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_leaf_factory_boundary.py"
      --self-test)
endif()


# Phase1696: real retail VClient011.slot5 returns a 191-record linked
# ClientClass registry. Only metadata and safe host pointers here.
add_executable(sin_original_client_class_catalog_native_test
  ../../tests/test_original_client_class_catalog.cpp)
target_include_directories(sin_original_client_class_catalog_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_class_catalog_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_class_catalog_native
  COMMAND sin_original_client_class_catalog_native_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_class_registry_source_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_class_registry.py"
      --self-test --catalog
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")
endif()

# Phase1696: all 191 source-authenticated class->RecvTable constructor
# matches (939 declared 60-byte RecvProp slots) with DTKeypad exception.
# This CTest is synthetic only; owner original is NEVER a CI dependency.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_class_recvtables_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_class_recvtable_links.py"
      --self-test)
endif()

# Phase1696: all 939 class-attached original RecvProp NAMES are
# SHA-authenticated (916 native ctor names and 23 array helpers).
# Types, proxies and live wire ABI remain UNSUPPORTED.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_all_recvprop_names_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_class_recvprop_names.py"
      --self-test)
endif()

# Phase1696: authenticate the three COMPLETE original engine source
# methods consuming VClient011.slot5 and recursively traversing the
# 191 class RecvTables. Public CTest uses invented CALL mutations only,
# no commercial original game binary or engine runtime boot.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_engine_clientclass_consumers_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_engine_clientclass_consumers.py"
      --self-test)
endif()


# Phase1697: x86 native graph contract uses original 2006 engine's
# class-next +16, class-table +12, RecvTable visited +17, 60-byte props,
# nested property type5 and recursive table pointer +40. All callbacks,
# original class factories and source RecvTable ABI remain out of scope.
add_executable(sin_original_client_recvtable_preflight_native_test
  ../../tests/test_original_client_recvtable_preflight.cpp)
target_include_directories(sin_original_client_recvtable_preflight_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_recvtable_preflight_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_recvtable_preflight_native
  COMMAND sin_original_client_recvtable_preflight_native_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_recvprop_type_inventory_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_recvprop_type_inventory.py"
      --self-test)
endif()


# Phase1697: source-authenticated 351-byte 0x24126E90 constructor
# wraps 11 dynamic nested tables with 579 generated element descriptors.
add_executable(sin_original_client_nested_array_table_native_test
  ../../tests/test_original_client_nested_array_table.cpp)
target_include_directories(sin_original_client_nested_array_table_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_nested_array_table_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_nested_array_table_native
  COMMAND sin_original_client_nested_array_table_native_test)

# Phase1697: all 191 ordinary native type5 RecvProps have original
# source-backed actual static child RecvTable pointers (171 global
# and 20 direct). Public CTest uses invented callsite metadata only.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_nested_recvtable_targets_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_nested_recvtable_targets.py"
      --self-test)
endif()


# Phase1698: source-authenticated 20 original aux RecvTables/171 native
# RecvProps; no 2006 DLL contents, no original engine network calls.
add_executable(sin_original_client_aux_recvtable_metadata_native_test
  ../../tests/test_original_client_aux_recvtable_metadata.cpp)
target_include_directories(sin_original_client_aux_recvtable_metadata_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_aux_recvtable_metadata_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_aux_recvtable_metadata_native
  COMMAND sin_original_client_aux_recvtable_metadata_native_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_aux_recvtables_source_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_aux_recvtables.py"
      --self-test)
endif()


# Phase1699: original owner-private PE32 auxiliary nested array source
# constraints. Synthetic executable NEVER calls the original engine
# and NEVER returns a fake VClient011.slot5 pointer.
add_executable(sin_original_client_aux_dynamic_receivers_native_test
  ../../tests/test_original_client_aux_dynamic_receivers.cpp)
target_include_directories(sin_original_client_aux_dynamic_receivers_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_aux_dynamic_receivers_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_aux_dynamic_receivers_native
  COMMAND sin_original_client_aux_dynamic_receivers_native_test)
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_client_aux_dynamic_receivers_source_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_client_aux_dynamic_receivers.py"
      --self-test)
endif()


# Phase1699: 2 authentic overlay proxy code bodies, source byte offsets,
# but only owner-hosted arithmetic validation, not function execution.
add_executable(sin_original_client_overlay_proxy_offset_native_test
  ../../tests/test_original_client_overlay_proxy_offset.cpp)
target_include_directories(sin_original_client_overlay_proxy_offset_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_overlay_proxy_offset_native_test PRIVATE cxx_std_17)
add_test(NAME independent_original_client_overlay_proxy_offset_native
  COMMAND sin_original_client_overlay_proxy_offset_native_test)


# Phase1699: real source-nested topology (211 original static tables and
# 192 actual source edges) not a synthetic equal-cardinality graph.
add_executable(sin_original_client_real_static_recvtable_graph_native_test
  ../../tests/test_original_client_real_static_recvtable_graph.cpp)
target_include_directories(sin_original_client_real_static_recvtable_graph_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_real_static_recvtable_graph_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_real_static_recvtable_graph_native
  COMMAND sin_original_client_real_static_recvtable_graph_native_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")


# Phase1700: 191 original source names / 211 actual static tables /
# 1110 original RecvProps / 14 dynamically generated type5 tables.
# Entire virtual-client networking ABI remains permanently gated here.
add_executable(sin_original_client_native32_recvtable_image_native_test
  ../../tests/test_original_client_native32_recvtable_image.cpp)
target_include_directories(sin_original_client_native32_recvtable_image_native_test
  PRIVATE ../../include)
target_compile_features(sin_original_client_native32_recvtable_image_native_test
  PRIVATE cxx_std_17)
add_test(NAME independent_original_client_native32_recvtable_image_native
  COMMAND sin_original_client_native32_recvtable_image_native_test
    "${CMAKE_CURRENT_SOURCE_DIR}/../../research/manifests/original_client_class_catalog_phase1696.tsv")

# Phase1700: source whole-original 102-byte engine helper registers each
# visited RecvTable in an indexed 8-byte doubly linked list. The public
# synthetic audit uses invented PE identity/links, NOT commercial DLLs.
if(Python3_Interpreter_FOUND)
  add_test(NAME independent_original_engine_recvtable_registration_ledger_source_audit_synthetic
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../../research/tools/audit_sin_original_engine_recvtable_registration_ledger.py"
      --self-test)
endif()
