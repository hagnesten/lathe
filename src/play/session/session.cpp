#include "play/session/session.h"
#include "play/powering/powering.h"
#include "play/questing/questing.h"
#include "play/staging/staging.h"
#include "play/sensing/sensing.h"
#include "play/altering/altering.h"
#include "play/deciding/deciding.h"
#include "play/enacting/enacting.h"
#include "play/drawing/drawing.h"
#include "play/bodies/bodies.h"
#include "play/control/control.h"
#include "play/hitting/hitting.h"
#include "play/following/following.h"
#include "play/handing/handing.h"
#include "play/moving/moving.h"
#include "play/probing/probing.h"
#include "play/wayasking/wayasking.h"
#include "play/pinpointing/pinpointing.h"
#include "play/paneling/paneling.h"
#include "play/presenting/presenting.h"
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/handover/handover.h"
#include "play/camerawork/pursuing/pursuing.h"
#include "play/camerawork/kicking/kicking.h"
#include "play/camerawork/parting/parting.h"
#include "play/camerawork/shaking/shaking.h"
#include "play/camerawork/riding/riding.h"
#include "play/camerawork/shots/shots.h"
#include "play/graining/graining.h"
#include "play/carving/carving.h"
#include "play/carve_looks/carve_looks.h"
#include "play/ground_looks/ground_looks.h"
#include "play/laying/laying.h"
#include "play/navigating/navigating.h"
#include "play/winging/winging.h"
#include "play/recording/recording.h"
#include "play/saving/saving.h"
#include "play/casting/casting.h"
#include "play/cels/shelf/shelf.h"
#include "play/tilewalking/tilewalking.h"
#include "play/tilework/tilework.h"
#include "play/watching/watching.h"
#include "play/interface/interface.h"
#include "play/sketch_looks/sketch_looks.h"
#include "graphics/showing/showing.h"
#include "os/time/clock/clock.h"
#include "code/live/session/session.h"
#include "world/assets/assets.h"
#include "world/patterns/patterns.h"
#include "world/binary/binary.h"
#include "world/links/smoothing/smoothing.h"
#include "stock/math/scalar/scalar.h"
#include "world/resources/resources.h"
#include "input/maps/maps.h"
#include "jobs/crew/crew.h"
#include "input/moments/moments.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

play::play_state::~play_state ( ) {

	play_stop ( *this );
	workers.stop ( );

}

void play::play_systems ( world::schedule& plan, code::module_output& output, const world::type_registry& types ) {

	drawing_add ( plan, &output );
	handover_add ( plan, &types );
	bodies_add ( plan, &types );
	moving_add ( plan, &types );
	following_add ( plan );
	flatten_add ( plan, &types );
	graining_add ( plan, &types );
	laying_add ( plan, &types, &output );
	pursuing_add ( plan, &types );
	parting_add ( plan, &types );
	riding_add ( plan );
	handing_add ( plan );
	shots_add ( plan, &types );
	shaking_add ( plan, &types );
	kicking_add ( plan, &types );
	sensing_add ( plan );
	deciding_add ( plan );
	enacting_add ( plan );
	powering_add ( plan );
	questing_add ( plan );
	navigating_add ( plan, &types );
	winging_add ( plan, &types );
	tilewalking_add ( plan, &types );
	output.parts = hitting_parts;
	output.probe = probing_run;
	output.probe_many = probing_many;
	output.ways = wayasking_ways;
	output.ui_find = pinpointing_spot;
	output.ui_page = presenting_show;
	output.tile_at = laying_tile_at;
	output.tile_cell = laying_tile_cell;
	output.tile_middle = laying_tile_middle;

}

bool play::play_start ( play_state& state, const world::world& authored, const stock::list < code::module_entry >& modules ) {

	stock::list < uint8_t > bytes;

	world::binary_write ( authored, bytes );

	if ( !play_open ( state, bytes.data ( ), bytes.count ( ), modules, true ) )
		return false;

	world::assets_share ( authored, *state.in );
	world::patterns_share ( authored, *state.in );

	return true;

}

