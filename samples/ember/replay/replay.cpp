#include "samples/ember/replay/replay.h"
#include "stock/memory/allocator/allocator.h"
#include "samples/ember/pilot/pilot.h"
#include "stock/essentials/endian/endian.h"

void ember::replay_write ( const replay& from, stock::list < uint8_t >& out ) {

	int32_t count = from.inputs.count ( );

	out.clear ( );
	out.fill ( REPLAY_HEAD + count * 3, 0 );

	uint8_t* at = out.data ( );

	stock::write_le32 ( at, REPLAY_MAGIC );
	stock::write_le32 ( at + 4, REPLAY_VERSION );
	stock::write_le64 ( at + 8, from.seed );
	stock::write_le64 ( at + 16, from.hash );
	stock::write_le32 ( at + 24, static_cast < uint32_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		const arena_input& one = from.inputs [ i ];

		at [ REPLAY_HEAD + i * 3 ] = static_cast < uint8_t > ( one.move_x );
		at [ REPLAY_HEAD + i * 3 + 1 ] = static_cast < uint8_t > ( one.move_y );
		at [ REPLAY_HEAD + i * 3 + 2 ] = one.buttons;

	}

}

bool ember::replay_read ( const uint8_t* bytes, int32_t size, replay& out ) {

	out = replay ( );

	if ( !bytes || size < REPLAY_HEAD || stock::read_le32 ( bytes ) != REPLAY_MAGIC || stock::read_le32 ( bytes + 4 ) != REPLAY_VERSION )
		return false;

	uint32_t count = stock::read_le32 ( bytes + 24 );

	if ( count > static_cast < uint32_t > ( ( size - REPLAY_HEAD ) / 3 ) || REPLAY_HEAD + static_cast < int64_t > ( count ) * 3 != size )
		return false;

	out.seed = stock::read_le64 ( bytes + 8 );
	out.hash = stock::read_le64 ( bytes + 16 );
	out.inputs.resize ( static_cast < int32_t > ( count ) );

	for ( uint32_t i = 0; i < count; i++ ) {

		arena_input& one = out.inputs [ static_cast < int32_t > ( i ) ];

		one.move_x = static_cast < int8_t > ( bytes [ REPLAY_HEAD + i * 3 ] );
		one.move_y = static_cast < int8_t > ( bytes [ REPLAY_HEAD + i * 3 + 1 ] );
		one.buttons = bytes [ REPLAY_HEAD + i * 3 + 2 ] & ARENA_BUTTON_DASH;

	}

	return true;

}

uint64_t ember::replay_run ( const replay& from, arena& state ) {

	arena_start ( state, from.seed );

	for ( const arena_input& one : from.inputs )
		arena_step ( state, one );

	return arena_hash ( state );

}

bool ember::replay_record_pilot ( uint64_t seed, int32_t ticks_most, replay& out ) {

	arena* state = stock::create < arena > ( );

	out = replay ( );
	out.seed = seed;
	arena_start ( *state, seed );

	while ( out.inputs.count ( ) < ticks_most ) {

		if ( state->over && state->tick - state->over_tick >= REPLAY_AFTER_OVER )
			break;

		arena_input chosen = pilot_choose ( *state );

		out.inputs.push ( chosen );
		arena_step ( *state, chosen );

	}

	bool finished = state->over;

	out.hash = arena_hash ( *state );
	stock::destroy ( state );

	return finished;

}