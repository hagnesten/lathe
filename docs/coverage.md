# Coverage

Every planned feature, its state, where it lives and the self-test that proves it. A row is Done only with its editor view, action, test, docs and pictures; rows below the editor (base, host, jobs) need the test and docs only.

States: Done, Partial, Missing, Later.

## Stock and the OS layer

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Memory: page source, general allocator, tags with counts | Partial | `src/os/memory/pages`, `src/stock/memory/allocator` | `memory_slots_cover_every_size`, `memory_blocks_keep_their_bytes`, `memory_counts_follow_use`. Per-thread caches and counts ([manual](manual/stock.md#memory)): `blocks_freed_on_another_thread_come_back`, `counts_stay_exact_while_threads_hold_blocks`, `thread_caches_return_their_blocks_when_threads_end`, `thread_caches_stay_within_their_limit`, `threads_churning_blocks_never_share_one`. Arenas and pools ([manual](manual/stock.md#arenas)): `arena_hands_out_aligned_memory_and_rewinds`, `pool_handles_go_stale_when_removed`. Budgets and the leak report at exit are missing. |
| Containers: lists | Partial | `src/stock/containers/list` | `list_grows_and_keeps_order`, `list_inserts_and_removes`, `list_runs_constructors_and_destructors`. Tables, groups and rings ([manual](manual/stock.md#tables-and-groups)): `table_matches_a_plain_array`, `table_holds_text_keys_in_order`, `group_keeps_each_member_once`, `ring_wraps_grows_and_keeps_order`. Sparse sets are missing. |
| Text: UTF-8 strings, UTF-16 conversion, writer | Partial | `src/stock/strings/text`, `src/stock/strings/utf`, `src/stock/strings/writer` | `text_compares_and_searches`, `utf8_reads_and_writes_every_length`, `utf8_rejects_bad_bytes`, `wide_text_round_trips`, `writer_formats_numbers`. Number parsing ([manual](manual/stock.md)): `big_numbers_multiply_shift_and_divide`, `tens_table_brackets_every_power`, `scan_reads_whole_numbers`, `scan_reads_hex_numbers`, `scan_reports_how_much_of_a_real_it_used`, `scan_reads_known_hard_doubles`, `scan_reads_known_hard_floats`, `scan_rounds_random_decimals_to_the_nearest`, `scan_breaks_exact_ties_to_even`, `scan_handles_very_long_digit_strings`. Shortest number writing: `print_scale_finds_the_decimal_exponent`, `print_writes_known_doubles`, `print_writes_known_floats`, `print_round_trips_random_doubles`, `print_round_trips_random_floats`, `print_round_trips_powers_of_two_and_ten`, `print_picks_the_shortest_and_nearest_digits`, `writer_writes_shortest_reals`. String ids and paths are missing. |
| Bytes: copy, move, fill, compare | Done | `src/stock/memory/bytes` | `bytes_copy_fill_and_compare`, `bytes_move_handles_overlap` |
| Math: vectors, matrices, quaternions, 64-bit positions, fixed point, SIMD, own sin, cos, exp, log, pow | Partial | `src/stock/math` | Elementary functions within one ulp, same bits everywhere ([manual](manual/math.md#elementary-functions)): `trigonometry_is_within_one_ulp`, `exponentials_are_within_one_ulp`, `logarithms_are_within_one_ulp`, `powers_and_roots_are_within_one_ulp`, `hyperbolics_are_within_one_ulp`, `inverse_trigonometry_is_within_one_ulp`, `powers_follow_every_c99_special_case`, `atan2_follows_every_c99_special_case`, `exact_results_come_out_exact`, `function_outputs_match_their_golden_hashes`. Scalars ([manual](manual/math.md)): `scalar_signs_and_classes_read_the_bits`, `scalar_rounding_matches_whole_number_arithmetic`, `scalar_rounding_handles_halves_zeros_and_huge_values`, `scalar_min_max_and_clamp_order_zeros_and_skip_nan`, `scalar_lerp_remap_and_steps`, `scalar_fmod_is_exact`, `scalar_remainder_rounds_the_quotient_to_even`, `scalar_wrap_stays_inside_the_range`, `scalar_next_after_steps_one_value`, `scalar_split_and_scale_exponent_round_once`, `scalar_integer_conversions_saturate`. Vectors, matrices, quaternions and transforms ([manual](manual/math.md#vectors-matrices-quaternions-and-transforms)): `space_vectors_measure_and_combine`, `space_matrices_follow_the_conventions`, `space_matrices_invert`, `space_quaternions_rotate_like_matrices`, `space_euler_angles_turn_yaw_pitch_roll`, `space_transforms_match_their_matrices`, `space_math_keeps_its_bits`. 64-bit positions and fixed point ([manual](manual/math.md#64-bit-positions)): `space_positions_stay_precise_far_away`, `fixed_point_rounds_like_exact_arithmetic`. Geometry, color and SIMD are missing. |
| Threads: start, join, name, priority, pinning; locks, reader-writer locks, signals, semaphores, events, address wait; per-thread storage with end-of-thread hooks | Done | `src/os/threading/threads`, `src/os/threading/locks`, `src/os/threading/address_wait`, `src/os/threading/events`, `src/os/threading/thread_storage`, `src/os/windows/threads` | `threads_start_run_and_join`, `threads_carry_their_name_stack_priority_and_core`, `thread_blocks_are_separate_and_start_from_the_template`, `thread_end_hooks_run_once_for_each_thread`, `locks_keep_a_count_exact_under_contention`, `shared_locks_let_readers_in_together_and_writers_alone`, `signals_time_out_and_pass_a_queue_between_threads`, `semaphores_count_permits_and_release_sleepers`, `once_events_release_every_waiter_and_stay_set`, `auto_events_release_one_waiter_for_each_set`, `address_waits_sleep_until_the_value_changes`. Docs: `docs/manual/threads.md`. |
| Files: open files, whole-file helpers, safe replace, facts, folders, known places, path helpers, memory mapping, watching, async reads, mount table | Partial | `src/os/files/files`, `src/os/files/folders`, `src/os/windows/files` | Files and folders ([manual](manual/files.md)): `files_write_read_seek_and_truncate`, `files_read_and_write_at_offsets`, `whole_files_save_load_and_replace`, `file_facts_report_existence_kind_size_and_time`, `files_remove_rename_and_copy`, `missing_files_fail_with_not_found`, `files_held_without_sharing_report_busy`, `folders_where_files_are_expected_are_refused`, `closed_files_and_bad_requests_fail_cleanly`, `names_with_spaces_and_non_ascii_letters_work`, `paths_longer_than_260_characters_work`, `file_work_leaks_no_handles`, `folders_are_created_with_parents_and_removed`, `folder_listings_are_sorted_and_carry_facts`, `folder_walks_visit_the_whole_tree_in_order`, `known_places_are_found`. Path helpers in `src/stock/strings/paths`: `paths_join_and_split_into_parent_name_stem_and_extension`, `paths_normalize_dots_and_slashes`, `paths_know_absolute_from_relative`, `paths_relative_to_a_base`. Memory maps in `src/os/files/mapping`: `maps_read_a_file_and_write_through_to_it`, `maps_grow_empty_files_and_fail_cleanly`. Watching in `src/os/files/watching`: `watches_report_created_changed_renamed_and_removed`, `watches_turn_a_safe_replace_into_one_change`, `watches_see_new_folders_and_files_deep_in_the_tree`, `watches_fail_cleanly_and_stay_quiet_when_nothing_changes`. Async reads in `src/os/files/reading`: `reads_land_whole_at_their_offsets`, `waiting_reads_go_by_priority_then_order`, `reads_can_be_canceled_waiting_or_running`, `many_small_reads_all_arrive`, `uncached_reads_need_aligned_pieces`, `readers_stop_with_reads_in_flight`. The mount table is missing. |
| Jobs: work-stealing threads, parallel loops, fixed merge order, fibers | Partial | `src/jobs/queue`, `src/jobs/pool`, `src/jobs/loops`, `src/jobs/graph` | `jobs_queue_pops_newest_and_steals_oldest`, `jobs_queue_hands_each_job_out_once_while_stolen_from`, `jobs_pool_runs_every_job_once_at_any_size`, `jobs_start_jobs_and_wait_inside_jobs`, `jobs_come_from_threads_outside_the_pool`, `jobs_workers_sleep_when_idle_and_wake_promptly`, `jobs_pools_start_and_stop_again_and_again`, `jobs_survive_many_producers_and_stealers`, `parallel_for_covers_every_index_once`, `parallel_results_are_identical_for_any_worker_count`, `graph_orders_conflicting_tasks_as_declared`, `graph_runs_tasks_that_do_not_conflict_together`. Docs: `docs/manual/jobs.md`. Fibers are missing. |
| Data: JSON, CSV, XML, INI, scene text format, hashing, compression | Partial | `src/stock/essentials/endian`, `src/stock/codecs/crc`, `src/stock/codecs/adler`, `src/stock/codecs/sha`, `src/stock/codecs/base64`, `src/stock/codecs/hex`, `src/stock/codecs/huffman`, `src/stock/codecs/match`, `src/stock/codecs/inflate`, `src/stock/codecs/deflate` | Checksums, SHA, byte encodings and DEFLATE ([manual](manual/codecs.md)): `endian_reads_and_writes_both_orders`, `crc32_matches_the_published_check_values`, `crc32c_matches_the_rfc_3720_vectors`, `crc_continues_across_pieces`, `adler32_matches_hand_worked_sums`, `adler32_survives_long_runs_of_high_bytes`, `sha_constants_come_out_as_published`, `sha1_matches_the_fips_vectors`, `sha256_matches_the_fips_vectors`, `sha512_matches_the_fips_vectors`, `sha_digest_does_not_depend_on_piece_sizes`, `base64_matches_the_rfc_4648_vectors`, `base64_url_and_bare_forms`, `base64_rejects_malformed_text`, `base64_round_trips_every_short_length`, `hex_round_trips_and_rejects_bad_digits`, `huffman_lengths_are_complete_and_limited`, `inflate_reads_hand_checked_streams`, `inflate_reads_gzip_header_fields_and_members`, `inflate_rejects_malformed_streams`, `deflate_writes_the_known_small_streams`, `deflate_round_trips_varied_data`, `deflate_thorough_beats_fast_on_text`, `inflate_survives_flipped_and_cut_streams`, `inflate_survives_random_bytes`. JSON in `src/stock/formats/json` ([manual](manual/formats.md#json)): `json_reads_every_kind_of_value`, `json_accepts_what_the_standard_allows`, `json_refuses_what_the_standard_refuses`, `json_options_allow_comments_and_trailing_commas`, `json_writes_and_reads_back`, `json_reports_where_it_failed`, `json_survives_damaged_input`. Fast hashing: `hash_bytes_spreads_and_repeats`. CSV and INI in `src/stock/formats/csv` and `src/stock/formats/ini` ([manual](manual/formats.md#csv)): `csv_reads_fields_quotes_and_line_ends`, `csv_refuses_broken_quotes`, `csv_writes_and_reads_back`, `ini_reads_sections_keys_and_comments`, `ini_refuses_broken_lines`, `ini_writes_and_reads_back`, `tables_text_survive_damaged_input`. XML in `src/stock/formats/xml` ([manual](manual/formats.md#xml)): `xml_reads_elements_attributes_and_text`, `xml_refuses_what_is_not_well_formed`, `xml_writes_and_reads_back`, `xml_reports_where_it_failed`, `xml_survives_damaged_input`. The line format in `src/stock/formats/lines` ([manual](manual/formats.md#lines)): `lines_read_words_numbers_text_and_references`, `lines_refuse_broken_lines`, `lines_write_and_read_back`, `lines_survive_damaged_input`. Lathe's own compressors are missing. |
| Unicode: categories, case, normalization, line breaking, bidirectional text | Missing | | |
| Window: fullscreen, borderless, monitors, DPI, HDR, cursor, clipboard, drag and drop, IME | Partial | `src/os/window/window`, `src/os/window/window_events`, `src/os/window/monitors`, `src/os/window/window_feed`, `src/os/windows/window` | `window_opens_hidden_with_its_size_title_and_handle`, `window_moves_and_resizes_with_events`, `windows_get_their_own_events`, `window_shown_without_activation_never_takes_focus`, `window_translates_maximize_restore_and_dpi_changes`, `monitors_list_the_primary_first_with_work_areas`, `window_goes_fullscreen_on_a_monitor_and_back`, `window_closed_with_events_waiting_drops_them`, `cursors_are_made_from_pixels_and_chosen_per_window`. Windows with events, several at once, per-monitor DPI, monitors, borderless full screen, the native handle, frames kept running during a drag, cursors. Dropped files and IME composition are written but have no test yet; clipboard and HDR are missing. [Manual](manual/window.md) |
| Devices: keyboard, mouse, pen, touch, gamepads, wheels | Partial | `src/os/window/window_input`, `src/os/window/keys` | Keyboard and mouse ([manual](manual/window.md#keyboard-and-mouse)): `keys_map_scan_codes_both_ways`, `key_messages_become_key_events_with_repeats`, `held_modifiers_ride_on_later_events`, `text_messages_join_surrogates_and_drop_controls`, `typed_characters_carry_their_letters`, `mouse_messages_become_mouse_events`, `losing_focus_releases_held_keys`. Raw mouse motion has no test yet. Game pad reports in `src/os/devices/pads` and `src/os/devices/hid` ([manual](manual/pads.md)): `pads_dualshock_usb_reads_every_control`, `pads_dualshock_bluetooth_checks_the_crc`, `pads_dualsense_reads_every_control_on_both_links`, `pads_switch_reads_buttons_sticks_motion_and_battery`, `hid_descriptor_reads_a_gamepad_layout`, `hid_descriptor_refuses_hostile_descriptors`, `hid_descriptor_survives_random_bytes`, `pads_generic_reads_every_button_hat_and_axis`. XInput pads from the system in `src/os/devices/pads/xinput` and `src/os/devices/pads/pad_hub`: `pads_xinput_reads_every_control`, `pads_xinput_describes_kinds_and_batteries`, `pads_hub_follows_plugs_presses_and_rumble`, `pads_hub_opens_the_system_reader`. Reading HID pads from the system, lights, pen, touch and wheels are missing. |
| Sound device | Partial | `src/os/devices/sound_device`, `src/os/windows/sound` | `sound_devices_list_with_names_and_formats`, `sound_output_asks_for_frames_while_running`, `sound_open_refuses_unknown_devices`. Output and input streams on WASAPI with device-change notices; ALSA and PulseAudio are missing. [Manual](manual/sound.md) |
| Sockets | Missing | | |
| Startup, console, clock, process, arguments | Done | `src/program/entry`, `src/os/start/runtime`, `src/os/process/console`, `src/os/time/clock`, `src/os/process/control`, `src/os/process/arguments` | `arguments_split_like_windows`, `clock_moves_forward`; the runner itself uses the console and clock |
| System libraries, machine-wide locks, environment variables | Done | `src/os/process/library`, `src/os/process/machine_lock`, `src/os/process/environment` | `library_opens_and_finds_symbols`, `machine_lock_takes_and_gives_back`, `environment_sets_reads_and_clears` |
| Child processes: quoted arguments, folder, environment, captured output and error, fed input, time limits, kill, no child outliving Lathe | Done | `src/os/process/spawn`, `src/os/windows/spawn` | `spawn_quotes_hostile_arguments_back_exactly`, `spawn_captures_a_megabyte_on_both_streams`, `spawn_feeds_input_larger_than_the_pipe`, `spawn_reports_the_exit_code`, `spawn_waits_with_a_time_limit_and_kills`, `spawn_passes_the_folder_and_environment`, `spawn_kills_children_when_their_parent_exits`, `spawn_runs_many_at_once_on_one_hub`, `spawn_fails_cleanly_for_a_missing_program`. Docs: `docs/manual/os.md`. |
| Self-test runner with a leak check per test | Done | `src/tests/suite`, `src/tests/runner`, `src/tests/areas` | Every run |

## World

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Entities in chunks, add and remove without stalls, per-entity buffers | Partial | `src/world/types`, `src/world/entities`, `src/world/tables`, `src/world/world` | Type records, ids, tables and chunks ([manual](manual/world.md)): `world_types_describe_their_layout`, `world_types_refuse_bad_records`, `world_entities_reuse_ids_last_freed_first`, `world_rows_stay_packed_in_chunks`, `world_components_move_between_tables`, `world_writes_mark_their_chunks`. Deferred changes ([manual](manual/world.md#deferred-commands)): `world_commands_apply_in_a_fixed_order`. The store for per-entity buffers and texts ([manual](manual/world.md#the-store)): `store_hands_out_and_reuses_blocks`, `store_resizes_in_place_or_by_moving`, `store_holds_texts`, `store_follows_components_and_snapshots`. The editor view of entities and their chunks comes with the editor in stage 3. |
| Queries compiled from system signatures, change filters | Partial | `src/world/queries` | Queries with read, write, with, without and changed terms ([manual](manual/world.md#queries)): `world_queries_match_and_walk_chunks`, `world_queries_skip_unchanged_chunks`. The generator reads queries from system signatures ([manual](manual/reflect.md#the-model)): `generator_model_reads_a_module`. Change filters in signatures are missing. |
| Schedule: phases, ordering, deferred commands in a fixed order | Partial | `src/world/commands`, `src/world/schedule` | Deferred commands applied by system, chunk and row ([manual](manual/world.md#deferred-commands)): `world_commands_apply_in_a_fixed_order`. Phases, ordering and the run on jobs ([manual](manual/world.md#systems-and-the-schedule)): `schedule_orders_by_constraints_then_module_then_declaration`, `schedule_refuses_bad_constraints`, `schedule_applies_commands_between_phases`, `schedule_on_jobs_matches_one_by_one`. Splitting one system's chunks across cores is missing. |
| Hierarchy, 2D and 3D transforms, 64-bit positions | Partial | `src/world/links/hierarchy`, `src/world/links/transforms` | Links, ordered children and transforms worked parents first in 64-bit positions ([manual](manual/world.md#links-hierarchy-and-transforms)): `links_keep_ordered_children`, `links_refuse_loops_and_read_dead_as_none`, `links_destroy_whole_trees`, `transforms_combine_parents_first`, `transforms_work_in_2d`. Remapping links when patterns and scenes load, and the hierarchy view, come later in stages 2 and 3. |
| Events, timers, tick-side state machines | Partial | `src/world/events`, `src/world/resources` | Events read in the phase after they are written, and resources ([manual](manual/world.md#resources-and-events)): `world_resources_and_events`. Timers and state machines are missing. |
| Patterns: nesting, overrides, variants, apply and revert | Partial | `src/world/patterns` | A library of patterns kept as scenes, placing trees, overrides kept through changes, revert, apply, nesting and variants with changes running outward ([manual](manual/world.md#patterns)): `patterns_place_trees`, `patterns_keep_overrides_through_changes`, `patterns_revert_and_apply`, `patterns_nest_and_vary`. Placing patterns from game code through commands, and the editor view, are missing. |
| Scenes: text files with stable ids, several loaded at once | Partial | `src/world/lines` | Worlds written and read as lines, one fact per line ([manual](manual/world.md#scenes-as-lines)): `scene_lines_round_trip_a_world`, `scene_lines_change_one_line_per_fact`, `scene_lines_refuse_bad_scenes`. Stable ids, entities in id order, several scenes in one world with links between them, saving and unloading one at a time ([manual](manual/world.md#scenes)) in `src/world/scenes`: `scenes_keep_ids_through_saves`, `scenes_change_only_the_lines_that_changed`, `scenes_load_several_at_once`. The editor's scene view is missing. |
| Snapshots: copy, diff, restore | Partial | `src/world/snapshots` | Copy, restore, tick-state hash, row diffs and the ring ([manual](manual/world.md#snapshots)): `snapshots_restore_the_world_exactly`, `snapshots_hash_only_tick_data`, `snapshots_compare_finds_changed_rows`, `snapshots_rewind_and_replay`. Copying only the arrays written since a base snapshot is missing. |
| Rewind as a game feature and as a debugger | Missing | | |
| Replays with a state hash per tick | Partial | `samples/ember/replay`, `samples/ember/arena` | Ember ([manual](manual/samples.md#ember)): `ember_arena_is_deterministic`, `ember_replay_round_trips`, `ember_replay_refuses_damaged_files`, `ember_random_input_keeps_the_arena_sane`; the recorded run's final hash is a constant checked in debug and release. World replays with a hash every tick in `src/world/replays` ([manual](manual/world.md#replays)): `replays_play_back_to_the_same_hashes`, `replays_find_the_first_tick_that_differs`, `replays_refuse_damaged_files`. Ember as modules records and replays with every tick's hash the same ([manual](manual/samples.md#ember-as-modules)): `ember_modules_replay_identically`. Pointing at the first system and field that differ, and the Linux comparison, are missing. |
| Several worlds in one process | Partial | `src/world/world` | A world holds no global state; tests run many side by side and restore one world's snapshot into another: `snapshots_restore_the_world_exactly`, `snapshots_hash_only_tick_data`. A server and clients sharing one editor process come with networking. |

## Game code

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| `sdk/lathe.h`: one header, no standard headers | Partial | `sdk/lathe`, `src/code/loader/host` | The SDK's types, queries with structured bindings, commands, events, resources and the engine table ([manual](manual/sdk.md)): `modules_register_types_and_systems`, `modules_run_systems_through_the_sdk`. Drawing, sound cues, the view resource and the engine's math ([manual](manual/sdk.md#output)): `driver_draws_and_plays_through_the_sdk`. Filters in queries, behaviors, enums and asset handles are missing. |
| Attributes for components, resources, events, systems, behaviors, fields | Partial | `src/code/reflect/model` | Components, tags, resources, events, values, systems with phases and order, and renamed fields are read and checked ([manual](manual/reflect.md#the-model)): `generator_model_reads_a_module`, `generator_model_reports_mistakes`. Behaviors are missing, and the inspector and network field attributes are accepted but not used yet. |
| Reflection generator | Partial | `src/code/reflect` | Tokens, preprocessor lines and constant expressions ([manual](manual/reflect.md)): `tokens_read_every_number_form`, `tokens_read_every_operator_and_digraph`, `source_reads_only_the_taken_branches`, `constants_evaluate_integer_expressions`, `tokens_survive_garbage_truncation_and_deep_nesting`. The declaration reader ([manual](manual/reflect.md#declarations)): `declarations_read_components_and_systems`, `declarations_read_enums_nesting_and_templates`, `declarations_report_what_they_cannot_read`, `declarations_survive_any_tokens`. The model, its checks and the generated registration and glue ([manual](manual/reflect.md#the-model)): `generator_model_reads_a_module`, `generator_model_reports_mistakes`, `generator_suggests_close_names`, `generator_emits_registration_and_glue`, `generator_orders_records_first`. Compiling the generated code into a running module comes with the build driver and loader. |
| Systems scheduled across cores from their signatures | Partial | `src/world/schedule`, `src/code/loader/host` | Module systems join the schedule with their reads and writes and run on jobs: `modules_run_systems_through_the_sdk`, `schedule_on_jobs_matches_one_by_one`. Reading the access sets from signatures comes with the generator. |
| Modules as DLLs in development, one executable when shipped | Partial | `src/code/build/driver`, `src/code/loader/load` | A module builds into a DLL that imports nothing, loads from a copy and runs its systems in the world ([manual](manual/sdk.md#loading-a-module)): `driver_builds_loads_and_runs_a_module`. Linking modules into one shipped executable is missing. |
| Build driver with compile commands and IDE project output | Partial | `src/code/build/tools` | Tool finding and `lathe doctor` ([manual](manual/build.md)): `tools_search_follows_the_order`, `tools_read_the_visual_studio_setup_file`, `tools_found_here_report_their_versions`. Compiling and linking a module, builds of only what changed, and clang's and lld's messages as problems ([manual](manual/build.md#building-a-module)): `driver_reads_dependency_files`, `driver_reads_clang_and_lld_diagnostics`, `driver_builds_loads_and_runs_a_module`, `driver_builds_only_what_changed`, `driver_reports_errors_with_places`. `compile_commands.json`, a Visual Studio project with debugger settings and a solution written with every build ([manual](manual/build.md#your-own-editor-and-debugger)): `driver_writes_compile_commands_and_a_project`. Opening them from the editor ([manual](manual/workshop.md#code-in-visual-studio)): `space_opens_code_in_visual_studio`. The editor's build view is missing. |
| Own C++ compiler and linker (stage 5b): preprocessor, parser, checker, IR and optimizer, x86-64 code, PE modules with debug information; game code first, then the engine, so clang and lld are no longer needed | Partial | `src/code/compile` | Interned names and the preprocessor ([manual](manual/compiler.md#the-preprocessor)): `names_intern_once_and_keep_keywords_first`, `expand_replaces_object_and_function_macros`, `expand_stringizes_and_pastes`, `expand_paints_names_that_would_recurse`, `expand_spreads_variadic_arguments`, `expand_evaluates_conditions`, `expand_reports_errors_with_places`, `expand_includes_files_once`, `expand_refuses_runaway_input`, `expand_survives_mutated_source`. The parser, checker, IR, optimizer, code generation and linker are next |
| Live code with state kept and struct migration | Partial | `src/world/binary`, `src/code/live` | Struct migration by field name: `binary_converts_changed_layouts`. Building, swapping at a tick boundary with every entity and resource kept, conversion of changed components, keeping the old code when a build fails, and rolling back a bad first tick ([manual](manual/live.md)): `live_swaps_code_and_keeps_state`, `live_converts_changed_components`, `live_rolls_back_a_bad_first_tick`, `live_keeps_running_code_when_a_build_fails`, `live_refuses_a_swap_that_cannot_schedule`. Watching a module's folder and building in the background, on Ember as modules ([manual](manual/samples.md#ember-as-modules)): `ember_modules_change_while_running`. The editor's view of a swap is missing. |
| Errors as values with entity and field reports | Missing | | |
| Coroutines for frame-side sequences | Missing | | |
| Templates for new components, systems, behaviors, modules | Missing | | |

## GPU layer and shader language

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Device layer on Vulkan | Partial | `src/gpu/device`, `src/gpu/vulkan/calls`, `src/gpu/vulkan/opening`, `src/gpu/vulkan_api` | Opening a device ([manual](manual/gpu.md)): `gpu_adapters_list_with_names_and_reasons`, `gpu_device_opens_the_discrete_adapter_first`, `gpu_device_reports_limits_and_features`, `gpu_device_open_refuses_bad_choices`, `gpu_device_opens_by_index_and_by_name`, `gpu_device_handles_go_stale_after_close`. Resources, frames and copies in `src/gpu/handles`, `src/gpu/formats`, `src/gpu/resources`, `src/gpu/frames`, `src/gpu/vulkan/memory`, `src/gpu/vulkan/objects`, `src/gpu/vulkan/submit`: `gpu_handles_catch_stale_values`, `gpu_formats_know_their_sizes_and_encode_known_values`, `gpu_buffers_round_trip_through_upload_and_readback`, `gpu_textures_round_trip_every_mip_and_layer`, `gpu_every_color_format_clears_and_reads_back`, `gpu_depth_formats_clear_and_read_back`, `gpu_destroyed_objects_wait_for_the_gpu`, `gpu_bad_resources_and_copies_are_refused`. Pipelines, passes, draws and surfaces in `src/gpu/pipelines`, `src/gpu/drawing`, `src/gpu/surfaces` and their Vulkan forms: `gpu_triangle_lands_with_clip_space_y_up`, `gpu_vertex_colors_blend_across_the_triangle`, `gpu_drawing_refuses_misuse`, `gpu_surface_presents_frames_to_a_hidden_window`. Compute with uniforms and storage buffers: `shade_compute_matches_the_cpu`. Timestamps, background pipelines, recording on several threads and the call checker are missing. |
| Device layer on the processor reference | Partial | `src/gpu/reference` | The whole backend table without hardware, matching Vulkan pixel for pixel on depth, culling, strips, scissor, sprites with blending and a perspective textured quad ([manual](manual/gpu.md#the-reference-backend)): `reference_device_opens_without_hardware`, `reference_copies_round_trip_exactly`, `reference_draws_the_triangle_test`, `reference_matches_vulkan_on_scenes`. Multisampling, compressed formats, stencil tests, wide lines and seamless cube filtering are missing, and it runs on one thread. |
| Device layer on Direct3D 12 | Missing | | |
| Device layer on Metal | Missing | | |
| Shader language: lexer and parser with several errors per run | Done | `src/shade/lexer`, `src/shade/parser`, `src/shade/syntax` | `shade_lexer_reads_every_mark_and_keyword`, `shade_lexer_reads_numbers_exactly`, `shade_lexer_reports_bad_characters_and_numbers`, `shade_parser_follows_operator_precedence`, `shade_parser_reads_statements`, `shade_parser_reads_every_declaration`, `shade_parser_reports_several_errors_with_places`, `shade_parser_survives_truncated_input`, `shade_parser_survives_garbage_and_deep_nesting` |
| Shader language: checker (names, types, overloads, conversions, stage rules, folding, options, imports) | Done | `src/shade/checker`, `src/shade/expressions`, `src/shade/calls` | `shade_checker_accepts_well_formed_shaders`, `shade_checker_reports_each_rule_with_its_message`, `shade_checker_folds_options_and_constants`, `shade_checker_reports_many_errors_in_one_run` ([manual](manual/shade.md#the-checkers-rules)) |
| Shader language: layout and reflection | Done | `src/shade/layout` | `shade_layout_follows_std140_for_uniforms`, `shade_layout_follows_std430_for_buffers`, `shade_layout_gives_sets_bindings_and_draw_constants`, `shade_layout_matches_locations_between_stages` ([manual](manual/shade.md#layout)) |
| Shader language: IR, optimizer | Missing | | |
| SPIR-V target | Done | `src/shade/spirv/emit`, `src/shade/spirv/code`, `src/program/shading` | `shade_spirv_modules_are_well_formed`, `shade_spirv_output_is_stable_and_follows_options`, `shade_compute_matches_the_cpu`, `shade_sprites_draw_with_compiled_shaders` ([manual](manual/shade.md#spir-v)) |
| DXIL target | Missing | | |
| Metal text target | Missing | | |
| Processor reference for every shader | Done | `src/shade/processor` | `processor_runs_the_compute_test_like_the_cpu`, `processor_runs_the_sprite_shaders`, `processor_samples_like_vulkan`, `processor_refuses_bad_modules_and_endless_loops`, `shade_probe_matches_the_processor` ([manual](manual/shade.md#the-processor-reference)) |
| Frame graph | Partial | `src/graphics/graph` | Passes with declared reads and writes, culling, kept order, a texture pool with reuse inside and across frames, load and store choices, text dump ([manual](manual/graphics.md#frame-graph)): `graph_culls_passes_nothing_uses`, `graph_reuses_memory_between_lifetimes`, `graph_picks_load_and_store_choices`, `graph_refuses_bad_orders`, `graph_draws_through_a_transient_texture`. Buffers, recording on several jobs and the frame-debugger picture are missing. |
| Pipeline variants, disk cache, background compile | Missing | | |
| Async readback | Missing | | |

## 2D drawing

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Sprites: batching, atlases, 9-slice, sorting | Partial | `src/graphics/sprites`, `src/graphics/shaders` | 32-byte instances, one strip quad each, layers and order keys with a stable radix sort, batching by page, fill on the job pool, pivots, rotation, flips, tints ([manual](manual/graphics.md#sprites)): `sprites_sort_by_layer_and_batch_by_page`, `sprite_instances_pack_into_32_bytes`, `sprites_draw_exactly_on_the_reference`, `sprites_match_vulkan`; budget in `lathe --measure sprites`. Atlas packing, 9-slice and tiled sprites and custom sprite materials are missing. |
| Shapes: boxes, rounded boxes, ellipses, lines, outlines, gradients, paths | Partial | `src/graphics/shapes`, `src/graphics/instances` | One instanced quad per shape resolved by signed distance, anti-aliased over one pixel at any scale ([manual](manual/graphics.md#shapes)): `shape_helpers_place_lines_and_circles`, `shapes_resolve_edges_on_the_reference`, `shapes_match_vulkan`. Scene shapes: the built-in `shape_2d` component, drawn by the engine through a `camera_2d` in the editor's views and in shipped games, with no game code ([manual](manual/play.md#shapes-and-cameras)): `drawing_places_shapes_in_the_view`, `drawing_types_match_the_sdk`. Filled and stroked paths with curves, and texture fills, are missing. |
| Canvas: immediate drawing in order, clips, transforms | Partial | `src/graphics/canvas` | Shapes, sprites and text drawn in the order given, box clips as scissors, a transform stack ([manual](manual/graphics.md#canvas)): `canvas_keeps_order_clips_and_transforms`, `canvas_matches_vulkan`. Clips shaped other than boxes (stencil) are missing. |
| Sprite animation | Missing | | |
| Bones in 2D with a rig editor | Missing | | |
| Tiles: square, isometric, hexagonal, auto-tiling | Missing | | |
| Vector art and vector animation | Missing | | |
| Text: font reader, shaping, bidirectional lines, color glyphs, built-in font | Partial | `src/fonts` | Font reader for TrueType, CFF and collections ([manual](manual/fonts.md)): `built_font_opens_with_its_metrics`, `composite_glyphs_place_their_parts`, `cff_charstrings_handle_every_curve_operator`, `cmap_formats_six_thirteen_and_fourteen_map_codes`, `collections_open_each_face`, `truncated_fonts_never_read_outside`, `corrupted_fonts_never_crash`. Exact-coverage rasterizer, glyph atlas and simple layout with kerning and word wrap in `src/fonts/raster`, `src/fonts/text`: `raster_covers_whole_pixels_exactly`, `raster_splits_pixels_by_area`, `raster_fills_by_winding`, `raster_places_a_glyph_bitmap`, `atlas_packs_each_glyph_once`, `layout_places_glyphs_with_kerning_and_lines`; drawn by `src/graphics/glyphs`: `glyphs_draw_text_on_the_reference`, `glyphs_match_vulkan`. The built-in Lathe Pixel font, made by code in `src/fonts/builtin/pixel`: `pixel_font_lands_on_whole_pixels`. Shaping, bidirectional lines, color glyphs, distance fields and the interface typeface are missing. |
| 2D light with normal and height maps, soft shadows | Missing | | |
| 2D global light | Missing | | |
| Pixel art pipeline | Missing | | |
| Glyph grids | Missing | | |
| Makers: pixel painter, tile and palette editors, sound maker, tracker | Missing | | |

## 3D drawing

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| GPU-driven geometry with occlusion culling and a visibility buffer | Missing | | |
| Virtual geometry with classic LOD as the fallback | Missing | | |
| Materials and the material graph | Missing | | |
| Lights: sun, point, spot, area, sky, clustered lists | Partial | `src/graphics/meshes`, `src/play/drawing` | A sun from `light_3d` with a soft sky light on solids drawn by `mesh_3d` through a `camera_3d` ([manual](manual/play.md#solids-and-3d-cameras), picture `docs/media/room.png`): `meshes_solids_are_closed_and_unit_sized`, `meshes_draw_lit_solids_with_depth`, `drawing_places_meshes_for_a_camera`. Point, spot, area and sky lights and clustered lists are missing. |
| Shadows: virtual shadow maps, contact, ray-traced | Missing | | |
| Global light, baked tier | Missing | | |
| Global light, dynamic tier for any GPU | Missing | | |
| Global light, ray-traced tier with own denoiser | Missing | | |
| Reflections | Missing | | |
| Path tracer | Missing | | |
| Volumes: fog, shafts, clouds, smoke | Missing | | |
| Sky and water | Missing | | |
| Terrain, planet terrain, foliage | Missing | | |
| Effects graph | Missing | | |
| Stylized: toon, outlines, hatching, shading normals, stepped animation | Missing | | |
| Post: anti-aliasing, upscaler, depth of field, motion blur, bloom, exposure, grading, HDR | Missing | | |
| Views: split screen, picture in picture, render to texture | Missing | | |
| Decals, skinning, morphs, crowds, hair, splats, impostors | Missing | | |

## The 2D and 3D mix

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Flats | Missing | | |
| Turned sprites | Missing | | |
| Pixel-mode meshes | Missing | | |
| Depth sprites | Missing | | |
| Painted scenes | Missing | | |
| Flatten | Missing | | |
| Plane physics | Missing | | |
| Billboards with correct shadows | Missing | | |
| Era looks | Missing | | |
| Mixed resolution | Missing | | |

## Simulated worlds

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Grain | Missing | | |
| Voxels with destruction | Missing | | |
| Sculpt volumes | Missing | | |
| Living terrain | Missing | | |
| Fluids | Missing | | |
| Procedural kit | Missing | | |

## Animation

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Clips, curves, events, compression | Missing | | |
| Graphs: state machines, blend spaces, layers, masks | Missing | | |
| IK | Missing | | |
| Motion matching | Missing | | |
| Retargeting | Missing | | |
| Physics blend and active ragdolls | Missing | | |
| Faces and lip sync | Missing | | |
| Procedural motion | Missing | | |
| Sequencer | Missing | | |

## Physics

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Shapes and convex decomposition | Missing | | |
| Collision detection with continuous handling | Missing | | |
| Solver, islands, sleeping, fixed order across cores | Missing | | |
| Joints | Missing | | |
| Queries | Missing | | |
| Character controllers | Missing | | |
| Vehicles | Missing | | |
| Cloth, ropes, soft bodies | Missing | | |
| Destruction | Missing | | |
| Portals and moving frames | Missing | | |

## Sound

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Mixer, buses, sends, snapshots, streaming | Partial | `src/sound/mixing`, `src/sound/sources/clip`, `src/sound/effects/limiter` | Mixer ([manual](manual/sound.md#mixer)): `mixer_one_sine_equals_two_at_half_gain`, `mixer_voice_is_silent_before_its_start_sample`, `mixer_loops_without_a_seam`, `mixer_fades_move_in_bounded_steps`, `mixer_virtual_voice_returns_at_the_right_position`, `mixer_limiter_holds_the_peak`, `mixer_buses_apply_gain_mute_solo_and_sends`, `mixer_refuses_send_cycles_and_bad_voices`, `mixer_mix_never_allocates`, `mixer_queue_keeps_order_across_threads`, `resampler_round_trip_keeps_a_sweep_clean`. Snapshots and streaming voices are missing. |
| Effects | Missing | | |
| Spatial sound with own head model, occlusion, reverb zones | Missing | | |
| Music with beat-synced transitions | Missing | | |
| Sound clock and latency calibration | Missing | | |
| Synthesis graph | Missing | | |
| Formats: WAV, FLAC, Vorbis, Opus, MP3, ADPCM, MOD, XM, IT, MIDI | Partial | `src/sound/formats/wav` | WAV read and written ([manual](manual/sound.md#wav-files)): `wav_round_trips_every_kind`, `wav_reads_other_depths_and_skips_chunks`, `wav_refuses_damaged_files`, `wav_survives_random_damage`. FLAC, Vorbis, Opus, MP3, ADPCM, the tracker formats and MIDI are missing. |
| Voice chat | Missing | | |

## Input

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Actions and contexts | Partial | `src/input/devices`, `src/input/actions`, `src/input/maps` | Actions, bindings, chords, holds, taps, dead zones, curves, contexts and the action file ([manual](manual/input.md)): `actions_read_and_write_back`, `actions_refuse_broken_lines`, `actions_sample_sticks_axes_and_buttons`, `actions_press_hold_and_tap`, `actions_follow_chords_and_contexts`, `actions_fill_the_input_resource`. Context priorities and the editor view are missing. |
| Rebinding with device glyphs | Partial | `src/input/actions` | Catching a key, button or axis and rebinding ([manual](manual/input.md#rebinding)): `actions_capture_for_rebinding`. The screen and device glyphs are missing. |
| Recording | Partial | `src/world/replays` | The `input` resource recorded every tick with the world's hash: `replays_play_back_to_the_same_hashes`, `ember_modules_replay_identically`. Fuzzing from recordings is missing. |
| Haptics | Missing | | |
| Motion inputs | Missing | | |

## Interface

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Core tree and immediate-style API | Partial | `src/gui/nodes`, `src/gui/widgets` | Nodes kept between frames and matched by id, built by immediate calls; labels, buttons, selectable rows, viewports, sliders, and text fields with focus, keyboard editing and hints ([manual](manual/gui.md)): `gui_ids_follow_keys`, `gui_buttons_click_once`, `gui_fields_edit_and_commit`, `gui_fields_show_a_hint_while_empty`, `gui_sliders_follow_the_pointer`, `gui_viewports_draw_inside_their_box`. Checkboxes, menus, trees, drag and drop and the other widgets are missing. |
| Layout | Partial | `src/gui/layout` | Rows and columns with gaps, padding, fixed sizes, growth by weight and alignment, on whole pixels ([manual](manual/gui.md#layout)): `gui_lays_out_rows_and_columns`. Scrolling columns that clip their children for drawing and for the pointer, used by the hierarchy and the inspector: `gui_scrollers_scroll_and_clip`. Grids, anchors and virtual lists are missing. |
| Style, themes, transitions | Partial | `src/gui/style`, `src/gui/paint` | Dark and light themes from one table of tones and sizes, painted through the canvas ([manual](manual/gui.md#themes)): `gui_paints_on_the_reference`. Rules per class and state, and transitions, are missing. |
| Content: text, images, vector, video, 3D views | Missing | | |
| Binding | Missing | | |
| Navigation | Missing | | |
| World interface | Missing | | |
| Languages | Missing | | |
| Access | Missing | | |
| Designer | Missing | | |

## AI and navigation

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Navigation meshes, links, areas, 2D navigation | Missing | | |
| Paths and flow fields | Missing | | |
| Crowds | Missing | | |
| Behavior trees, state machines, utility, planners | Missing | | |
| Senses and world queries | Missing | | |
| Bots | Missing | | |

## Networking

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Transport with own encryption | Missing | | |
| Replication | Missing | | |
| Prediction and lag compensation | Missing | | |
| Rollback | Missing | | |
| Lockstep | Missing | | |
| Servers: headless build, relay, lobby, matchmaker | Missing | | |
| Network simulator and several clients in the editor | Missing | | |
| Replays and spectating | Missing | | |
| Join codes | Missing | | |

## World building

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Streaming with merged far geometry | Missing | | |
| Large worlds | Missing | | |
| Placement graph and splines | Missing | | |
| Blockout brushes | Missing | | |
| Portals | Missing | | |
| Nested scenes | Missing | | |
| Weather | Missing | | |

## Gameplay kits

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Cameras | Missing | | |
| Characters | Missing | | |
| Abilities | Missing | | |
| Items and saves | Missing | | |
| Dialogue and quests | Missing | | |
| Genre kits | Missing | | |

## Assets and builds

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Asset database | Missing | | |
| Importers: models | Missing | | |
| Importers: images | Partial | `src/image/picture`, `src/image/convert`, `src/image/transfer`, `src/image/curves`, `src/image/arrange`, `src/image/resize`, `src/image/output`, `src/image/bmp`, `src/image/tga`, `src/image/png` | Pictures ([manual](manual/images.md)): `curve_functions_match_known_values`, `srgb_transfer_is_the_exact_curve`, `picture_layouts_describe_their_pixels`, `picture_copies_moves_and_compares`, `picture_converts_between_layouts`, `picture_gray_comes_from_linear_light`, `picture_changes_between_srgb_and_linear`, `alpha_premultiplies_in_linear_light`, `pictures_flip_and_rotate`, `pictures_crop_paste_and_pad`, `resize_box_averages_in_linear_light`, `resize_filters_weigh_like_their_kernels`, `resize_keeps_flat_and_same_size_pictures`, `mip_chain_halves_down_to_one_pixel`. BMP and TGA: `bmp_reads_palette_depths`, `bmp_reads_true_color_and_bit_fields`, `bmp_reads_run_length_pixels`, `bmp_writes_and_reads_back`, `bmp_refuses_damaged_files`, `tga_reads_true_color_gray_and_both_origins`, `tga_reads_color_maps_and_run_length`, `tga_follows_the_extension_alpha_kind`, `tga_writes_and_reads_back`, `tga_refuses_damaged_files`. PNG in `src/image/png`: `png_round_trips_every_layout`, `png_reads_small_depths_palettes_and_keys`, `png_reads_interlaced_files`, `png_refuses_damaged_files`. JPEG, GIF, HDR, DDS, KTX2, EXR, PSD and WebP are missing. |
| Importers: 2D tools | Missing | | |
| Importers: fonts and data | Missing | | |
| Kiln link | Missing | | |
| Cooking with own texture and mesh encoders | Missing | | |
| Hot reload of every asset type | Missing | | |
| Packs and patches | Missing | | |
| Ship for Windows | Partial | `src/ship`, `src/play`, `src/program/shipping`, `src/program/running` | `lathe ship` builds the game code optimized and bundles the player, the module, the scene, the action file and a game file; the bundle's program runs the game on its own, through the same play code as the editor, and ends with the same world hash ([manual](manual/ship.md), picture `docs/media/shipped.png`): `ship_bundles_run_on_their_own`, `ship_manifests_read_back`, `ship_manifests_refuse_mistakes`, `ship_refuses_what_it_cannot_ship`. The editor ships the open project with its Ship button or the `game_ship` action: `project_ships_from_the_editor`. The Ship view shows the parts, the folder, and after each ship the time, the check's hash and every file with its size ([manual](manual/ship.md#the-ship-view), picture `docs/media/ship-view.png`): `shell_ship_view_reports`. Cooked content, sound in shipped games, icons, an installer and a player without the editor inside are missing. |
| Ship for Linux | Missing | | |
| Ship for the web | Missing | | |
| Ship for Android and Chrome OS | Missing | | |
| Ship for macOS and iOS | Missing | | |
| Mods | Missing | | |
| Unity import | Missing | | |

## Editor

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Shell: docked tab views, workspaces, finder, shortcuts, undo, project hub | Partial | `src/workshop/journal` | Undo, redo, grouped steps and the saved point through the journal ([manual](manual/workshop.md#the-journal)): `journal_undoes_and_redoes_every_change`, `journal_groups_a_drag_into_one_step`, `journal_tracks_the_saved_point`, `journal_refuses_bad_changes`. A project file that names the game's scene, module, action file and window, opened with `--project` ([manual](manual/workshop.md#projects)): `project_reads_and_resolves_paths`, `project_refuses_mistakes`. Shortcuts from each action's definition, run on the selection, and the console's command line that finds, completes and runs actions ([manual](manual/workshop.md#the-editor-window)): `shell_shortcuts_and_the_console`. A start page with the recent and sample projects and a new project from the 2D starter (`src/workshop/hub`, `src/workshop/starter`, [manual](manual/workshop.md#the-start-page), picture `docs/media/start.png`): `project_hub_finds_and_remembers`, `project_starter_ships_and_plays`, `shell_start_page_opens_and_makes_projects`, `editing_opens_a_project_from_the_start_page`. Docked tab views in split groups, dragged to join or split a group and sized by their gaps, with named workspaces saved and used through actions (`src/workshop/docking`, `src/workshop/arranging`, [manual](manual/workshop.md#views-and-workspaces), picture `docs/media/docking.png`): `docking_moves_views_between_groups`, `docking_splits_and_collapses`, `docking_closes_and_shows_views`, `docking_writes_and_reads_workspaces`, `docking_refuses_broken_workspaces`, `docking_finds_where_a_tab_drops`, `arranging_moves_shows_and_closes_views`, `arranging_saves_and_uses_workspaces`, `shell_docks_views_by_dragging_tabs`, `gui_tabs_grips_and_overlays`. A menu bar made from the actions' menu places, run on the selection or finished in the console ([manual](manual/workshop.md#menus), picture `docs/media/menus.png`): `shell_menus_run_actions`. The finder on Ctrl+K over actions, entities and the game's files (`src/workshop/finding`, [manual](manual/workshop.md#the-finder), picture `docs/media/finder.png`): `content_finder_finds_actions_entities_and_files`. A menu row and a tool row with the play tools centered, the window's text in Segoe UI and its icons in Segoe Fluent Icons read by Lathe's own font reader (`src/fonts/system`), menus and the finder that scroll when the window is short, and the whole interface zoomed from 50 to 200 percent (`src/workshop/arranging`, [manual](manual/workshop.md#zoom)): `arranging_zooms_the_interface`, `shell_buttons_run_actions`. Shortcuts recorded by pressing keys in the Shortcuts view, cleared, reset and kept in the settings through `shortcut_set` and `shortcut_reset` (`src/workshop/keying`, [manual](manual/workshop.md#shortcuts), picture `docs/media/shortcuts.png`): `keying_sets_saves_and_loads_shortcuts`, `keying_view_edits_shortcuts`, `keying_resets_shortcuts`. Finding settings, workspaces for views still to come and more project templates are missing. |
| Scene views | Partial | `src/workshop/views/game`, `src/gui/widgets/viewport` | A game view that runs the shown world's frame and draw systems into its box, the authored scene or the play world ([manual](manual/workshop.md#the-editor-window), picture `docs/media/editor.png`): `gui_viewports_draw_inside_their_box`, `shell_plays_a_copy_of_the_scene`. A 2D scene view (`src/workshop/views/scene`) with a grid in game units, every entity drawn as a box from its position, scale and turn, picking, dragging to move as one step, wheel zoom about the pointer and panning ([manual](manual/workshop.md#the-scene-view), picture `docs/media/scene-view.png`): `shell_scene_view_selects_and_moves`. Turn and size handles on the selected entity, and snapping with Ctrl: `shell_scene_view_turns_and_sizes`. Picking anywhere on an entity's turned box, the one drawn on top, with the selection kept in its drawing place: `shell_scene_view_picks_what_it_draws`. The 3D scene view with orbit, pan and dolly, a ground grid with its axes, camera and light outlines, picking by box and moving along the ground as one step (`src/workshop/views/space`, [manual](manual/workshop.md#in-3d), picture `docs/media/scene-3d.png`): `space_boxes_are_hit_by_rays`, `space_view_orbits_picks_and_moves`. Handles in 3D, fly navigation, measuring and camera bookmarks are missing. |
| Hierarchy, inspector, content browser, console, code errors | Partial | `src/workshop/shell`, `src/workshop/views` | The editor window with a hierarchy that lists and selects the scene's entities as a tree, searches, renames, reparents by dragging and has a right-click menu (`shell_hierarchy_searches_renames_and_drags`), an inspector that shows the selected entity's components and fields, a bar whose buttons run actions, and a status bar ([manual](manual/workshop.md#the-editor-window), picture `docs/media/editor.png`): `shell_lists_and_inspects_the_scene`, `shell_buttons_run_actions`. Editing values in the inspector as undoable steps: `shell_inspector_edits_values`, `gui_fields_edit_and_commit`. Adding and removing components and destroying entities from the inspector: `shell_inspector_adds_and_removes`. Controls by field type, a box for true and false and numbers that are typed or dragged, the drag one step, with a swatch for colors: `shell_inspector_checks_and_scrubs`, typed numbers kept exact: `shell_inspector_keeps_typed_numbers_exact`. The console tab with every action as the command that ran, and build problems: `shell_shortcuts_and_the_console`. Code errors in the Code tab (below). The Content view browses the game's folder as tiles by kind, picks and opens with clicks and double clicks, and goes back up by its path, with `content_list` and `content_show` as actions (`src/workshop/views/content`, `src/workshop/listing`, `src/workshop/browsing`, [manual](manual/workshop.md#the-content-view), picture `docs/media/content.png`): `content_lists_folders_first_with_kinds`, `content_actions_list_and_show`, `content_actions_take_folders_from_the_game`, `content_view_browses_the_game_folder`, `gui_grids_wrap_tiles`; pictures show as thumbnails through the canvas's picture cache: `gui_pictures_show_in_tiles`. Attribute-driven controls (ranges, units, tips) and live thumbnails of scenes are missing. |
| Play in editor with pause, step, rewind | Partial | `src/play`, `src/workshop/shell` | Play copies the scene into a play world with its modules and runs it at 60 ticks a second; pause, step and stop, with the scene untouched ([manual](manual/workshop.md#playing)): `shell_plays_a_copy_of_the_scene`. The game view takes the keyboard and gamepads while playing and feeds them through the game's action file: `shell_plays_with_the_keyboard`. Rewind to any tick played, on the bar's timeline or with `play_rewind`, landing on the same world hash for hash ([manual](manual/workshop.md#rewind)): `playing_rewinds_and_plays_on`, `shell_rewinds_on_the_timeline`, `gui_sliders_follow_the_pointer`. Code changed while it plays: the editor watches the module, builds a saved change in the background and swaps it into the authored and play worlds with everything kept ([manual](manual/workshop.md#changing-code-while-it-plays)): `playing_swaps_code_and_plays_on`, `editing_swaps_new_code_while_playing`. Keeping values changed while playing, and several play worlds, are missing. |
| Graph editors | Missing | | |
| 2D tools | Missing | | |
| 3D tools | Missing | | |
| Timeline tools | Missing | | |
| Production views | Missing | | |
| Remote attach | Missing | | |
| Code view | Partial | `src/workshop/views/code` | The Code tab lists the last build's problems with file, line, column and level, and shows the lines around the picked one ([manual](manual/workshop.md#the-editor-window)): `shell_code_tab_shows_problems`, `editing_swaps_new_code_while_playing`. Jumping to the developer's editor, search and go to definition are missing. |

## MCP and live collaboration

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| A tool for every action | Partial | `src/workshop/actions` | Every action has a `lathe_` tool schema made from its arguments, and `lathe tools` lists them ([manual](manual/workshop.md#actions)): `registry_describes_tools_for_mcp`. `lathe --mcp` serves them over standard input and output ([manual](manual/workshop.md#mcp)): `mcp_answers_initialize_and_lists_tools`, `mcp_calls_actions_and_keeps_a_feed`, `mcp_answers_mistakes_with_errors`. Play tools below. Tools for assets and pictures, and the editor's view of them, are missing. |
| Play tools | Partial | `src/workshop/playing`, `src/play` | `play_start`, `play_stop`, `play_pause`, `play_step`, `play_hold`, `play_rewind`, `play_picture`, `play_read` and `play_status` as actions and `lathe_` tools: an agent starts the game, holds actions from its action file for some ticks, steps it, takes pictures of it, reads entities and the world hash, and stops it with the scene untouched ([manual](manual/workshop.md#play-tools), picture `docs/media/glean-agent.png`): `playing_runs_through_actions`, `playing_holds_actions_like_a_player`, `playing_answers_over_mcp`, `playing_takes_pictures`. `play_record`, `play_record_save` and `play_replay` record the game from any tick, cut the recording back on rewind, and check a replay against the code as it is now, naming the first tick that differs (`src/play/recording`, [manual](manual/workshop.md#play-tools)): `playing_records_and_checks_replays`. Frame times and logs are missing. |
| Headless and watch modes | Partial | `src/program/serving` | `lathe --mcp --scene file` runs with no window and saves after each change ([manual](manual/workshop.md#mcp)): `mcp_calls_actions_and_keeps_a_feed`. Watch mode with a window is missing. |
| Client names | Partial | `src/workshop/mcp` | The client's name from `initialize` as a product name, used as the actor of its changes: `mcp_answers_initialize_and_lists_tools`. Showing it in the editor is missing. |
| Activity feed | Partial | `src/workshop/mcp` | Every call with who, which tool, a summary with secrets and paths masked, and the result: `mcp_calls_actions_and_keeps_a_feed`. The feed view is missing. |
| Live sessions | Missing | | |

## Tools

| Feature | State | Where | Proof |
| --- | --- | --- | --- |
| Profiler | Missing | | |
| Frame debugger | Missing | | |
| Console and settings | Missing | | |
| Crash reports | Missing | | |
| Fuzzing | Missing | | |
| Test runner in the editor and over MCP | Missing | | |
| Debug drawing | Missing | | |

## Later

| Feature | Why |
| --- | --- |
| Consoles | Their SDKs are licensed and need dev kits. |
| VR and AR | Needs a headset to prove. |
| Stores, ads, analytics, cloud builds | Paid outside services, not engine code. |
| Unreal asset import | A closed binary format. |