bool play::play_open ( play_state& state, const uint8_t* bytes, int32_t size, const stock::list < code::module_entry >& modules, bool fresh ) {

	stock::text why;

	play_stop ( state );
	state.crew = jobs::crew_hold ( );
	state.in = stock::create < world::world > ( stock::memory_tag::WORLD );
	world::world_start ( *state.in );
	state.plan = world::schedule ( );
	state.plan.workers = &state.workers;

	if ( !state.workers.running ( ) )
		state.workers.start ( stock::min ( jobs::pool_default_size ( ), GANG_MOST ) );

	code::module_host_start ( state.host, *state.in, state.plan );

	for ( code::module_entry entry : modules ) {

		if ( !code::module_register ( state.host, entry, why ) ) {

			state.problem = why;
			play_stop ( state );

			return false;

		}

	}

	state.host.output.desk = &state;
	state.host.output.web_ask = asking_hear;
	state.host.output.recorder = &state;
	state.host.output.mark = recording_mark;
	state.host.output.teller = &state.telling;
	state.host.output.report = telling_hear;
	hearing_add ( state.plan, &state.hearing );
	staging_add ( state.plan, &state.hearing );
	screening_add ( state.plan, &state.films );
	state.host.output.lineup = &state.lineup;
	state.host.output.films = &state.films;
	state.host.output.kept = &state.kept;
	state.host.output.listener = &state.hearing;
	state.host.output.sound = hearing_output_play;
	state.host.output.sound_ask = hearing_output_ask;
	state.host.output.microphone_ask = hearing_output_microphone;
	state.host.output.osc_ask = control_ask;
	state.host.output.sound_look = hearing_output_look;
	state.host.output.bus_look = hearing_output_listen;
	state.hearing.coded = &state.host.blocks;
	state.host.output.keeper = &state.keeping;
	state.host.output.asset_ask = keeping_ask;
	state.host.output.asset_read = keeping_read;
	state.keeping.heard = &state.hearing;
	hearing_start ( state.hearing, state.aloud );
	state.films.root = state.hearing.root;
	state.host.output.desk = &state;
	state.host.output.web_ask = asking_hear;
	state.host.output.save_ask = storing_hear;
	state.host.output.photo_ask = photos_hear;
	state.host.output.choice_ask = minding_hear;
	state.host.output.control_context = gripping_context;
	state.host.output.control_read = gripping_read;
	state.host.output.control_shake = gripping_ask;
	state.host.output.control_down = gripping_down;
	state.host.output.control_pad = gripping_pad;
	state.host.output.control_light = gripping_light;
	state.host.output.control_trigger = gripping_trigger;
	state.host.output.control_force = gripping_force;
	state.host.output.control_phone = phoning_look;
	state.host.output.control_seat = gripping_seat;
	state.host.output.control_screen = handling_screen;
	state.host.output.recorder = &state;
	state.host.output.mark = recording_mark;
	state.host.output.teller = &state.telling;
	state.host.output.report = telling_hear;
	state.host.output.sketcher = &state.sketches;
	state.host.output.sketch_on = sketches_wanted;
	state.host.output.sketch = sketches_hear;
	state.sketches.hushed = &state.hearing.hushed;
	state.sketches.remembering = state.remembering;
	play_systems ( state.plan, state.host.output, state.in->types );
	timing_apply ( state.time, state.plan );
	content::holding_grace ( static_cast < int64_t > ( state.time.keep * 1.0e9 ) );

	if ( !world::binary_read ( *state.in, bytes, size, why ) || !world::schedule_build ( state.plan ) ) {

		state.problem = why.empty ( ) ? state.plan.problem : why;
		play_stop ( state );

		return false;

	}

	if ( fresh && !meeting_plain ( state.layers ) )
		meeting_apply ( state.layers, *state.in );

	lathe::tick step;
	uint8_t* place = world::resource_add ( *state.in, world::types_find ( state.in->types, "tick" ) );

	if ( !fresh && place )
		stock::bytes_copy ( &step, place, sizeof ( lathe::tick ) );

	step.step = timing_step ( state.time );
	step.rate = state.time.rate;

	if ( place )
		stock::bytes_copy ( place, &step, sizeof ( lathe::tick ) );

	if ( fresh && state.time.seed != TIMING_SEED && !world::resource_read ( *state.in, state.in->types.random_settings ) ) {

		lathe::random_settings random;
		uint8_t* cell = world::resource_add ( *state.in, state.in->types.random_settings );

		random.seed = timing_seed ( state.time );

		if ( cell )
			stock::bytes_copy ( cell, &random, sizeof ( lathe::random_settings ) );

	}

	if ( fresh && state.time.posed_joints > 0 && !world::resource_read ( *state.in, state.in->types.pace_budget ) ) {

		lathe::pace_budget budget;
		uint8_t* cell = world::resource_add ( *state.in, state.in->types.pace_budget );

		budget.joints = state.time.posed_joints;

		if ( cell )
			stock::bytes_copy ( cell, &budget, sizeof ( lathe::pace_budget ) );

	}

	state.lineup.stencils_most = state.time.stencils;
	state.lineup.picture_pages = state.time.picture_pages;
	state.lineup.tight_sprites = state.time.tight_sprites;
	state.lineup.culling = state.time.culling;
	state.lineup.told.clear ( );
	state.playing = true;
	state.paused = false;
	state.ticks = fresh ? 0 : step.number;
	telling_clear ( state.telling );
	staying_clear ( state.staying );
	state.telling.told = state.ticks;
	sketches_clear ( state.sketches );
	state.sketches.now = state.ticks;
	state.lost_changes = 0;
	state.problem = stock::text ( );
	state.past = play_past ( );
	state.smooth = world::smoothing ( );
	state.readied = false;
	state.stage.pressed.clear ( );

	if ( state.remembering ) {

		state.past.marks.push ( world::snapshot ( ) );
		world::snapshot_take ( *state.in, state.past.marks.back ( ) );

	}

	if ( state.controlled )
		play_players_start ( state );

	return true;

}

