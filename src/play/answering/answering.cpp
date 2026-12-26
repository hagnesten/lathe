#include "play/answering/answering.h"
#include "world/resources/resources.h"
#include "world/links/smoothing/smoothing.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

bool play::answering_prepare ( play_state& state, const input::device_frame& held, lathe::input& given ) {

	int64_t length = held.changes.window_length;

	if ( !state.playing || state.paused || state.watch.on || !state.in || !state.controlled || state.controls.players > 1 || length <= 0 || !world::ahead_wanted ( state.plan ) )
		return false;

	world::ahead_save ( state.ahead, state.plan, *state.in );

	lathe::tick now;
	uint8_t* told = world::resource_write ( *state.in, state.in->types.tick );
	uint8_t* place = world::resource_write ( *state.in, state.in->types.input );

	if ( !told || !place )
		return false;

	stock::bytes_copy ( &now, told, sizeof ( lathe::tick ) );
	now.step = timing_step ( state.time ) * static_cast < double > ( length ) / static_cast < double > ( timing_interval_now ( state.time, state.in ) );
	now.number = state.ticks + 1;
	stock::bytes_copy ( told, &now, sizeof ( lathe::tick ) );
	play_apply_presses ( state );

	input::action_player player = state.player;
	stock::list < play_hold > holds = state.holds;

	play_controls_read ( state, &held, now.step, given );
	state.player = stock::move ( player );
	state.holds = stock::move ( holds );
	stock::bytes_copy ( place, &given, sizeof ( lathe::input ) );

	return true;

}

void play::answering_run ( play_state& state ) {

	tools::mark_scope running ( "ahead", tools::mark_group::TICK );

	hearing_begin ( state.hearing, state.ticks + 1, hearing_moment::AHEAD );
	state.telling.quiet = true;
	state.sketches.quiet = true;
	world::ahead_run ( state.ahead, state.plan, *state.in );
	state.telling.quiet = false;
	state.sketches.quiet = false;
	state.hearing.moment = hearing_moment::FRAME;
	world::smoothing_exact ( state.smooth, state.ahead.moved, state.ahead.turned );
	lineup_anew ( state.lineup );

}

bool play::answering_begin ( play_state& state, const input::device_frame& held ) {

	lathe::input given;

	if ( !answering_prepare ( state, held, given ) )
		return false;

	answering_run ( state );

	return true;

}

void play::answering_end ( play_state& state ) {

	world::ahead_restore ( state.ahead, *state.in );
	lineup_anew ( state.lineup );

}