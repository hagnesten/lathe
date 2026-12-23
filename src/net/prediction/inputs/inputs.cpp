#include "net/prediction/inputs/inputs.h"
#include "net/replication/messages/messages.h"
#include "stock/math/scalar/scalar.h"

void net::inputs_start ( input_ring& of, int32_t ticks ) {

	of.slots.clear ( );
	of.slots.resize ( ticks );

}

void net::inputs_put ( input_ring& of, const input_command& one ) {

	if ( of.slots.empty ( ) || one.tick < 0 )
		return;

	input_command& slot = of.slots [ static_cast < int32_t > ( one.tick % of.slots.count ( ) ) ];

	slot = one;
	slot.used = true;

}

const net::input_command* net::inputs_at ( const input_ring& of, int64_t tick ) {

	if ( of.slots.empty ( ) || tick < 0 )
		return nullptr;

	const input_command& slot = of.slots [ static_cast < int32_t > ( tick % of.slots.count ( ) ) ];

	return slot.used && slot.tick == tick ? &slot : nullptr;

}

void net::inputs_write ( stock::pack_writer& out, uint32_t snapshot, uint32_t snapshot_bits, const input_ring& from, int64_t newest, int32_t repeat ) {

	repeat = stock::clamp ( repeat, 1, INPUTS_REPEAT_MOST );
	out.u8 ( MESSAGES_INPUT );
	out.varint ( snapshot );
	out.u32 ( snapshot_bits );
	out.varint ( static_cast < uint64_t > ( newest < 0 ? 0 : newest ) );
	out.u8 ( static_cast < uint8_t > ( repeat ) );

	const input_command* before = nullptr;
	const input_command* last = inputs_at ( from, newest );
	int64_t jumped = last ? last->jumped : 0;

	out.signed_varint ( jumped );

	for ( int32_t i = repeat - 1; i >= 0; i-- ) {

		const input_command* one = inputs_at ( from, newest - i );

		if ( one && one->jumped != jumped )
			one = nullptr;

		out.flag ( one != nullptr );

		if ( one ) {

			int64_t back = one->tick - one->view_tick;

			inputs_pack ( out, one->given, before ? &before->given : nullptr );
			out.varint ( static_cast < uint64_t > ( back < 0 ? 0 : back ) );
			out.u16 ( one->view_fraction );

		}

		before = one;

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
	int32_t repeat = in.u8 ( );
	int64_t jumped = in.signed_varint ( );

	if ( in.failed || snapshot > 0xFFFFFFFFull || newest > static_cast < uint64_t > ( INPUTS_TICK_MOST ) || repeat > INPUTS_REPEAT_MOST )
		return false;

	out.snapshot = static_cast < uint32_t > ( snapshot );

	bool joined = false;

	for ( int32_t i = repeat - 1; i >= 0; i-- ) {

		if ( !in.flag ( ) ) {

			joined = false;

			continue;

		}

		input_command one;

		one.tick = static_cast < int64_t > ( newest ) - i;
		one.jumped = jumped;

		if ( !inputs_unpack ( in, joined ? &out.commands.back ( ).given : nullptr, one.given ) )
			return false;

		uint64_t back = in.varint ( );

		one.view_fraction = in.u16 ( );

		if ( in.failed || back > INPUTS_VIEW_MOST || one.tick < 0 || !inputs_serial_fits ( one.tick, jumped ) )
			return false;

		one.view_tick = one.tick - static_cast < int64_t > ( back );
		one.used = true;
		out.commands.push ( one );
		joined = true;

	}

	return !in.failed;

}

bool net::inputs_serial_fits ( int64_t tick, int64_t jumped ) {

	return jumped <= tick && jumped >= tick - INPUTS_TICK_MOST;

}

void net::inputs_pack ( stock::pack_writer& out, const lathe::input& given, const lathe::input* before ) {

	bool follows = before && given.start_buttons == before->buttons && inputs_same ( given.start_move, before->move ) && inputs_same ( given.start_aim, before->aim );
	uint32_t count = stock::min ( given.event_count, static_cast < uint32_t > ( LATHE_INPUT_EVENTS ) );
	lathe::vector2 move = given.start_move;
	lathe::vector2 aim = given.start_aim;

	out.flag ( follows );

	if ( !follows ) {

		out.varint ( given.start_buttons );
		inputs_pack_move ( out, move );
		inputs_pack_aim ( out, aim );

	}

	out.bits ( count, INPUTS_COUNT_BITS );

	for ( uint32_t e = 0; e < count; e++ ) {

		const lathe::input_event& one = given.events [ e ];

		out.bits ( one.action, INPUTS_ACTION_BITS );
		out.flag ( one.down != 0 );
		out.u16 ( inputs_fraction_of ( static_cast < double > ( one.fraction ) ) );
		out.flag ( !inputs_same ( one.move, move ) );

		if ( !inputs_same ( one.move, move ) )
			inputs_pack_move ( out, one.move );

		out.flag ( !inputs_same ( one.aim, aim ) );

		if ( !inputs_same ( one.aim, aim ) )
			inputs_pack_aim ( out, one.aim );

		move = one.move;
		aim = one.aim;

	}

	out.flag ( !inputs_same ( given.aim, aim ) );

	if ( !inputs_same ( given.aim, aim ) )
		inputs_pack_aim ( out, given.aim );

	inputs_pack_move ( out, given.look );
	inputs_pack_axes ( out, given.axes );
	out.varint ( stock::min ( given.lost, static_cast < uint32_t > ( INPUTS_LOST_MOST ) ) );

}

bool net::inputs_unpack ( stock::pack_reader& in, const lathe::input* before, lathe::input& out ) {

	out = lathe::input ( );

	if ( in.flag ( ) ) {

		if ( !before )
			return false;

		out.start_buttons = before->buttons;
		out.start_move = before->move;
		out.start_aim = before->aim;

	} else {

		uint64_t buttons = in.varint ( );

		if ( buttons > 0xFFFFFFFFull )
			return false;

		out.start_buttons = static_cast < uint32_t > ( buttons );
		out.start_move = inputs_unpack_move ( in );
		out.start_aim = inputs_unpack_aim ( in );

	}

	out.buttons = out.start_buttons;
	out.move = out.start_move;
	out.aim = out.start_aim;
	out.event_count = in.bits ( INPUTS_COUNT_BITS );

	if ( out.event_count > LATHE_INPUT_EVENTS )
		return false;

	float reached = 0.0f;

	for ( uint32_t e = 0; e < out.event_count; e++ ) {

		lathe::input_event& one = out.events [ e ];

		one.action = in.bits ( INPUTS_ACTION_BITS );
		one.down = in.flag ( ) ? 1u : 0u;
		one.fraction = static_cast < float > ( inputs_fraction ( in.u16 ( ) ) );

		if ( in.flag ( ) )
			out.move = inputs_unpack_move ( in );

		if ( in.flag ( ) )
			out.aim = inputs_unpack_aim ( in );

		if ( in.failed || one.action > LATHE_INPUT_NO_ACTION || one.fraction < reached || ( one.action == LATHE_INPUT_NO_ACTION && one.down != 0 ) )
			return false;

		uint32_t bit = one.action < LATHE_INPUT_NO_ACTION ? 1u << one.action : 0u;

		out.buttons = one.down != 0 ? out.buttons | bit : out.buttons & ~bit;
		out.pressed |= one.down != 0 ? bit : 0u;
		one.move = out.move;
		one.aim = out.aim;
		reached = one.fraction;

	}

	if ( in.flag ( ) )
		out.aim = inputs_unpack_aim ( in );

	out.look = inputs_unpack_move ( in );
	inputs_unpack_axes ( in, out.axes );

	uint64_t lost = in.varint ( );

	out.lost = static_cast < uint32_t > ( lost );

	return !in.failed && lost <= INPUTS_LOST_MOST;

}

void net::inputs_pack_move ( stock::pack_writer& out, lathe::vector2 move ) {

	bool still = move.x == 0.0f && move.y == 0.0f;

	out.flag ( !still );

	if ( still )
		return;

	out.u16 ( static_cast < uint16_t > ( stock::round_to_int32 ( stock::clamp ( static_cast < double > ( move.x ), -1.0, 1.0 ) * INPUTS_MOVE_ONE ) ) );
	out.u16 ( static_cast < uint16_t > ( stock::round_to_int32 ( stock::clamp ( static_cast < double > ( move.y ), -1.0, 1.0 ) * INPUTS_MOVE_ONE ) ) );

}

lathe::vector2 net::inputs_unpack_move ( stock::pack_reader& in ) {

	if ( !in.flag ( ) )
		return { };

	double x = static_cast < double > ( static_cast < int16_t > ( in.u16 ( ) ) ) / INPUTS_MOVE_ONE;
	double y = static_cast < double > ( static_cast < int16_t > ( in.u16 ( ) ) ) / INPUTS_MOVE_ONE;

	return { static_cast < float > ( stock::max ( x, -1.0 ) ), static_cast < float > ( stock::max ( y, -1.0 ) ) };

}

void net::inputs_pack_axes ( stock::pack_writer& out, const float* axes ) {

	bool still = true;

	for ( int32_t i = 0; i < LATHE_INPUT_AXES; i++ )
		still = still && axes [ i ] == 0.0f;

	out.flag ( !still );

	for ( int32_t i = 0; i < LATHE_INPUT_AXES && !still; i++ )
		out.u16 ( static_cast < uint16_t > ( stock::round_to_int32 ( stock::clamp ( static_cast < double > ( axes [ i ] ), -1.0, 1.0 ) * INPUTS_MOVE_ONE ) ) );

}

void net::inputs_unpack_axes ( stock::pack_reader& in, float* axes ) {

	if ( !in.flag ( ) )
		return;

	for ( int32_t i = 0; i < LATHE_INPUT_AXES; i++ )
		axes [ i ] = static_cast < float > ( stock::max ( static_cast < double > ( static_cast < int16_t > ( in.u16 ( ) ) ) / INPUTS_MOVE_ONE, -1.0 ) );

}

void net::inputs_pack_aim ( stock::pack_writer& out, lathe::vector2 aim ) {

	double yaw = static_cast < double > ( aim.x ) / static_cast < double > ( LATHE_PI ) * static_cast < double > ( 1 << ( INPUTS_YAW_BITS - 1 ) );
	double pitch = stock::clamp ( static_cast < double > ( aim.y ) / static_cast < double > ( LATHE_PI ) * 2.0, -1.0, 1.0 ) * static_cast < double > ( ( 1 << ( INPUTS_PITCH_BITS - 1 ) ) - 1 );

	out.bits ( static_cast < uint32_t > ( stock::round_to_int64 ( yaw ) ), INPUTS_YAW_BITS );
	out.bits ( static_cast < uint32_t > ( stock::round_to_int32 ( pitch ) ), INPUTS_PITCH_BITS );

}

lathe::vector2 net::inputs_unpack_aim ( stock::pack_reader& in ) {

	int32_t yaw = static_cast < int32_t > ( in.bits ( INPUTS_YAW_BITS ) << ( 32 - INPUTS_YAW_BITS ) ) >> ( 32 - INPUTS_YAW_BITS );
	int32_t pitch = static_cast < int32_t > ( in.bits ( INPUTS_PITCH_BITS ) << ( 32 - INPUTS_PITCH_BITS ) ) >> ( 32 - INPUTS_PITCH_BITS );
	double up = stock::max ( static_cast < double > ( pitch ) / static_cast < double > ( ( 1 << ( INPUTS_PITCH_BITS - 1 ) ) - 1 ), -1.0 );

	return { static_cast < float > ( static_cast < double > ( yaw ) / static_cast < double > ( 1 << ( INPUTS_YAW_BITS - 1 ) ) * static_cast < double > ( LATHE_PI ) ), static_cast < float > ( up * static_cast < double > ( LATHE_PI ) * 0.5 ) };

}

bool net::inputs_same ( lathe::vector2 a, lathe::vector2 b ) {

	return a.x == b.x && a.y == b.y;

}

void net::inputs_settle ( lathe::input& of ) {

	stock::pack_writer sent;

	inputs_pack ( sent, of, nullptr );
	sent.finish ( );

	stock::pack_reader heard ( sent.bytes.data ( ), sent.bytes.count ( ) );

	inputs_unpack ( heard, nullptr, of );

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