bool play::play_controls ( play_state& state, const char* text, int32_t size, stock::text& why ) {

	input::action_map read;

	if ( !input::maps_read ( text, size, read, why ) )
		return false;

	enacting_buttons ( read );
	state.controls = stock::move ( read );
	state.controlled = true;
	input::remapping_start ( state.desk, state.controls );
	state.stage.desk = &state.desk;
	play_players_start ( state );

	return true;

}

void play::play_players_start ( play_state& state ) {

	input::actions_start ( state.controls, state.player );
	input::actions_start ( state.controls, state.steering );
	input::seating_start ( state.seats, state.controls );
	state.shared = false;

}

void play::play_controls_share ( const play_state& from, play_state& to ) {

	to.controls = from.controls;
	to.controlled = from.controlled;

	if ( !from.controlled )
		return;

	input::remapping_start ( to.desk, to.controls );
	to.desk.shipped = from.desk.shipped;
	to.stage.desk = &to.desk;

}

void play::play_controls_drop ( play_state& state ) {

	state.stage.desk = nullptr;
	state.desk = input::remap_desk ( );
	state.controls = input::action_map ( );
	state.player = input::action_player ( );
	state.steering = input::action_player ( );
	state.controlled = false;

}

bool play::play_tick ( play_state& state, const input::device_frame* now ) {

	if ( !state.playing || !state.in )
		return false;

	if ( state.watch.on )
		return watching_next ( state );

	if ( prelude_running ( state.prelude ) )
		return play_prelude ( state, now );

	if ( !state.prelude.films.empty ( ) )
		prelude_hear ( state.prelude, state.hearing );

	storing_settle ( state );

	if ( state.ticks < state.past.last )
		play_forget_after ( state, state.ticks );

	lathe::input given;

	state.shared = state.controlled && state.controls.players > 1;
	play_input ( state, now, given );

	if ( !play_run_tick ( state, &given ) )
		return false;

	screening_hear ( state.films, state.hearing, *state.in );
	hearing_tick ( state.hearing, *state.in, timing_step ( state.time ) );
	play_remember ( state, given );

	if ( state.recording )
		recording_note ( state, given );

	return true;

}

bool play::play_prelude ( play_state& state, const input::device_frame* now ) {

	input::device_frame idle;

	prelude_step ( state.prelude, timing_step ( state.time ), now ? *now : idle );
	prelude_hear ( state.prelude, state.hearing );

	return true;

}

void play::play_input ( play_state& state, const input::device_frame* now, lathe::input& given ) {

	const uint8_t* place = world::resource_read ( *state.in, world::types_find ( state.in->types, "input" ) );

	if ( state.shared ) {

		play_seats_read ( state, now, timing_step ( state.time ), given );

	} else if ( state.controlled ) {

		play_controls_read ( state, now, timing_step ( state.time ), given );

	} else if ( place ) {

		stock::bytes_copy ( &given, place, sizeof ( lathe::input ) );
		input::moments_plain ( given );

	}

	state.lost_changes += given.lost;
	state.stage.pressed.clear ( );

}

void play::play_controls_read ( play_state& state, const input::device_frame* now, double step, lathe::input& given ) {

	input::device_frame idle;

	play_apply_presses ( state );
	play_player_read ( state, 0, now && !input::remapping_keeps ( state.desk, *now ) ? *now : idle, step, given );
	play_holds_end ( state );

}

