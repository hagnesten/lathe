#include "play/gripping/gripping.h"
#include "play/session/session.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"

static_assert ( static_cast < uint32_t > ( os::pad_button::EXTRA ) == lathe::PAD_EXTRA && static_cast < uint32_t > ( os::pad_button::DPAD_RIGHT ) == lathe::PAD_RIGHT );
static_assert ( static_cast < uint32_t > ( os::pad_axis::COUNT ) == lathe::PAD_AXES && static_cast < uint32_t > ( os::pad_axis::STEER ) == lathe::PAD_AXIS_STEER );
static_assert ( static_cast < uint32_t > ( os::pad_family::JOYCON_RIGHT ) == lathe::PAD_JOYCON_RIGHT && static_cast < uint32_t > ( os::trigger_feel::BUZZ ) == lathe::TRIGGER_BUZZ );

void play::gripping_context ( void* given, const char* name, bool on ) {

	play_state& state = *static_cast < play_state* > ( given );

	for ( int32_t player = 0; player < state.controls.players && state.controlled; player++ )
		input::actions_context ( state.controls, play_player ( state, player ), name, on );

}

int32_t play::gripping_seat ( void* given, int32_t player, bool leave ) {

	play_state& state = *static_cast < play_state* > ( given );
	int32_t pad = input::seating_pad ( state.seats, player );

	if ( leave && player >= 0 && player < LATHE_LOCAL_PLAYERS )
		state.seats.devices [ player ] = SEATING_NOBODY;

	return pad;

}

bool play::gripping_read ( void* given, const char* action, int32_t player, lathe::control& out ) {

	play_state& state = *static_cast < play_state* > ( given );
	bool known = state.controlled && player >= 0 && player < state.controls.players;
	const input::action_value* found = known ? input::actions_value ( state.controls, play_player ( state, player ), action ) : nullptr;

	if ( !found )
		return false;

	out.x = found->x;
	out.y = found->y;
	out.held = found->held;
	out.pressed = found->presses != found->shown;

	return true;

}

void play::gripping_shown ( play_state& state ) {

	for ( int32_t player = 0; player < state.controls.players && state.controlled; player++ )
		for ( input::action_value& one : play_player ( state, player ).values )
			one.shown = one.presses;

}

void play::gripping_ask ( void* given, const lathe::pad_shake& one ) {

	play_state& state = *static_cast < play_state* > ( given );

	if ( !state.watch.on )
		gripping_shake ( state.gripping, one, os::clock_now ( ) );

}

bool play::gripping_down ( void* given, const char* name, bool mouse ) {

	const play_state& state = *static_cast < play_state* > ( given );
	const input::device_state& held = state.gripping.held;

	if ( input::remapping_busy ( state.desk ) )
		return false;

	if ( !mouse )
		return held.keys [ static_cast < int32_t > ( input::devices_key_named ( name ) ) ];

	int32_t button = static_cast < int32_t > ( input::devices_mouse_named ( name ) );

	return button < DEVICES_MOUSE && held.mouse [ button ];

}

bool play::gripping_pad ( void* given, int32_t pad, lathe::pad_look& out ) {

	const play_state& state = *static_cast < play_state* > ( given );

	if ( pad < 0 || pad >= DEVICES_PADS || !state.gripping.held.connected [ pad ] || input::remapping_busy ( state.desk ) )
		return false;

	const os::pad_state& from = state.gripping.held.pads [ pad ];

	out.connected = true;
	out.charging = from.charging;
	out.make = static_cast < lathe::pad_make > ( state.gripping.families [ pad ] );
	out.buttons = from.buttons;
	out.turn = { from.gyro [ 0 ], from.gyro [ 1 ], from.gyro [ 2 ] };
	out.push = { from.acceleration [ 0 ], from.acceleration [ 1 ], from.acceleration [ 2 ] };
	out.battery = from.battery;

	for ( uint32_t i = 0; i < lathe::PAD_AXES; i++ )
		out.axes [ i ] = from.axes [ i ];

	for ( int32_t i = 0; i < PAD_TOUCH_COUNT; i++ )
		out.fingers [ i ] = { from.touches [ i ].down, from.touches [ i ].id, { from.touches [ i ].x, from.touches [ i ].y } };

	return true;

}

