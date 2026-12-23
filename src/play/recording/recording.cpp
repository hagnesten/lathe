#include "play/recording/recording.h"
#include "os/files/files/files.h"
#include "world/assets/assets.h"
#include "world/patterns/patterns.h"
#include "world/snapshots/snapshots.h"
#include "world/resources/resources.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool play::recording_start ( play_state& state, stock::text& why ) {

	if ( !state.playing || !state.in ) {

		why = stock::text ( "nothing is playing" );

		return false;

	}

	if ( state.watch.on ) {

		why = stock::text ( "a recording is being watched, not a game" );

		return false;

	}

	bool shared = state.controlled && state.controls.players > 1;

	if ( !world::replay_begin ( state.tape, *state.in, shared ? state.in->types.local_inputs : state.in->types.input ) ) {

		state.tape = world::world_replay ( );
		why = stock::text ( "the play world has no input to record" );

		return false;

	}

	state.tape.reels.push ( world::reel ( ) );
	world::reel_start ( state.tape.reels [ 0 ], RECORDING_GAME, *state.in );
	world::reel_add ( state.tape.reels [ 0 ], *state.in, state.ticks, state.hearing.noted );
	state.recording = true;
	state.recorded_from = state.ticks;
	state.hearing.noting = true;

	return true;

}

void play::recording_note ( play_state& state, const lathe::input& used ) {

	state.tape.inputs.add ( state.shared ? reinterpret_cast < const uint8_t* > ( &state.everyone ) : reinterpret_cast < const uint8_t* > ( &used ), state.tape.input_size );
	state.tape.hashes.push ( world::snapshot_hash ( *state.in ) );
	recording_marks ( state.tape, state );

	if ( recording_state ( state.tape.reels [ 0 ], state, state.ticks ) )
		return;

	recording_end ( state );
	state.problem = stock::text ( "the recording ended: the world has grown past what one tick of a recording can hold" );

}

bool play::recording_state ( world::reel& into, play_state& state, int64_t tick ) {

	bool kept = world::reel_add ( into, *state.in, tick, state.hearing.noted );

	state.hearing.noted.clear ( );

	return kept;

}

void play::recording_mark ( void* recorder, const char* name, float before, float after ) {

	play_state& state = *static_cast < play_state* > ( recorder );
	const uint8_t* place = world::resource_read ( *state.in, state.in->types.tick );
	lathe::tick now;

	if ( !place || !state.hearing.noting || state.hearing.moment != hearing_moment::TICK || state.marks.count ( ) == RECORDING_MARKS_A_TICK )
		return;

	stock::bytes_copy ( &now, place, sizeof ( now ) );

	if ( !( now.step > 0.0 ) )
		return;

	world::replay_mark made;

	made.tick = now.number;
	made.from = now.number - stock::round_to_int64 ( static_cast < double > ( stock::clamp ( before, 0.0f, RECORDING_MARK_LONGEST ) ) / now.step );
	made.to = now.number + stock::round_to_int64 ( static_cast < double > ( stock::clamp ( after, 0.0f, RECORDING_MARK_LONGEST ) ) / now.step );
	made.name = stock::text ( name );
	state.marks.push ( stock::move ( made ) );

}

void play::recording_marks ( world::world_replay& into, play_state& state ) {

	for ( world::replay_mark& one : state.marks )
		if ( into.marks.count ( ) < REPLAYS_MARKS_MOST )
			into.marks.push ( stock::move ( one ) );

	state.marks.clear ( );

}

void play::recording_end ( play_state& state ) {

	state.recording = false;
	state.hearing.noting = false;
	state.hearing.noted.clear ( );
	state.marks.clear ( );

}