void play::play_seats_read ( play_state& state, const input::device_frame* now, double step, lathe::input& given ) {

	input::device_frame idle;
	input::device_frame own;
	const input::device_frame& held = now && !input::remapping_keeps ( state.desk, *now ) ? *now : idle;

	state.everyone = lathe::local_inputs ( );
	play_apply_presses ( state );
	input::seating_join ( state.seats, state.controls.players, held.changes );

	for ( const play_hold& one : state.holds )
		if ( state.seats.devices [ one.player ] == SEATING_NOBODY )
			state.seats.devices [ one.player ] = SEATING_HELD;

	for ( int32_t player = 0; player < state.controls.players; player++ ) {

		if ( state.seats.devices [ player ] == SEATING_NOBODY )
			continue;

		input::seating_frame ( held, state.seats.devices [ player ], own );
		play_player_read ( state, player, own, step, state.everyone.players [ player ] );
		state.everyone.present |= 1u << player;

	}

	play_holds_end ( state );
	given = state.everyone.players [ 0 ];

}

void play::play_player_read ( play_state& state, int32_t player, const input::device_frame& held, double step, lathe::input& given ) {

	input::action_player& of = play_player ( state, player );
	input::device_state ended;
	int64_t end = held.changes.window_start + held.changes.window_length;

	input::moments_state ( held, end, ended );
	of.blocked = state.stage.screens.empty ( ) ? ACTIONS_NONE : input::actions_context_find ( state.controls, state.stage.styled.steer.blocks.get ( ) );
	input::actions_sample ( state.controls, of, ended, end );
	play_apply_holds ( state, of, player );
	input::actions_fill ( state.controls, of, given );
	input::moments_fill ( state.controls, of, held, state.time.moments, step, given );

}

input::action_player& play::play_player ( play_state& state, int32_t player ) {

	return player > 0 && player < LATHE_LOCAL_PLAYERS ? state.seats.others [ player - 1 ] : state.player;

}

bool play::play_run_tick ( play_state& state, const lathe::input* given ) {

	tools::mark_scope ticking ( "tick", tools::mark_group::TICK );

	perusing_sweep ( state.keeping.files );
	enacting_ready ( state.controls );

	uint8_t* step = world::resource_add ( *state.in, world::types_find ( state.in->types, "tick" ) );
	uint8_t* place = world::resource_add ( *state.in, world::types_find ( state.in->types, "input" ) );

	if ( step ) {

		int64_t number = state.ticks + 1;

		stock::bytes_copy ( step + __builtin_offsetof ( lathe::tick, number ), &number, sizeof ( number ) );

	}

	if ( given && place )
		stock::bytes_copy ( place, given, sizeof ( lathe::input ) );

	if ( state.shared )
		stock::bytes_copy ( world::resource_add ( *state.in, state.in->types.local_inputs ), &state.everyone, sizeof ( lathe::local_inputs ) );

	if ( state.time.smooth )
		world::smoothing_capture ( state.smooth, *state.in );

	play_speak ( state );
	hearing_begin ( state.hearing, state.ticks + 1, hearing_moment::TICK );
	sketches_again ( state.sketches, state.ticks + 1 );

	bool ran = world::schedule_run_phase ( state.plan, *state.in, world::phase::INPUT, state.crew ) && world::schedule_tick ( state.plan, *state.in, state.crew );

	state.hearing.moment = hearing_moment::FRAME;

	if ( !ran ) {

		state.problem = state.plan.problem;

		return false;

	}

	state.ticks++;

	staying_check ( state.staying, state.telling, *state.in, state.ticks );
	deciding_check ( state.telling, *state.in );
	enacting_check ( state.telling, *state.in );
	presenting_check ( state.telling, *state.in );
	play_told ( state );

	return true;

}

void play::play_told ( play_state& state ) {

	if ( !state.in->scene_problem.empty ( ) ) {

		telling_wrong ( state.telling, *state.in, state.in->scene_problem );
		state.in->scene_problem = stock::text ( );

	}

	telling_ran ( state.telling, *state.in );
	sketches_ran ( state.sketches, *state.in );

}

