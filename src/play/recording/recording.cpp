#include "play/recording/recording.h"
#include "os/files/files/files.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool play::recording_start ( play_state& state, stock::text& why ) {

	if ( !state.playing || !state.in ) {

		why = stock::text ( "nothing is playing" );

		return false;

	}

	if ( !world::replay_begin ( state.tape, *state.in, world::types_find ( state.in->types, "input" ) ) || state.tape.input_size != static_cast < int32_t > ( sizeof ( lathe::input ) ) ) {

		state.tape = world::world_replay ( );
		why = stock::text ( "the play world has no input to record" );

		return false;

	}

	state.recording = true;
	state.recorded_from = state.ticks;

	return true;

}

void play::recording_note ( play_state& state, const lathe::input& used ) {

	state.tape.inputs.add ( reinterpret_cast < const uint8_t* > ( &used ), state.tape.input_size );
	state.tape.hashes.push ( world::snapshot_hash ( *state.in ) );

}

void play::recording_cut ( play_state& state, int64_t tick ) {

	if ( state.tape.input_size <= 0 )
		return;

	if ( tick < state.recorded_from ) {

		state.tape = world::world_replay ( );
		state.recording = false;

		return;

	}

	int64_t kept = tick - state.recorded_from;

	while ( state.tape.hashes.count ( ) > kept )
		state.tape.hashes.pop ( );

	while ( state.tape.inputs.count ( ) > kept * state.tape.input_size )
		state.tape.inputs.pop ( );

}

int32_t play::recording_ticks ( const play_state& state ) {

	return world::replay_ticks ( state.tape );

}

bool play::recording_save ( play_state& state, const stock::text& path, stock::text& why ) {

	if ( state.tape.input_size <= 0 ) {

		why = stock::text ( "nothing has been recorded; run play_record first" );

		return false;

	}

	stock::list < uint8_t > bytes;

	world::replay_save ( state.tape, bytes );

	if ( os::file_replace ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

		return false;

	}

	state.recording = false;

	return true;

}

world::replay_check play::recording_check ( const world::world_replay& tape, const stock::list < code::module_entry >& modules ) {

	world::replay_check result;
	play_state probe;

	probe.remembering = false;

	if ( tape.input_size != static_cast < int32_t > ( sizeof ( lathe::input ) ) || tape.inputs.count ( ) != tape.input_size * tape.hashes.count ( ) ) {

		result.problem = stock::text ( "the replay's inputs do not match its ticks" );

		return result;

	}

	if ( !play_open ( probe, tape.start.data ( ), tape.start.count ( ), modules, false ) ) {

		result.problem = stock::text ( stock::writer ( ).add ( "the replay's world does not open with this game's code: " ).add ( probe.problem ).get ( ) );

		return result;

	}

	for ( int32_t t = 0; t < tape.hashes.count ( ); t++ ) {

		lathe::input given;

		stock::bytes_copy ( &given, tape.inputs.data ( ) + static_cast < int64_t > ( t ) * tape.input_size, tape.input_size );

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