void play::gripping_light ( void* given, const lathe::vector3& color, int32_t pad ) {

	play_state& state = *static_cast < play_state* > ( given );

	for ( int32_t i = 0; i < DEVICES_PADS && !state.watch.on; i++ ) {

		os::pad_dress& wanted = state.gripping.wanted [ i ];

		if ( pad >= 0 && pad != i )
			continue;

		wanted.lit = true;
		wanted.light [ 0 ] = gripping_share ( color.x );
		wanted.light [ 1 ] = gripping_share ( color.y );
		wanted.light [ 2 ] = gripping_share ( color.z );

	}

}

void play::gripping_trigger ( void* given, const lathe::pad_trigger& one ) {

	play_state& state = *static_cast < play_state* > ( given );
	os::pad_trigger made;

	made.feel = one.feel <= lathe::TRIGGER_BUZZ ? static_cast < os::trigger_feel > ( one.feel ) : os::trigger_feel::LOOSE;
	made.from = gripping_share ( one.from );
	made.to = gripping_share ( one.to );
	made.strength = gripping_share ( one.strength );
	made.rate = one.rate > 1.0f ? stock::min ( one.rate, 255.0f ) : 1.0f;

	for ( int32_t i = 0; i < DEVICES_PADS && !state.watch.on; i++ )
		if ( one.pad < 0 || one.pad == i )
			( one.right ? state.gripping.wanted [ i ].right : state.gripping.wanted [ i ].left ) = made;

}

void play::gripping_force ( void* given, const lathe::pad_force& one ) {

	play_state& state = *static_cast < play_state* > ( given );
	const float pulls [ PAD_PULLS ] = { gripping_share ( one.push ) - gripping_share ( -one.push ), gripping_share ( one.center ), gripping_share ( one.drag ) };

	for ( int32_t i = 0; i < DEVICES_PADS && !state.watch.on; i++ )
		for ( int32_t each = 0; each < PAD_PULLS && ( one.pad < 0 || one.pad == i ); each++ )
			state.gripping.wanted [ i ].pulls [ each ] = pulls [ each ];

}

void play::gripping_start ( gripping_state& of ) {

	of.shakes.clear ( );
	of.held = input::device_state ( );

	for ( os::pad_dress& one : of.wanted )
		one = os::pad_dress ( );

}

void play::gripping_shake ( gripping_state& of, const lathe::pad_shake& one, int64_t now ) {

	pad_shaking made;

	if ( !( one.seconds > 0.0f ) )
		return;

	if ( of.shakes.count ( ) >= GRIPPING_SHAKES_MOST )
		of.shakes.remove ( 0 );

	made.how = one;
	made.how.low = gripping_share ( one.low );
	made.how.high = gripping_share ( one.high );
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

float play::gripping_share ( float value ) {

	return value > 0.0f ? stock::min ( value, 1.0f ) : 0.0f;

}

void play::gripping_send ( gripping_state& of, os::pad_reader& pads, const input::device_frame& held, bool quiet, int64_t now ) {

	of.held = quiet ? input::device_state ( ) : static_cast < const input::device_state& > ( held );

	for ( int32_t i = 0; i < DEVICES_PADS; i++ ) {

		of.families [ i ] = held.families [ i ];

		if ( gripping_due ( of, i, quiet, now ) )
			os::pads_reading_shake ( pads, i, of.pads [ i ].low, of.pads [ i ].high, GRIPPING_KEPT );

		os::pad_dress worn = of.wanted [ i ];

		if ( quiet ) {

			worn.left = os::pad_trigger ( );
			worn.right = os::pad_trigger ( );

			for ( float& one : worn.pulls )
				one = 0.0f;

		}

		os::pads_reading_dress ( pads, i, worn );

	}

	for ( int32_t i = of.shakes.count ( ) - 1; i >= 0; i-- )
		if ( static_cast < double > ( now - of.shakes [ i ].from ) >= static_cast < double > ( of.shakes [ i ].how.seconds ) * 1.0e9 )
			of.shakes.remove ( i );

}