void play::play_remember ( play_state& state, const lathe::input& used ) {

	play_past& past = state.past;

	if ( !state.remembering )
		return;

	past.inputs.push ( used );
	past.last = state.ticks;

	if ( state.shared )
		past.shared.push ( state.everyone );

	if ( ( state.ticks - past.first ) % PLAY_MARK_EVERY != 0 )
		return;

	past.marks.push ( world::snapshot ( ) );
	world::snapshot_take ( *state.in, past.marks.back ( ) );

	int64_t held = world::snapshot_bytes ( past.marks.back ( ) ) * past.marks.count ( );

	if ( past.marks.count ( ) < 2 || ( past.marks.count ( ) <= PLAY_MARKS_MOST && held <= PLAY_MARKS_BYTES ) )
		return;

	int32_t dropped = past.marks.count ( ) / 2;
	stock::list < world::snapshot > marks;
	stock::list < lathe::input > inputs;
	stock::list < lathe::local_inputs > shared;

	for ( int32_t i = dropped; i < past.marks.count ( ); i++ )
		marks.push ( stock::move ( past.marks [ i ] ) );

	for ( int32_t i = dropped * PLAY_MARK_EVERY; i < past.inputs.count ( ); i++ )
		inputs.push ( past.inputs [ i ] );

	for ( int32_t i = dropped * PLAY_MARK_EVERY; i < past.shared.count ( ); i++ )
		shared.push ( past.shared [ i ] );

	past.marks = stock::move ( marks );
	past.inputs = stock::move ( inputs );
	past.shared = stock::move ( shared );
	past.first += static_cast < int64_t > ( dropped ) * PLAY_MARK_EVERY;
	altering_forget ( past, past.first, past.last );
	sketches_forget_before ( state.sketches, past.first );

}

void play::play_forget_after ( play_state& state, int64_t tick ) {

	play_past& past = state.past;
	int64_t inputs = tick - past.first;
	int64_t marks = inputs / PLAY_MARK_EVERY + 1;

	while ( past.inputs.count ( ) > inputs )
		past.inputs.pop ( );

	while ( past.shared.count ( ) > inputs )
		past.shared.pop ( );

	while ( past.marks.count ( ) > marks )
		past.marks.pop ( );

	past.last = tick;
	altering_forget ( past, past.first, tick );
	telling_forget_after ( state.telling, tick );
	sketches_forget_after ( state.sketches, tick );
	staying_forget_after ( state.staying, tick );

}

bool play::play_rewind ( play_state& state, int64_t tick, stock::text& why ) {

	play_past& past = state.past;

	if ( state.watch.on )
		return watching_go ( state, tick, why );

	if ( !state.playing || !state.in || past.marks.empty ( ) ) {

		why = stock::text ( "nothing is playing" );

		return false;

	}

	if ( tick < past.first || tick > past.last ) {

		why = stock::text ( stock::writer ( ).add ( "tick " ).number ( tick ).add ( " is out of reach; the game can go from tick " ).number ( past.first ).add ( " to " ).number ( past.last ).get ( ) );

		return false;

	}

	int64_t mark = ( tick - past.first ) / PLAY_MARK_EVERY;

	if ( !world::snapshot_restore ( *state.in, past.marks [ static_cast < int32_t > ( mark ) ] ) ) {

		why = stock::text ( "the world could not be restored" );

		return false;

	}

	state.ticks = past.first + mark * PLAY_MARK_EVERY;
	state.sketches.now = state.ticks;
	state.holds.clear ( );
	recording_cut ( state, tick );

	if ( !altering_again ( state, why ) )
		return false;

	while ( state.ticks < tick ) {

		int32_t next = static_cast < int32_t > ( state.ticks - past.first );

		if ( state.shared )
			state.everyone = past.shared [ next ];

		if ( !play_run_tick ( state, &past.inputs [ next ] ) ) {

			why = state.problem;

			return false;

		}

		if ( !altering_again ( state, why ) )
			return false;

	}

	if ( tick == past.first )
		return true;

	int32_t last = static_cast < int32_t > ( tick - past.first - 1 );

	state.player.aim = past.inputs [ last ].aim;

	for ( int32_t player = 0; player < LATHE_LOCAL_PLAYERS && state.shared; player++ ) {

		play_player ( state, player ).aim = past.shared [ last ].players [ player ].aim;

		if ( !past.shared [ last ].joined ( player ) )
			state.seats.devices [ player ] = SEATING_NOBODY;

	}

	return true;

}

