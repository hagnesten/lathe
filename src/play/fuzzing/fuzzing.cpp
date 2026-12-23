#include "play/fuzzing/fuzzing.h"
#include "input/moments/moments.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/snapshots/snapshots.h"

void play::fuzzing_search ( const fuzz_wish& wish, fuzz_found& out ) {

	for ( int32_t run = 0; run <= wish.runs; run++ ) {

		world::world_replay again;
		stock::random_state dice = stock::random_seeded ( wish.seed, static_cast < uint64_t > ( run ) );
		stock::text why;

		if ( run == 0 )
			out.tape = *wish.from;
		else
			fuzzing_vary ( *wish.from, wish.buttons, dice, out.tape );

		if ( !fuzzing_keep ( wish, out.tape, out.problem ) )
			return;

		out.runs = run;
		again = out.tape;

		if ( !fuzzing_run ( wish, out.tape, out.problem ) )
			return;

		if ( !fuzzing_run ( wish, again, out.problem ) )
			return;

		for ( int32_t t = 0; t < again.hashes.count ( ); t++ ) {

			if ( again.hashes [ t ] == out.tape.hashes [ t ] )
				continue;

			out.problem = stock::writer ( ).add ( "the same input made another world on tick " ).number ( t + 1 ).add ( " when it was played again" ).take ( );

			return;

		}

	}

	if ( !wish.trace.empty ( ) )
		os::file_remove ( wish.trace );

	out.fine = true;

}

bool play::fuzzing_run ( const fuzz_wish& wish, world::world_replay& tape, stock::text& why ) {

	play_state probe;
	stock::text odd;
	bool fine = recording_open ( tape, wish.authored, wish.time, *wish.modules, probe, why );

	if ( !fine )
		return false;

	probe.playing = true;
	fine = recording_start ( probe, why );

	for ( int32_t t = 0; t < tape.hashes.count ( ) && fine && probe.recording; t++ ) {

		lathe::input given;

		recording_given ( tape, t, probe, given );

		if ( !play_run_tick ( probe, &given ) ) {

			why = stock::writer ( ).add ( "the game stopped on tick " ).number ( t + 1 ).add ( ": " ).add ( probe.problem ).take ( );
			probe.ticks = t + 1;
			fine = false;

		} else if ( !fuzzing_numbers ( *probe.in, odd ) ) {

			why = stock::writer ( ).add ( odd ).add ( " is no number after tick " ).number ( t + 1 ).take ( );
			fine = false;

		}

		recording_note ( probe, given );

	}

	tape = stock::move ( probe.tape );

	return fine;

}

