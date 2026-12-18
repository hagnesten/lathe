#include "world/replays/replays.h"
#include "world/binary/binary.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool world::replay_begin ( world_replay& tape, const world& from, int32_t input_type ) {

	const type_record* record = types_at ( from.types, input_type );

	tape = world_replay ( );

	if ( !record || record->role != type_role::RESOURCE || record->size <= 0 )
		return false;

	tape.input_name = record->name;
	tape.input_size = record->size;

	return binary_write ( from, tape.start );

}

bool world::replay_tick ( world_replay& tape, world& in, schedule& plan, jobs::pool* on, const void* input ) {

	int32_t type = types_find ( in.types, tape.input_name.get ( ) );
	uint8_t* place = resource_add ( in, type );

	if ( !place || !input )
		return false;

	stock::bytes_copy ( place, input, tape.input_size );

	if ( !schedule_tick ( plan, in, on ) )
		return false;

	tape.inputs.add ( static_cast < const uint8_t* > ( input ), tape.input_size );
	tape.hashes.push ( snapshot_hash ( in ) );

	return true;

}

int32_t world::replay_ticks ( const world_replay& tape ) {

	return tape.hashes.count ( );

}

world::replay_check world::replay_play ( const world_replay& tape, world& into, schedule& plan, jobs::pool* on ) {

	replay_check result;
	stock::text why;

	if ( !binary_read ( into, tape.start.data ( ), tape.start.count ( ), why ) ) {

		result.problem = why;

		return result;

	}

	int32_t type = types_find ( into.types, tape.input_name.get ( ) );

	if ( type == TYPES_NONE || tape.input_size <= 0 || tape.inputs.count ( ) != tape.input_size * tape.hashes.count ( ) ) {

		result.problem = stock::text ( "the replay's input type is missing or its inputs do not match its ticks" );

		return result;

	}

	for ( int32_t t = 0; t < tape.hashes.count ( ); t++ ) {

		uint8_t* place = resource_add ( into, type );

		if ( !place ) {

			result.problem = stock::text ( "the input resource could not be made" );

			return result;

		}

		stock::bytes_copy ( place, tape.inputs.data ( ) + static_cast < int64_t > ( t ) * tape.input_size, tape.input_size );

		if ( !schedule_tick ( plan, into, on ) ) {

			result.problem = plan.problem;

			return result;

		}

		uint64_t got = snapshot_hash ( into );

		result.ticks = t + 1;

		if ( got != tape.hashes [ t ] ) {

			stock::writer line;

			line.add ( "the world differs from the recording at tick " ).number ( t );
			result.first_bad = t;
			result.wanted = tape.hashes [ t ];
			result.got = got;
			result.problem = stock::text ( line.get ( ) );

			return result;

		}

	}

	result.fine = true;

	return result;

}

void world::replay_save ( const world_replay& tape, stock::list < uint8_t >& out ) {

	out.clear ( );
	binary_put_u32 ( out, REPLAYS_MAGIC );
	binary_put_u32 ( out, REPLAYS_VERSION );
	binary_put_text ( out, tape.input_name );
	binary_put_u32 ( out, static_cast < uint32_t > ( tape.input_size ) );
	binary_put_u32 ( out, static_cast < uint32_t > ( tape.hashes.count ( ) ) );
	binary_put_u32 ( out, static_cast < uint32_t > ( tape.start.count ( ) ) );
	binary_put ( out, tape.start.data ( ), tape.start.count ( ) );
	binary_put ( out, tape.inputs.data ( ), tape.inputs.count ( ) );

	for ( uint64_t hash : tape.hashes )
		binary_put_u64 ( out, hash );

}

bool world::replay_load ( const uint8_t* bytes, int64_t size, world_replay& out ) {

	binary_reader reader;

	out = world_replay ( );
	reader.bytes = bytes;
	reader.size = bytes && size > 0 ? size : 0;

	if ( binary_take_u32 ( reader ) != REPLAYS_MAGIC || binary_take_u32 ( reader ) != REPLAYS_VERSION )
		return false;

	out.input_name = binary_take_text ( reader );
	out.input_size = static_cast < int32_t > ( binary_take_u32 ( reader ) );

	uint32_t ticks = binary_take_u32 ( reader );
	uint32_t start = binary_take_u32 ( reader );
	int64_t inputs = static_cast < int64_t > ( out.input_size ) * ticks;

	if ( !reader.fine || out.input_size <= 0 || out.input_size > TYPES_SIZE_MOST || reader.at + start + inputs + static_cast < int64_t > ( ticks ) * 8 != reader.size ) {

		out = world_replay ( );

		return false;

	}

	out.start.add ( reader.bytes + reader.at, static_cast < int32_t > ( start ) );
	reader.at += start;
	out.inputs.add ( reader.bytes + reader.at, static_cast < int32_t > ( inputs ) );
	reader.at += inputs;

	for ( uint32_t t = 0; t < ticks; t++ )
		out.hashes.push ( binary_take_u64 ( reader ) );

	return reader.fine;

}