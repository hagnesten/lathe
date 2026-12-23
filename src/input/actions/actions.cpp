#include "input/actions/actions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

void input::actions_start ( const action_map& map, action_player& player ) {

	player.values.clear ( );
	player.contexts_on.clear ( );
	player.values.fill ( map.actions.count ( ), action_value ( ) );
	player.contexts_on.fill ( stock::max ( 1, map.contexts.count ( ) ), true );
	player.aim = lathe::vector2 ( );

}

int32_t input::actions_find ( const action_map& map, const char* name ) {

	for ( int32_t i = 0; i < map.actions.count ( ); i++ )
		if ( map.actions [ i ].name == name )
			return i;

	return ACTIONS_NONE;

}

int32_t input::actions_context_find ( const action_map& map, const char* name ) {

	for ( int32_t i = 0; i < map.contexts.count ( ); i++ )
		if ( map.contexts [ i ] == name )
			return i;

	return ACTIONS_NONE;

}

bool input::actions_context ( const action_map& map, action_player& player, const char* name, bool on ) {

	int32_t found = actions_context_find ( map, name );

	if ( found < 0 || found >= player.contexts_on.count ( ) )
		return false;

	player.contexts_on [ found ] = on;

	return true;

}

void input::actions_sample ( const action_map& map, action_player& player, const device_state& now, int64_t at ) {

	if ( player.values.count ( ) != map.actions.count ( ) )
		actions_start ( map, player );

	for ( int32_t a = 0; a < map.actions.count ( ); a++ ) {

		const action& one = map.actions [ a ];
		action_value& value = player.values [ a ];
		bool was_held = value.held;
		bool raw = false;
		float x = 0.0f;
		float y = 0.0f;
		raw = actions_live ( one, player ) && actions_read ( one, now, x, y );
		value.before = value.timing;
		actions_time ( one, value.timing, raw, at );
		value.x = x;
		value.y = y;
		value.held = value.timing.held;
		value.pressed = value.held && !was_held;
		value.released = !value.held && was_held;
		value.forced = false;

	}

}

void input::actions_time ( const action& one, action_timing& of, bool raw, int64_t at ) {

	if ( raw && !of.raw )
		of.since = at;

	if ( one.tap > 0 )
		of.held = !raw && of.raw && at - of.since <= one.tap * ACTIONS_MILLISECOND;
	else
		of.held = raw && at - of.since >= one.hold * ACTIONS_MILLISECOND;

	of.raw = raw;

}

int64_t input::actions_due ( const action& one, const action_timing& of ) {

	return of.raw && !of.held && one.tap == 0 ? of.since + one.hold * ACTIONS_MILLISECOND : ACTIONS_NEVER;

}

input::press_rules input::actions_rules ( const action_map& map ) {

	press_rules made;

	for ( const action& one : map.actions ) {

		if ( one.target != action_target::BUTTON )
			continue;

		if ( one.whole )
			made.whole |= 1u << one.bit;

		if ( one.alone )
			made.alone |= 1u << one.bit;

		made.wait [ one.bit ] = one.wait;

	}

	return made;

}

bool input::actions_live ( const action& one, const action_player& player ) {

	return one.context >= 0 && one.context < player.contexts_on.count ( ) && player.contexts_on [ one.context ];

}

bool input::actions_read ( const action& one, const device_state& now, float& x, float& y ) {

	bool raw = false;
	float best = 0.0f;

	x = 0.0f;
	y = 0.0f;

	for ( const binding& bound : one.bindings ) {

		if ( !actions_chord_held ( bound, now ) )
			continue;

		if ( one.kind == action_kind::BUTTON ) {

			raw = raw || actions_down ( bound, now );

		} else if ( one.kind == action_kind::AXIS ) {

			x += actions_axis ( bound, now );

		} else {

			float sx = 0.0f;
			float sy = 0.0f;

			actions_stick ( bound, now, sx, sy );

			float size = stock::abs ( sx ) + stock::abs ( sy );

			if ( size > best ) {

				best = size;
				x = sx;
				y = sy;

			}

		}

	}

	if ( one.kind == action_kind::BUTTON )
		return raw;

	if ( one.kind == action_kind::STICK )
		return best > 0.0f;

	x = stock::clamp ( x, -1.0f, 1.0f );

	return stock::abs ( x ) >= 0.5f;

}