bool play::play_hold_action ( play_state& state, const char* name, int32_t ticks, float x, float y, stock::text& why, int32_t player ) {

	if ( !state.controlled ) {

		why = stock::text ( "the game has no action file, so it has no actions to hold" );

		return false;

	}

	int32_t found = input::actions_find ( state.controls, name );

	if ( found == ACTIONS_NONE ) {

		why = stock::text ( stock::writer ( ).add ( "the action file has no action named " ).add ( name ).get ( ) );

		return false;

	}

	if ( player < 0 || player >= state.controls.players ) {

		why = stock::text ( stock::writer ( ).add ( "the action file lets " ).number ( state.controls.players ).add ( state.controls.players == 1 ? " player" : " players" ).add ( " play on this computer" ).get ( ) );

		return false;

	}

	play_hold made;

	made.action = found;
	made.player = player;
	made.until = state.ticks + ( ticks > 0 ? ticks : 1 );
	made.x = x;
	made.y = y;
	state.holds.push ( made );

	return true;

}

void play::play_apply_presses ( play_state& state ) {

	stock::list < stock::text > pressed;
	stock::text why;

	gui::stage_take ( state.stage, pressed );

	for ( const stock::text& name : pressed )
		play_hold_action ( state, name.get ( ), 1, 1.0f, 0.0f, why );

}

void play::play_apply_holds ( play_state& state, input::action_player& of, int32_t player ) {

	for ( int32_t h = 0; h < state.holds.count ( ); h++ ) {

		play_hold& one = state.holds [ h ];

		if ( one.player != player || state.ticks >= one.until || one.action < 0 || one.action >= of.values.count ( ) )
			continue;

		input::action_value& value = of.values [ one.action ];

		value.pressed = value.pressed || !one.started;
		value.held = true;
		value.released = false;
		value.forced = true;
		value.x = one.x;
		value.y = one.y;
		one.started = true;

	}

}

void play::play_holds_end ( play_state& state ) {

	stock::list < play_hold > kept;

	for ( const play_hold& one : state.holds )
		if ( state.ticks + 1 < one.until )
			kept.push ( one );

	state.holds = stock::move ( kept );

}

bool play::play_resume ( play_state& state, const stock::list < uint8_t >& saved, stock::text& why ) {

	if ( !state.playing || !state.in || state.watch.on ) {

		why = stock::text ( "no game is running that could go on from a save" );

		return false;

	}

	if ( !saving_enter ( *state.in, saved, why ) )
		return false;

	lathe::tick step;
	uint8_t* place = world::resource_add ( *state.in, world::types_find ( state.in->types, "tick" ) );

	if ( place ) {

		stock::bytes_copy ( &step, place, sizeof ( lathe::tick ) );
		step.step = timing_step ( state.time );
		step.rate = state.time.rate;
		stock::bytes_copy ( place, &step, sizeof ( lathe::tick ) );

	}

	hearing_start ( state.hearing, state.aloud );
	recording_end ( state );
	telling_clear ( state.telling );
	staying_clear ( state.staying );
	state.tape = world::world_replay ( );
	state.holds.clear ( );
	state.stage.pressed.clear ( );
	state.smooth = world::smoothing ( );
	state.ticks = step.number;
	state.telling.told = state.ticks;
	sketches_clear ( state.sketches );
	state.sketches.now = state.ticks;
	state.past = play_past ( );
	state.past.first = state.ticks;
	state.past.last = state.ticks;

	if ( state.remembering ) {

		state.past.marks.push ( world::snapshot ( ) );
		world::snapshot_take ( *state.in, state.past.marks.back ( ) );

	}

	return true;

}
bool play::play_swap ( play_state& state, const stock::list < code::module_entry >& modules, stock::text& why ) {

	if ( !state.playing || !state.in )
		return true;

	stock::list < uint8_t > bytes;
	stock::list < world::system_record > kept;

	if ( !state.watch.on )
		world::schedule_run_phase ( state.plan, *state.in, world::phase::BEFORE_SWAP, nullptr );

	world::binary_write ( *state.in, bytes );
	code::live_engine_systems ( state.plan, kept );
	blocks_drop ( state.hearing.rack );
	code::module_host_stop ( state.host );
	state.plan = world::schedule ( );
	state.plan.workers = &state.workers;
	world::world_start ( *state.in );
	code::module_host_start ( state.host, *state.in, state.plan );

	for ( const world::system_record& record : kept )
		world::schedule_add ( state.plan, record );

	for ( code::module_entry entry : modules ) {

		if ( !code::module_register ( state.host, entry, why ) )
			return false;

	}

	hearing_code ( state.hearing );

	if ( !world::binary_read ( *state.in, bytes.data ( ), bytes.count ( ), why ) )
		return false;

	timing_apply ( state.time, state.plan );

	if ( !world::schedule_build ( state.plan ) ) {

		why = state.plan.problem;

		return false;

	}

	if ( !state.watch.on )
		world::schedule_run_phase ( state.plan, *state.in, world::phase::AFTER_SWAP, nullptr );

	state.holds.clear ( );
	recording_end ( state );
	state.past = play_past ( );
	state.past.first = state.ticks;
	state.past.last = state.ticks;

	if ( state.watch.on ) {

		watching_span ( state );

	} else if ( state.remembering ) {

		state.past.marks.push ( world::snapshot ( ) );
		world::snapshot_take ( *state.in, state.past.marks.back ( ) );

	}

	return true;

}

