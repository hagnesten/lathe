#include "input/seating/seating.h"

void input::seating_start ( seating& of, const action_map& map ) {

	of = seating ( );

	for ( action_player& one : of.others )
		actions_start ( map, one );

}

void input::seating_join ( seating& of, int32_t most, const change_log& log ) {

	int64_t end = log.window_start + log.window_length;

	for ( int32_t i = 0; i < log.count && log.changes [ i ].time < end; i++ ) {

		int32_t device = seating_device ( log.changes [ i ] );

		if ( device == SEATING_NOBODY || seating_player ( of, device ) >= 0 )
			continue;

		int32_t free = seating_player ( of, SEATING_NOBODY );

		if ( free < 0 || free >= most )
			return;

		of.devices [ free ] = device;

	}

}

int32_t input::seating_player ( const seating& of, int32_t device ) {

	for ( int32_t i = 0; i < LATHE_LOCAL_PLAYERS; i++ )
		if ( of.devices [ i ] == device )
			return i;

	return -1;

}

int32_t input::seating_device ( const device_change& one ) {

	if ( !one.down )
		return SEATING_NOBODY;

	if ( one.kind == change_kind::KEY || one.kind == change_kind::MOUSE )
		return SEATING_KEYBOARD;

	return one.kind == change_kind::PAD_BUTTON ? one.pad + 1 : SEATING_NOBODY;

}

int32_t input::seating_pad ( const seating& of, int32_t player ) {

	bool seated = player >= 0 && player < LATHE_LOCAL_PLAYERS && of.devices [ player ] > SEATING_KEYBOARD;

	return seated ? of.devices [ player ] - 1 : ACTIONS_ANY_PAD;

}

void input::seating_frame ( const device_frame& now, int32_t device, device_frame& out ) {

	int32_t kept = 0;

	out = now;

	if ( device != SEATING_KEYBOARD ) {

		for ( bool& one : out.keys )
			one = false;

		for ( bool& one : out.mouse )
			one = false;

	}

	for ( int32_t pad = 0; pad < DEVICES_PADS; pad++ ) {

		if ( device == pad + 1 )
			continue;

		out.pads [ pad ] = os::pad_state ( );
		out.connected [ pad ] = false;

	}

	for ( int32_t i = 0; i < now.changes.count; i++ ) {

		const device_change& one = now.changes.changes [ i ];
		bool keyboard = one.kind == change_kind::KEY || one.kind == change_kind::MOUSE || one.kind == change_kind::MOTION;

		if ( device == ( keyboard ? SEATING_KEYBOARD : one.pad + 1 ) )
			out.changes.changes [ kept++ ] = one;

	}

	out.changes.count = kept;

}