bool play::fuzzing_keep ( const fuzz_wish& wish, world::world_replay& tape, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( wish.trace.empty ( ) )
		return true;

	tape.reels.clear ( );
	tape.marks.clear ( );
	world::replay_save ( tape, bytes );

	if ( os::folder_ready ( stock::path_parent ( wish.trace ) ) && os::file_replace ( wish.trace, bytes ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( wish.trace ).take ( );

	return false;

}

void play::fuzzing_vary ( const world::world_replay& from, uint32_t buttons, stock::random_state& dice, world::world_replay& out ) {

	int32_t ticks = from.hashes.count ( );
	bool shared = from.input_size == static_cast < int32_t > ( sizeof ( lathe::local_inputs ) );
	int32_t player = shared ? stock::random_range ( dice, 0, LATHE_LOCAL_PLAYERS - 1 ) : 0;
	int64_t place = shared ? __builtin_offsetof ( lathe::local_inputs, players ) + player * static_cast < int64_t > ( sizeof ( lathe::input ) ) : 0;
	uint32_t changes = 1 + stock::random_below ( dice, FUZZING_CHANGES );
	stock::list < lathe::input > given;
	stock::list < bool > changed;

	given.fill ( ticks, lathe::input ( ) );
	changed.fill ( ticks, false );
	out = from;

	for ( int32_t t = 0; t < ticks; t++ )
		stock::bytes_copy ( &given [ t ], from.inputs.data ( ) + static_cast < int64_t > ( t ) * from.input_size + place, sizeof ( lathe::input ) );

	for ( uint32_t i = 0; i < changes; i++ ) {

		int32_t count = stock::random_range ( dice, 1, 1 + ( ticks - 1 ) / FUZZING_STRETCH );
		int32_t first = stock::random_range ( dice, 0, ticks - count );

		fuzzing_change ( given, first, count, buttons, dice );

		for ( int32_t t = first; t < first + count; t++ )
			changed [ t ] = true;

	}

	fuzzing_mend ( given, changed );

	for ( int32_t t = 0; t < ticks; t++ )
		stock::bytes_copy ( out.inputs.data ( ) + static_cast < int64_t > ( t ) * from.input_size + place, &given [ t ], sizeof ( lathe::input ) );

}

void play::fuzzing_change ( stock::list < lathe::input >& given, int32_t from, int32_t count, uint32_t buttons, stock::random_state& dice ) {

	uint32_t kind = stock::random_below ( dice, FUZZING_KINDS );
	int32_t other = stock::random_range ( dice, 0, given.count ( ) - count );
	lathe::input made = given [ from ];

	made.move = { stock::random_between ( dice, -1.0f, 1.0f ), stock::random_between ( dice, -1.0f, 1.0f ) };
	made.aim = { stock::random_between ( dice, -LATHE_PI, LATHE_PI ), stock::random_between ( dice, -MOMENTS_PITCH, MOMENTS_PITCH ) };

	for ( float& axis : made.axes )
		axis = stock::random_between ( dice, -1.0f, 1.0f );

	for ( int32_t i = 0; i < count; i++ ) {

		lathe::input& one = given [ from + i ];

		switch ( kind ) {

			case 0: one = given [ from ]; break;
			case 1: one = given [ other + i ]; break;
			case 2: one.buttons = stock::random_next ( dice ) & buttons; break;
			case 3: one.buttons = buttons; break;
			case 4: one.move = made.move; stock::bytes_copy ( one.axes, made.axes, sizeof ( one.axes ) ); break;
			default: one.aim = made.aim; break;

		}

	}

}

void play::fuzzing_mend ( stock::list < lathe::input >& given, const stock::list < bool >& changed ) {

	for ( int32_t t = 0; t < given.count ( ); t++ ) {

		lathe::input& one = given [ t ];

		if ( !changed [ t ] && ( t == 0 || !changed [ t - 1 ] ) )
			continue;

		one.pressed = one.buttons & ~( t > 0 ? given [ t - 1 ].buttons : one.start_buttons );
		input::moments_plain ( one );

	}

}

uint32_t play::fuzzing_buttons ( const world::world_replay& from ) {

	uint32_t used = 0;

	int64_t first = from.inputs.count ( ) > 0 ? from.input_size % static_cast < int64_t > ( sizeof ( lathe::input ) ) : 0;
	int64_t players = from.inputs.count ( ) > 0 ? from.input_size / static_cast < int64_t > ( sizeof ( lathe::input ) ) : 0;

	for ( int64_t i = 0; i < from.hashes.count ( ) * players; i++ ) {

		lathe::input one;

		stock::bytes_copy ( &one, from.inputs.data ( ) + i / players * from.input_size + first + i % players * static_cast < int64_t > ( sizeof ( one ) ), sizeof ( one ) );
		used |= one.buttons | one.pressed;

	}

	return used;

}

bool play::fuzzing_numbers ( const world::world& in, stock::text& odd ) {

	for ( const world::table& rows : in.tables ) {

		for ( int32_t column = 0; column < rows.columns.count ( ); column++ ) {

			const world::type_record& record = in.types.types [ rows.columns [ column ].type ];

			for ( int32_t c = 0; c < rows.chunks.count ( ); c++ )
				for ( int32_t row = 0; row < rows.chunks [ c ].rows && record.size > 0; row++ )
					if ( !fuzzing_number ( in.types, record, world::table_cell ( rows, c, row, column ), odd ) )
						return fuzzing_named ( record.name, odd );

		}

	}

	for ( const world::world_resource& one : in.resources )
		if ( !one.bytes.empty ( ) && !fuzzing_number ( in.types, in.types.types [ one.type ], one.bytes.data ( ), odd ) )
			return fuzzing_named ( in.types.types [ one.type ].name, odd );

	return true;

}

bool play::fuzzing_named ( const stock::text& outside, stock::text& odd ) {

	odd = stock::writer ( ).add ( outside ).letter ( '.' ).add ( odd ).take ( );

	return false;

}

bool play::fuzzing_number ( const world::type_registry& types, const world::type_record& record, const uint8_t* cell, stock::text& odd ) {

	for ( const world::field_record& field : record.fields ) {

		if ( field.kind != world::field_kind::FLOAT32 && field.kind != world::field_kind::FLOAT64 && field.kind != world::field_kind::RECORD )
			continue;

		int32_t size = field.kind == world::field_kind::RECORD ? types.types [ field.record ].size : field.kind == world::field_kind::FLOAT32 ? 4 : 8;

		for ( int32_t i = 0; i < field.count; i++ ) {

			const uint8_t* at = cell + field.offset + i * size;
			float single = 0.0f;
			double whole = 0.0;
			bool fine = true;

			if ( field.kind == world::field_kind::RECORD ) {

				fine = fuzzing_number ( types, types.types [ field.record ], at, odd );

			} else if ( field.kind == world::field_kind::FLOAT32 ) {

				stock::bytes_copy ( &single, at, sizeof ( single ) );
				fine = single == single;

			} else {

				stock::bytes_copy ( &whole, at, sizeof ( whole ) );
				fine = whole == whole;

			}

			if ( fine )
				continue;

			if ( field.kind == world::field_kind::RECORD )
				return fuzzing_named ( field.name, odd );

			odd = field.name;

			return false;

		}

	}

	return true;

}