void play::play_draw ( world::world& in, world::schedule& plan, code::module_host& host, code::live_screen& screen, graphics::canvas& paint, float x, float y, float width, float height, double time, const world::smoothing* smooth ) {

	screen.paint = &paint;
	play_show ( in, plan, host, screen, x, y, width, height, time, smooth );

}

void play::play_show ( world::world& in, world::schedule& plan, code::module_host& host, code::live_screen& screen, float x, float y, float width, float height, double time, const world::smoothing* smooth ) {

	graphics::canvas* paint = screen.paint;

	if ( !plan.built )
		return;

	tools::mark_scope drawing ( "game draw", tools::mark_group::CODE );
	uint8_t* seen = world::resource_add ( in, world::types_find ( in.types, "view" ) );
	lathe::view facts;
	const float shift [ 6 ] = { 1.0f, 0.0f, 0.0f, 1.0f, x, y };

	facts.width = static_cast < int32_t > ( width );
	facts.height = static_cast < int32_t > ( height );
	facts.blend = smooth ? smooth->blend : 1.0f;
	facts.time = time;
	in.smooth = smooth && smooth->blend < 1.0f ? smooth : nullptr;
	in.last = smooth;

	if ( seen )
		stock::bytes_copy ( seen, &facts, sizeof ( lathe::view ) );

	world::resource_add ( in, in.types.cursor );

	code::screen_output ( screen, host.output );

	if ( screen.stage ) {

		interface_style_poll ( *screen.stage, os::clock_now ( ) );
		interface_strings_poll ( *screen.stage, os::clock_now ( ) );
		gui::stage_begin ( *screen.stage, screen.font, screen.face, width, height );

	}

	if ( host.output.control_read == gripping_read ) {

		play_state& shown = *static_cast < play_state* > ( host.output.desk );

		play_speak ( shown );

		if ( paint )
			graphics::pictures_speak ( paint->pictures, &shown.spoken );

	}

	const lineup_shelf* shelf = static_cast < const lineup_shelf* > ( host.output.lineup );

	if ( paint && shelf ) {

		graphics::pictures_sharing ( paint->pictures, shelf->picture_pages );
		graphics::pictures_cutting ( paint->pictures, shelf->tight_sprites );

		if ( host.output.desk && static_cast < const play_state* > ( host.output.desk )->playing )
			paint->meshes.rules = shelf->culling;

	}

	if ( paint && host.output.films ) {

		graphics::pictures_owner_begin ( paint->pictures, host.output.films, true );
		screening_show ( *static_cast < screening_state* > ( host.output.films ), in, *paint );

	}

	if ( paint )
		graphics::canvas_transform_push ( *paint, shift );

	world::schedule_run_phase ( plan, in, world::phase::FRAME, nullptr );

	sketches_state* sketched = static_cast < sketches_state* > ( host.output.sketcher );

	if ( sketched )
		sketches_framed ( *sketched, in );

	world::schedule_run_phase ( plan, in, world::phase::DRAW, nullptr );

	if ( paint && sketched )
		sketch_looks_show ( *sketched, in, screen.font, screen.face, width, height, *paint );

	if ( host.output.control_read == gripping_read )
		gripping_shown ( *static_cast < play_state* > ( host.output.desk ) );

	if ( screen.stage )
		presenting_all ( host.output, in );

	if ( screen.stage )
		paneling_play ( host.output, in, screen, width, height );

	if ( screen.stage && host.output.control_read == gripping_read )
		captioning_show ( static_cast < play_state* > ( host.output.desk )->hearing.captions, *screen.stage );

	if ( screen.stage )
		gui::stage_end ( *screen.stage );

	in.smooth = nullptr;
	in.last = nullptr;

	if ( !paint )
		return;

	if ( screen.stage ) {

		gui::stage_paint ( *screen.stage, *paint );
		graphics::showing_filter ( *paint, screen.stage->vision, 0.0f, 0.0f, width, height );

	}

	graphics::canvas_transform_pop ( *paint );
	graphics::pictures_owner_end ( paint->pictures );
	graphics::pictures_speak ( paint->pictures, nullptr );

}