void play::recording_cut ( play_state& state, int64_t tick ) {

	if ( state.tape.input_size <= 0 )
		return;

	if ( tick < state.recorded_from ) {

		state.tape = world::world_replay ( );
		recording_end ( state );

		return;

	}

	int64_t kept = tick - state.recorded_from;

	while ( state.tape.hashes.count ( ) > kept )
		state.tape.hashes.pop ( );

	while ( state.tape.inputs.count ( ) > kept * state.tape.input_size )
		state.tape.inputs.pop ( );

	while ( !state.tape.marks.empty ( ) && state.tape.marks.back ( ).tick > tick )
		state.tape.marks.pop ( );

	world::reel_cut ( state.tape.reels [ 0 ], tick + 1 );

}

int32_t play::recording_ticks ( const play_state& state ) {

	return world::replay_ticks ( state.tape );

}

bool play::recording_save ( const world::world_replay& tape, const stock::text& path, stock::text& why ) {

	if ( tape.reels.empty ( ) ) {

		why = stock::text ( "nothing has been recorded; run play_record first" );

		return false;

	}

	stock::list < uint8_t > bytes;

	world::replay_save ( tape, bytes );

	if ( os::file_replace ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

		return false;

	}

	return true;

}

bool play::recording_open ( const world::world_replay& tape, const world::world* authored, const timing& time, const stock::list < code::module_entry >& modules, play_state& out, stock::text& why ) {

	out.remembering = false;
	out.time = time;
	out.asking.closed = true;

	if ( tape.hashes.empty ( ) ) {

		why = stock::text ( "the recording is of a networked game, which holds what each side saw and no inputs to check; watch it with play_watch" );

		return false;

	}

	out.shared = tape.input_name == "local_inputs";

	if ( tape.input_size != static_cast < int32_t > ( out.shared ? sizeof ( lathe::local_inputs ) : sizeof ( lathe::input ) ) || tape.inputs.count ( ) != tape.input_size * tape.hashes.count ( ) ) {

		why = stock::text ( "the replay's inputs do not match its ticks" );

		return false;

	}

	if ( !play_open ( out, tape.start.data ( ), tape.start.count ( ), modules, false ) ) {

		why = stock::text ( stock::writer ( ).add ( "the replay's world does not open with this game's code: " ).add ( out.problem ).get ( ) );

		return false;

	}

	if ( authored ) {

		world::assets_share ( *authored, *out.in );
		world::patterns_share ( *authored, *out.in );

	}

	return true;

}

void play::recording_given ( const world::world_replay& tape, int32_t index, play_state& into, lathe::input& given ) {

	const uint8_t* from = tape.inputs.data ( ) + static_cast < int64_t > ( index ) * tape.input_size;

	stock::bytes_copy ( into.shared ? reinterpret_cast < uint8_t* > ( &into.everyone ) : reinterpret_cast < uint8_t* > ( &given ), from, tape.input_size );

	if ( into.shared )
		given = into.everyone.players [ 0 ];

}

world::replay_check play::recording_check ( const world::world_replay& tape, const world::world* authored, const timing& time, const stock::list < code::module_entry >& modules ) {

	world::replay_check result;
	play_state probe;

	if ( !recording_open ( tape, authored, time, modules, probe, result.problem ) )
		return result;

	for ( int32_t t = 0; t < tape.hashes.count ( ); t++ ) {

		lathe::input given;

		recording_given ( tape, t, probe, given );

		if ( !play_run_tick ( probe, &given ) ) {

			result.problem = probe.problem;

			return result;

		}

		uint64_t got = world::snapshot_hash ( *probe.in );

		result.ticks = t + 1;

		if ( got != tape.hashes [ t ] ) {

			result.first_bad = t;
			result.wanted = tape.hashes [ t ];
			result.got = got;
			result.problem = stock::text ( stock::writer ( ).add ( "the game differs from the recording on its tick " ).number ( t + 1 ).get ( ) );

			return result;

		}

	}

	result.fine = true;

	return result;

}

bool play::recording_load ( const stock::text& path, world::world_replay& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

		return false;

	}

	if ( !world::replay_load ( bytes.data ( ), bytes.count ( ), out ) ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( " is not a replay" ).get ( ) );

		return false;

	}

	return true;

}