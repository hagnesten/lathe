#include "net/prediction/inputs/inputs.h"
#include "net/replication/messages/messages.h"
#include "stock/memory/bytes/bytes.h"

void net::inputs_start ( input_ring& of ) {

	of.slots.clear ( );
	of.slots.resize ( INPUTS_RING );

}

void net::inputs_put ( input_ring& of, const input_command& one ) {

	if ( of.slots.count ( ) != INPUTS_RING || one.tick < 0 )
		return;

	input_command& slot = of.slots [ static_cast < int32_t > ( one.tick % INPUTS_RING ) ];

	slot = one;
	slot.used = true;

}

const net::input_command* net::inputs_at ( const input_ring& of, int64_t tick ) {

	if ( of.slots.count ( ) != INPUTS_RING || tick < 0 )
		return nullptr;

	const input_command& slot = of.slots [ static_cast < int32_t > ( tick % INPUTS_RING ) ];

	return slot.used && slot.tick == tick ? &slot : nullptr;

}

void net::inputs_write ( stock::pack_writer& out, uint32_t snapshot, uint32_t snapshot_bits, const input_ring& from, int64_t newest, int32_t repeat ) {

	if ( repeat < 1 )
		repeat = 1;

	if ( repeat > INPUTS_REPEAT_MOST )
		repeat = INPUTS_REPEAT_MOST;

	out.u8 ( MESSAGES_INPUT );
	out.varint ( snapshot );
	out.u32 ( snapshot_bits );
	out.varint ( static_cast < uint64_t > ( newest < 0 ? 0 : newest ) );
	out.u8 ( static_cast < uint8_t > ( repeat ) );

	for ( int32_t i = 0; i < repeat; i++ ) {

		const input_command* one = inputs_at ( from, newest - i );

		out.flag ( one != nullptr );

		if ( !one )
			continue;

		int64_t back = one->tick - one->view_tick;
		uint32_t events = 0;

		stock::bytes_copy ( &events, one->bytes + INPUTS_BASE, 4 );

		if ( events > LATHE_INPUT_EVENTS )
			events = LATHE_INPUT_EVENTS;

		out.raw ( one->bytes, INPUTS_BASE );
		out.bits ( events, 4 );

		for ( uint32_t e = 0; e < events; e++ ) {

			const uint8_t* event = one->bytes + INPUTS_BASE + 4 + e * INPUTS_EVENT_BYTES;
			uint32_t action = 0;
			uint32_t down = 0;
			float fraction = 0.0f;

			stock::bytes_copy ( &action, event, 4 );
			stock::bytes_copy ( &down, event + 4, 4 );
			stock::bytes_copy ( &fraction, event + 8, 4 );
			out.bits ( action, 5 );
			out.flag ( down != 0 );
			out.u16 ( inputs_fraction_of ( static_cast < double > ( fraction ) ) );
			out.raw ( event + 12, 8 );

		}
		out.u16 ( one->fraction );
		out.varint ( static_cast < uint64_t > ( back < 0 ? 0 : back ) );
		out.u16 ( one->view_fraction );

	}

	out.finish ( );

}

bool net::inputs_read ( stock::pack_reader& in, input_message& out ) {

	out = input_message ( );

	if ( in.u8 ( ) != MESSAGES_INPUT )
		return false;

	uint64_t snapshot = in.varint ( );

	out.snapshot_bits = in.u32 ( );

	uint64_t newest = in.varint ( );
	uint8_t count = in.u8 ( );

	if ( in.failed || snapshot > 0xFFFFFFFFull || newest > 0x7FFFFFFFFFFFull || count > INPUTS_REPEAT_MOST )
		return false;

	out.snapshot = static_cast < uint32_t > ( snapshot );

	for ( uint8_t i = 0; i < count; i++ ) {

		if ( !in.flag ( ) )
			continue;

		input_command one;

		one.tick = static_cast < int64_t > ( newest ) - i;
		in.raw ( one.bytes, INPUTS_BASE );

		uint32_t events = in.bits ( 4 );

		if ( events > LATHE_INPUT_EVENTS )
			return false;

		stock::bytes_copy ( one.bytes + INPUTS_BASE, &events, 4 );

		for ( uint32_t e = 0; e < events; e++ ) {

			uint8_t* event = one.bytes + INPUTS_BASE + 4 + e * INPUTS_EVENT_BYTES;
			uint32_t action = in.bits ( 5 );
			uint32_t down = in.flag ( ) ? 1u : 0u;
			float fraction = static_cast < float > ( inputs_fraction ( in.u16 ( ) ) );

			stock::bytes_copy ( event, &action, 4 );
			stock::bytes_copy ( event + 4, &down, 4 );
			stock::bytes_copy ( event + 8, &fraction, 4 );
			in.raw ( event + 12, 8 );

		}
		one.fraction = in.u16 ( );

		uint64_t back = in.varint ( );

		one.view_fraction = in.u16 ( );

		if ( in.failed || back > 4096 || one.tick < 0 )
			return false;

		one.view_tick = one.tick - static_cast < int64_t > ( back );
		one.used = true;
		out.commands.push ( one );

	}

	return !in.failed;

}

double net::inputs_fraction ( uint16_t fraction ) {

	return static_cast < double > ( fraction ) / INPUTS_FRACTION_ONE;

}

uint16_t net::inputs_fraction_of ( double part ) {

	if ( !( part > 0.0 ) )
		return 0;

	double scaled = part * INPUTS_FRACTION_ONE;

	return scaled >= 65535.0 ? 65535 : static_cast < uint16_t > ( scaled );

}