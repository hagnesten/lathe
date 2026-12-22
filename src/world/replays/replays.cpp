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

	binary_put_u32 ( out, static_cast < uint32_t > ( tape.reels.count ( ) ) );

	for ( const reel& one : tape.reels )
		reel_put ( one, out );

	binary_put_u32 ( out, static_cast < uint32_t > ( tape.marks.count ( ) ) );

	for ( const replay_mark& one : tape.marks )
		replay_mark_put ( one, out );

}

void world::replay_mark_put ( const replay_mark& one, stock::list < uint8_t >& out ) {

	binary_put_u64 ( out, static_cast < uint64_t > ( one.tick ) );
	binary_put_u64 ( out, static_cast < uint64_t > ( one.from ) );
	binary_put_u64 ( out, static_cast < uint64_t > ( one.to ) );
	binary_put_text ( out, one.name );

}

bool world::replay_mark_take ( binary_reader& reader, replay_mark& out ) {

	out.tick = static_cast < int64_t > ( binary_take_u64 ( reader ) );
	out.from = static_cast < int64_t > ( binary_take_u64 ( reader ) );
	out.to = static_cast < int64_t > ( binary_take_u64 ( reader ) );
	out.name = binary_take_text ( reader );

	return reader.fine && out.from <= out.tick && out.to >= out.tick;

}

void world::replay_piece ( uint32_t kind, const stock::list < uint8_t >& body, stock::list < uint8_t >& out ) {

	binary_put_u32 ( out, kind );
	binary_put_u32 ( out, static_cast < uint32_t > ( body.count ( ) ) );
	binary_put ( out, body.data ( ), body.count ( ) );

}

void world::replay_pieces_begin ( const world_replay& tape, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > body;
	reel named;

	named.name = tape.reels [ 0 ].name;
	named.types = tape.reels [ 0 ].types;
	reel_put ( named, body );
	binary_put_u32 ( out, REPLAYS_MAGIC );
	binary_put_u32 ( out, REPLAYS_PIECES );
	replay_piece ( REPLAYS_PIECE_REEL, body, out );

	if ( !tape.start.empty ( ) )
		replay_piece ( REPLAYS_PIECE_START, tape.start, out );

}

void world::replay_pieces_put ( world_replay& tape, bool all, stock::list < uint8_t >& out ) {

	reel& from = tape.reels [ 0 ];
	stock::list < uint8_t > body;

	while ( from.stretches.count ( ) > ( all ? 0 : 1 ) ) {

		body.clear ( );
		reel_stretch_put ( from.stretches [ 0 ], body );
		replay_piece ( REPLAYS_PIECE_STRETCH, body, out );
		from.stretches.remove ( 0 );

	}

	for ( const replay_mark& one : tape.marks ) {

		body.clear ( );
		replay_mark_put ( one, body );
		replay_piece ( REPLAYS_PIECE_MARK, body, out );

	}

	tape.marks.clear ( );

	for ( const stock::list < uint8_t >& one : tape.causes )
		replay_piece ( REPLAYS_PIECE_CAUSES, one, out );

	tape.causes.clear ( );

}

bool world::replay_pieces_read ( binary_reader& reader, world_replay& out ) {

	while ( reader.size - reader.at >= 8 ) {

		uint32_t kind = binary_take_u32 ( reader );
		uint32_t size = binary_take_u32 ( reader );
		binary_reader body;

		if ( size > reader.size - reader.at )
			break;

		body.bytes = reader.bytes + reader.at;
		body.size = size;
		reader.at += size;

		reel_stretch stretch;
		replay_mark mark;
		bool fine = false;

		if ( kind == REPLAYS_PIECE_REEL && out.reels.empty ( ) ) {

			out.reels.push ( reel ( ) );
			fine = reel_take ( body, out.reels [ 0 ] );

		} else if ( kind == REPLAYS_PIECE_STRETCH && !out.reels.empty ( ) ) {

			fine = reel_stretch_take ( body, stretch ) && reel_follow ( out.reels [ 0 ], stretch );

		} else if ( kind == REPLAYS_PIECE_MARK && out.marks.count ( ) < REPLAYS_MARKS_MOST ) {

			fine = replay_mark_take ( body, mark );
			out.marks.push ( stock::move ( mark ) );

		} else if ( kind == REPLAYS_PIECE_START && out.start.empty ( ) ) {

			out.start.add ( body.bytes, static_cast < int32_t > ( body.size ) );
			body.at = body.size;
			fine = true;

		} else if ( kind == REPLAYS_PIECE_CAUSES ) {

			out.causes.push ( stock::list < uint8_t > ( ) );
			out.causes.back ( ).add ( body.bytes, static_cast < int32_t > ( body.size ) );
			body.at = body.size;
			fine = true;

		}

		if ( !fine || body.at != body.size )
			return false;

	}

	reader.at = reader.size;

	return !out.reels.empty ( ) && !out.reels [ 0 ].stretches.empty ( );

}

bool world::replay_load ( const uint8_t* bytes, int64_t size, world_replay& out ) {

	binary_reader reader;

	reader.bytes = bytes;
	reader.size = bytes && size > 0 ? size : 0;

	bool fine = replay_read ( reader, out ) && reader.at == reader.size;

	if ( !fine )
		out = world_replay ( );

	return fine;

}

bool world::replay_read ( binary_reader& reader, world_replay& out ) {

	out = world_replay ( );

	uint32_t magic = binary_take_u32 ( reader );
	uint32_t version = binary_take_u32 ( reader );

	if ( reader.fine && magic == REPLAYS_MAGIC && version == REPLAYS_PIECES )
		return replay_pieces_read ( reader, out );

	if ( magic != REPLAYS_MAGIC || version < 1 || version > REPLAYS_VERSION )
		return false;

	out.input_name = binary_take_text ( reader );
	out.input_size = static_cast < int32_t > ( binary_take_u32 ( reader ) );

	uint32_t ticks = binary_take_u32 ( reader );
	uint32_t start = binary_take_u32 ( reader );

	if ( !reader.fine || out.input_size < 0 || out.input_size > TYPES_SIZE_MOST || ( out.input_size == 0 && ( ticks > 0 || start > 0 ) ) )
		return false;

	int64_t inputs = static_cast < int64_t > ( out.input_size ) * ticks;

	if ( reader.at + start + inputs + static_cast < int64_t > ( ticks ) * 8 > reader.size )
		return false;

	out.start.add ( reader.bytes + reader.at, static_cast < int32_t > ( start ) );
	reader.at += start;
	out.inputs.add ( reader.bytes + reader.at, static_cast < int32_t > ( inputs ) );
	reader.at += inputs;

	for ( uint32_t t = 0; t < ticks; t++ )
		out.hashes.push ( binary_take_u64 ( reader ) );

	uint32_t reels = version > 1 ? binary_take_u32 ( reader ) : 0;

	if ( reels > REPLAYS_REELS_MOST )
		return false;

	for ( uint32_t i = 0; i < reels; i++ ) {

		reel made;

		if ( !reel_take ( reader, made ) || made.stretches.empty ( ) )
			return false;

		out.reels.push ( stock::move ( made ) );

	}

	uint32_t marks = version > 1 ? binary_take_u32 ( reader ) : 0;

	if ( marks > REPLAYS_MARKS_MOST )
		return false;

	for ( uint32_t i = 0; i < marks; i++ ) {

		replay_mark made;

		if ( !replay_mark_take ( reader, made ) )
			return false;

		out.marks.push ( stock::move ( made ) );

	}

	return reader.fine && ( out.input_size > 0 || reels > 0 );

}