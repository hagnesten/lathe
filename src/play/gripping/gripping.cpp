#include "play/gripping/gripping.h"
#include "play/session/session.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"

void play::gripping_context ( void* given, const char* name, bool on ) {

	play_state& state = *static_cast < play_state* > ( given );

	if ( state.controlled )
		input::actions_context ( state.controls, state.player, name, on );

}

bool play::gripping_read ( void* given, const char* action, lathe::control& out ) {

	const play_state& state = *static_cast < play_state* > ( given );
	const input::action_value* found = state.controlled ? input::actions_value ( state.controls, state.player, action ) : nullptr;

	if ( !found )
		return false;

	out.x = found->x;
	out.y = found->y;
	out.held = found->held;

	return true;

}

void play::gripping_ask ( void* given, const lathe::pad_shake& one ) {

	play_state& state = *static_cast < play_state* > ( given );

	if ( !state.watch.on )
		gripping_shake ( state.gripping, one, os::clock_now ( ) );

}

void play::gripping_shake ( gripping_state& of, const lathe::pad_shake& one, int64_t now ) {

	pad_shaking made;

	if ( !( one.seconds > 0.0f ) )
		return;

	if ( of.shakes.count ( ) >= GRIPPING_SHAKES_MOST )
		of.shakes.remove ( 0 );

	made.how = one;
	made.how.low = one.low > 0.0f ? stock::min ( one.low, 1.0f ) : 0.0f;
	made.how.high = one.high > 0.0f ? stock::min ( one.high, 1.0f ) : 0.0f;
	made.how.seconds = stock::min ( one.seconds, GRIPPING_LONGEST );
	made.from = now;
	of.shakes.push ( made );

}

play::pad_shaken play::gripping_level ( const gripping_state& of, int32_t pad, int64_t now ) {

	pad_shaken made;

	for ( const pad_shaking& one : of.shakes ) {

		float passed = static_cast < float > ( static_cast < double > ( now - one.from ) / 1.0e9 ) / one.how.seconds;

		if ( ( one.how.pad >= 0 && one.how.pad != pad ) || passed >= 1.0f )
			continue;

		float left = one.how.fade ? 1.0f - passed : 1.0f;

		made.low = stock::max ( made.low, one.how.low * left );
		made.high = stock::max ( made.high, one.how.high * left );

	}

	return made;

}

bool play::gripping_due ( gripping_state& of, int32_t pad, bool quiet, int64_t now ) {

	pad_shaken wanted = quiet ? pad_shaken ( ) : gripping_level ( of, pad, now );
	pad_shaken& last = of.pads [ pad ];
	bool still = wanted.low == 0.0f && wanted.high == 0.0f;
	bool stopped = still && ( last.low > 0.0f || last.high > 0.0f );
	bool changed = stock::abs ( wanted.low - last.low ) >= GRIPPING_STEP || stock::abs ( wanted.high - last.high ) >= GRIPPING_STEP;

	if ( !stopped && !changed && ( still || now - last.sent < GRIPPING_KEPT / 2 ) )
		return false;

	last = wanted;
	last.sent = now;

	return true;

}

void play::gripping_send ( gripping_state& of, os::pad_reader& pads, bool quiet, int64_t now ) {

	for ( int32_t i = 0; i < DEVICES_PADS; i++ )
		if ( gripping_due ( of, i, quiet, now ) )
			os::pads_reading_shake ( pads, i, of.pads [ i ].low, of.pads [ i ].high, GRIPPING_KEPT );

	for ( int32_t i = of.shakes.count ( ) - 1; i >= 0; i-- )
		if ( static_cast < double > ( now - of.shakes [ i ].from ) >= static_cast < double > ( of.shakes [ i ].how.seconds ) * 1.0e9 )
			of.shakes.remove ( i );

}