void play::play_speak ( play_state& state ) {

	gui::stage& on = state.stage;

	if ( content::speaking_look ( state.spoken, on.strings_root, on.strings_folder, stock::text ( gui::stage_language ( on, nullptr ) ) ) )
		hearing_speak ( state.hearing, state.spoken );

}

void play::play_blend ( play_state& state, int64_t waited, int64_t interval ) {

	state.prelude.past = state.paused ? 0.0 : static_cast < double > ( waited ) / 1.0e9;

	if ( !state.time.smooth || !state.playing || state.paused || interval <= 0 || state.smooth.before.empty ( ) ) {

		state.smooth.blend = 1.0f;

		return;

	}

	state.smooth.blend = stock::clamp ( static_cast < float > ( static_cast < double > ( waited ) / static_cast < double > ( interval ) ), 0.0f, 1.0f );

}

void play::play_systems_known ( const world::world& in, const world::schedule* authoring, world::schedule& out ) {

	out = world::schedule ( );

	if ( authoring ) {

		for ( const world::system_record& one : authoring->systems ) {

			world::system_record named;

			named.name = one.name;
			named.when = one.when;
			named.module = one.module;
			named.ahead = one.ahead;
			named.always = one.always;
			named.ordered = one.ordered;
			named.keeps = one.keeps;
			named.scene_file = one.scene_file;
			named.scene = one.scene;
			named.declared = one.declared;
			named.reads = one.reads;
			named.writes = one.writes;
			named.before = one.before;
			named.after = one.after;
			out.systems.push ( named );

		}

	}

	drawing_add ( out, nullptr );
	hearing_add ( out, nullptr );
	staging_add ( out, nullptr );
	screening_add ( out, nullptr );
	bodies_add ( out, &in.types );
	moving_add ( out, &in.types );
	following_add ( out );
	riding_add ( out );
	handing_add ( out );
	sensing_add ( out );
	deciding_add ( out );
	enacting_add ( out );
	powering_add ( out );
	questing_add ( out );
	navigating_add ( out, &in.types );
	winging_add ( out, &in.types );
	tilewalking_add ( out, &in.types );

	for ( int32_t i = out.systems.count ( ) - 1; i > 0; i-- ) {

		bool seen = false;

		for ( int32_t j = 0; j < i && !seen; j++ )
			seen = out.systems [ j ].name == out.systems [ i ].name;

		if ( seen )
			out.systems.remove ( i );

	}

}

double play::play_shown_time ( const play_state& state ) {

	double ticks = static_cast < double > ( state.ticks );

	if ( state.smooth.blend < 1.0f && state.ticks > 0 )
		ticks += static_cast < double > ( state.smooth.blend ) - 1.0;

	return ticks * timing_step ( state.time );

}

void play::play_stop ( play_state& state ) {

	content::holding_leave ( &state.hearing, os::clock_now ( ) );
	perusing_clear ( state.keeping.files );
	hearing_stop ( state.hearing );
	net::errands_drop ( state.asking.errands );
	storing_forget ( state.storing );
	photos_forget ( state.photos );
	minding_forget ( state );
	screening_stop ( state.films );
	prelude_stop ( state.prelude );
	gripping_start ( state.gripping );
	state.handling = handling_state ( );
	graining_close ( );
	carving_close ( );
	carve_looks_close ( );
	ground_looks_close ( );
	paneling_close ( );
	tilework_close ( );
	casting_close ( );
	cel_close ( );
	deciding_close ( );
	enacting_close ( );
	pages_close ( );
	code::module_host_stop ( state.host );
	state.plan = world::schedule ( );
	jobs::crew_release ( state.crew );

	if ( state.in )
		stock::destroy ( state.in );

	state.in = nullptr;
	state.playing = false;
	state.paused = false;
	state.holds.clear ( );
	state.past = play_past ( );
	sketches_clear ( state.sketches );
	state.tape = world::world_replay ( );
	state.recording = false;
	state.watch = play_watch ( );

}