void input::actions_fill ( const action_map& map, const action_player& player, lathe::input& out ) {

	out = lathe::input ( );

	for ( int32_t a = 0; a < map.actions.count ( ) && a < player.values.count ( ); a++ ) {

		const action& one = map.actions [ a ];
		const action_value& value = player.values [ a ];

		if ( one.target == action_target::MOVE ) {

			out.move.x = value.x;
			out.move.y = value.y;

		} else if ( one.target == action_target::LOOK ) {

			out.look.x = value.x;
			out.look.y = value.y;

		} else if ( one.target == action_target::BUTTON && one.bit >= 0 && one.bit < ACTIONS_BITS ) {

			if ( value.held )
				out.buttons |= 1u << one.bit;

			if ( value.pressed )
				out.pressed |= 1u << one.bit;

		}

	}

}

const input::action_value* input::actions_value ( const action_map& map, const action_player& player, const char* name ) {

	int32_t found = actions_find ( map, name );

	return found >= 0 && found < player.values.count ( ) ? &player.values [ found ] : nullptr;

}

bool input::actions_down ( const binding& bound, const device_state& now ) {

	switch ( bound.source ) {

		case bind_source::KEY:
			return actions_key ( now, bound.codes [ 0 ] );

		case bind_source::MOUSE:
			return bound.codes [ 0 ] >= 0 && bound.codes [ 0 ] < DEVICES_MOUSE && now.mouse [ bound.codes [ 0 ] ];

		case bind_source::PAD_BUTTON:
			return actions_pad_button ( now, bound.pad, bound.codes [ 0 ] );

		case bind_source::PAD_AXIS:
			return actions_axis ( bound, now ) >= bound.threshold;

		default:
			return actions_axis ( bound, now ) != 0.0f;

	}

}

float input::actions_axis ( const binding& bound, const device_state& now ) {

	switch ( bound.source ) {

		case bind_source::PAD_AXIS:
			return actions_shape ( actions_pad_axis ( now, bound.pad, bound.codes [ 0 ] ), bound.dead, bound.curve ) * bound.scale;

		case bind_source::KEY_PAIR:
			return ( ( actions_key ( now, bound.codes [ 1 ] ) ? 1.0f : 0.0f ) - ( actions_key ( now, bound.codes [ 0 ] ) ? 1.0f : 0.0f ) ) * bound.scale;

		case bind_source::MOTION:
			return 0.0f;

		case bind_source::KEY_SQUARE:
		case bind_source::PAD_SQUARE:
		case bind_source::PAD_STICK: {

			float x = 0.0f;
			float y = 0.0f;

			actions_stick ( bound, now, x, y );

			return x;

		}

		default:
			return actions_down ( bound, now ) ? bound.scale : 0.0f;

	}

}

void input::actions_stick ( const binding& bound, const device_state& now, float& x, float& y ) {

	x = 0.0f;
	y = 0.0f;

	if ( bound.source == bind_source::KEY_SQUARE || bound.source == bind_source::PAD_SQUARE ) {

		bool pads = bound.source == bind_source::PAD_SQUARE;
		bool down [ 4 ] = { };

		for ( int32_t i = 0; i < 4; i++ )
			down [ i ] = pads ? actions_pad_button ( now, bound.pad, bound.codes [ i ] ) : actions_key ( now, bound.codes [ i ] );

		x = ( down [ 1 ] ? 1.0f : 0.0f ) - ( down [ 0 ] ? 1.0f : 0.0f );
		y = ( down [ 3 ] ? 1.0f : 0.0f ) - ( down [ 2 ] ? 1.0f : 0.0f );

		float length = stock::sqrt ( x * x + y * y );

		if ( length > 1.0f ) {

			x /= length;
			y /= length;

		}

	} else if ( bound.source == bind_source::PAD_STICK ) {

		x = actions_pad_axis ( now, bound.pad, bound.codes [ 0 ] );
		y = actions_pad_axis ( now, bound.pad, bound.codes [ 1 ] );

		float length = stock::sqrt ( x * x + y * y );

		if ( length <= bound.dead || length <= 0.0f ) {

			x = 0.0f;
			y = 0.0f;

			return;

		}

		float shaped = actions_shape ( stock::min ( length, 1.0f ), bound.dead, bound.curve ) / length;

		x *= shaped;
		y *= shaped;

	} else {

		x = actions_axis ( bound, now );

		return;

	}

	x *= bound.scale;
	y *= bound.flip_y ? -bound.scale : bound.scale;

}

float input::actions_pad_axis ( const device_state& now, int32_t pad, int32_t axis ) {

	if ( axis < 0 || axis >= static_cast < int32_t > ( os::pad_axis::COUNT ) )
		return 0.0f;

	float best = 0.0f;

	for ( int32_t i = 0; i < DEVICES_PADS; i++ ) {

		if ( !now.connected [ i ] || ( pad != ACTIONS_ANY_PAD && pad != i ) )
			continue;

		float value = now.pads [ i ].axes [ axis ];

		if ( stock::abs ( value ) > stock::abs ( best ) )
			best = value;

	}

	return best;

}

bool input::actions_pad_button ( const device_state& now, int32_t pad, int32_t button ) {

	for ( int32_t i = 0; i < DEVICES_PADS; i++ )
		if ( now.connected [ i ] && ( pad == ACTIONS_ANY_PAD || pad == i ) && os::pad_held ( now.pads [ i ], static_cast < os::pad_button > ( button ) ) )
			return true;

	return false;

}

bool input::actions_key ( const device_state& now, int32_t key ) {

	return key > 0 && key < DEVICES_KEYS && now.keys [ key ];

}

bool input::actions_chord_held ( const binding& bound, const device_state& now ) {

	if ( !bound.chorded )
		return true;

	if ( bound.chord_source == bind_source::PAD_BUTTON )
		return actions_pad_button ( now, bound.pad, bound.chord );

	if ( bound.chord_source == bind_source::MOUSE )
		return bound.chord >= 0 && bound.chord < DEVICES_MOUSE && now.mouse [ bound.chord ];

	return actions_key ( now, bound.chord );

}

float input::actions_shape ( float value, float dead, float curve ) {

	float size = stock::abs ( value );

	if ( size <= dead || dead >= 1.0f )
		return 0.0f;

	float scaled = stock::min ( 1.0f, ( size - dead ) / ( 1.0f - dead ) );

	if ( curve != 1.0f && curve > 0.0f )
		scaled = stock::pow ( scaled, curve );

	return value < 0.0f ? -scaled : scaled;

}

bool input::actions_capture ( const device_state& before, const device_state& now, binding& out ) {

	for ( int32_t i = 1; i < DEVICES_KEYS; i++ ) {

		if ( now.keys [ i ] && !before.keys [ i ] ) {

			out = binding ( );
			out.source = bind_source::KEY;
			out.codes [ 0 ] = i;

			return true;

		}

	}

	for ( int32_t i = 0; i < DEVICES_MOUSE; i++ ) {

		if ( now.mouse [ i ] && !before.mouse [ i ] ) {

			out = binding ( );
			out.source = bind_source::MOUSE;
			out.codes [ 0 ] = i;

			return true;

		}

	}

	for ( int32_t p = 0; p < DEVICES_PADS; p++ ) {

		if ( !now.connected [ p ] )
			continue;

		uint64_t fresh = now.pads [ p ].buttons & ~( before.connected [ p ] ? before.pads [ p ].buttons : 0ull );

		for ( int32_t b = 0; b < static_cast < int32_t > ( os::pad_button::COUNT ) && fresh; b++ ) {

			if ( !( fresh & ( 1ull << b ) ) )
				continue;

			out = binding ( );
			out.source = bind_source::PAD_BUTTON;
			out.codes [ 0 ] = b;

			return true;

		}

		for ( int32_t a = 0; a < static_cast < int32_t > ( os::pad_axis::COUNT ); a++ ) {

			float was = before.connected [ p ] ? before.pads [ p ].axes [ a ] : 0.0f;
			float is = now.pads [ p ].axes [ a ];

			if ( stock::abs ( is ) < 0.5f || stock::abs ( was ) >= 0.5f )
				continue;

			out = binding ( );
			out.source = bind_source::PAD_AXIS;
			out.codes [ 0 ] = a;
			out.scale = is < 0.0f ? -1.0f : 1.0f;

			return true;

		}

	}

	return false;

}

bool input::actions_rebind ( action_map& map, const char* name, int32_t index, const binding& made ) {

	int32_t found = actions_find ( map, name );

	if ( found < 0 || index < 0 || index > map.actions [ found ].bindings.count ( ) )
		return false;

	if ( index == map.actions [ found ].bindings.count ( ) )
		map.actions [ found ].bindings.push ( made );
	else
		map.actions [ found ].bindings [ index ] = made;

	return true;

}