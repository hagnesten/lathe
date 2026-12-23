#include "input/fingers/fingers.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "sdk/lathe/lathe.h"

void input::fingers_land ( finger_state& of, const finger& one, int64_t at, device_frame& held ) {

	if ( fingers_find ( of, one.now.id ) != FINGERS_NONE || of.down.count ( ) == FINGERS_MOST )
		return;

	of.down.push ( one );
	of.down.back ( ).since = at;

	if ( one.use == finger_use::STICK )
		fingers_stick ( one, at, held );
	else if ( one.use == finger_use::PRESS )
		fingers_switch ( change_kind::SCREEN_PRESS, one.action, true, at, held );
	else if ( one.use == finger_use::FREE )
		fingers_span ( of, at, held );

}

void input::fingers_move ( finger_state& of, const os::contact& now, int64_t at, device_frame& held ) {

	int32_t found = fingers_find ( of, now.id );

	if ( found == FINGERS_NONE )
		return;

	finger& one = of.down [ found ];
	device_change drag;

	drag.time = at;
	drag.kind = change_kind::DRAG;
	drag.dx = ( now.x - one.now.x ) / of.unit;
	drag.dy = ( now.y - one.now.y ) / of.unit;
	one.now = now;

	if ( one.use == finger_use::STICK )
		fingers_stick ( one, at, held );

	if ( one.use == finger_use::STICK || one.use == finger_use::WIDGET )
		return;

	if ( one.use == finger_use::FREE && of.paired ) {

		fingers_span ( of, at, held );

		return;

	}

	if ( drag.dx != 0.0f || drag.dy != 0.0f )
		stamps_add ( held.changes, drag );

	if ( one.use == finger_use::FREE )
		fingers_swipe ( of, one, at, held );

}

void input::fingers_lift ( finger_state& of, uint32_t id, bool taken, int64_t at, device_frame& held ) {

	int32_t found = fingers_find ( of, id );

	if ( found == FINGERS_NONE )
		return;

	finger one = of.down [ found ];

	of.down.remove ( found );

	if ( one.use == finger_use::STICK ) {

		one.now.x = one.from_x;
		one.now.y = one.from_y;
		fingers_stick ( one, at, held );

	} else if ( one.use == finger_use::PRESS ) {

		fingers_switch ( change_kind::SCREEN_PRESS, one.action, false, at, held );

	} else if ( one.use == finger_use::FREE ) {

		if ( one.resting )
			fingers_switch ( change_kind::GESTURE, static_cast < int32_t > ( gesture::LONG_PRESS ), false, at, held );

		fingers_span ( of, at, held );

		if ( !taken )
			fingers_tap ( of, one, at, held );

	}

}

void input::fingers_wait ( finger_state& of, int64_t now, device_frame& held ) {

	for ( finger& one : of.down ) {

		if ( one.use != finger_use::FREE || one.strayed || one.spent || now - one.since < FINGERS_LONG )
			continue;

		one.spent = true;
		one.resting = true;
		fingers_switch ( change_kind::GESTURE, static_cast < int32_t > ( gesture::LONG_PRESS ), true, one.since + FINGERS_LONG, held );

	}

}

int32_t input::fingers_find ( const finger_state& of, uint32_t id ) {

	for ( int32_t i = 0; i < of.down.count ( ); i++ )
		if ( of.down [ i ].now.id == id )
			return i;

	return FINGERS_NONE;

}

bool input::fingers_pair ( const finger_state& of, const finger*& first, const finger*& second ) {

	first = nullptr;
	second = nullptr;

	for ( const finger& one : of.down ) {

		if ( one.use != finger_use::FREE )
			continue;

		if ( first ) {

			second = &one;

			return true;

		}

		first = &one;

	}

	return false;

}

void input::fingers_span ( finger_state& of, int64_t at, device_frame& held ) {

	const finger* first = nullptr;
	const finger* second = nullptr;
	bool paired = fingers_pair ( of, first, second );
	float spread = 0.0f;

	if ( paired ) {

		float dx = second->now.x - first->now.x;
		float dy = second->now.y - first->now.y;
		float apart = stock::max ( stock::sqrt ( dx * dx + dy * dy ), FINGERS_APART_LEAST * of.unit );
		float angle = stock::atan2 ( dy, dx );

		if ( !of.paired ) {

			of.apart = apart;
			of.angle = angle;
			of.turned = 0.0f;

			for ( finger& one : of.down )
				one.spent = one.spent || one.use == finger_use::FREE;

		}

		of.turned += stock::wrap ( angle - of.angle, -LATHE_PI, LATHE_PI );
		of.angle = angle;
		spread = stock::clamp ( stock::log2 ( apart / of.apart ), -1.0f, 1.0f );

	} else {

		of.turned = 0.0f;

	}

	of.paired = paired;
	fingers_slide ( change_kind::GESTURE_AXIS, static_cast < int32_t > ( gesture_axis::SPREAD ), spread, at, held );
	fingers_slide ( change_kind::GESTURE_AXIS, static_cast < int32_t > ( gesture_axis::TWIST ), stock::clamp ( of.turned / ( LATHE_PI * 0.5f ), -1.0f, 1.0f ), at, held );

}

void input::fingers_reach ( const finger& one, float& x, float& y ) {

	x = ( one.now.x - one.from_x ) / one.reach;
	y = ( one.now.y - one.from_y ) / one.reach;

	float length = stock::sqrt ( x * x + y * y );

	if ( length > 1.0f ) {

		x /= length;
		y /= length;

	}

}

void input::fingers_stick ( const finger& one, int64_t at, device_frame& held ) {

	float x = 0.0f;
	float y = 0.0f;

	fingers_reach ( one, x, y );
	fingers_slide ( change_kind::SCREEN_AXIS, one.action * 2, x, at, held );
	fingers_slide ( change_kind::SCREEN_AXIS, one.action * 2 + 1, y, at, held );

}

void input::fingers_swipe ( finger_state& of, finger& one, int64_t at, device_frame& held ) {

	float x = ( one.now.x - one.from_x ) / of.unit;
	float y = ( one.now.y - one.from_y ) / of.unit;
	float across = stock::abs ( x );
	float along = stock::abs ( y );

	one.strayed = one.strayed || across > FINGERS_STILL || along > FINGERS_STILL;

	if ( one.spent || stock::max ( across, along ) < FINGERS_SWIPE )
		return;

	one.spent = true;

	if ( at - one.since > FINGERS_SWIFT )
		return;

	if ( across >= along )
		fingers_flick ( x < 0.0f ? gesture::SWIPE_LEFT : gesture::SWIPE_RIGHT, at, held );
	else
		fingers_flick ( y < 0.0f ? gesture::SWIPE_UP : gesture::SWIPE_DOWN, at, held );

}

void input::fingers_tap ( finger_state& of, const finger& one, int64_t at, device_frame& held ) {

	if ( one.strayed || one.spent || at - one.since > FINGERS_TAP )
		return;

	float reach = FINGERS_NEAR * of.unit;
	bool again = of.tapped && at - of.tapped_at <= FINGERS_AGAIN && stock::abs ( one.now.x - of.tapped_x ) <= reach && stock::abs ( one.now.y - of.tapped_y ) <= reach;

	fingers_flick ( gesture::TAP, at, held );

	if ( again )
		fingers_flick ( gesture::DOUBLE_TAP, at, held );

	of.tapped = !again;
	of.tapped_at = at;
	of.tapped_x = one.now.x;
	of.tapped_y = one.now.y;

}

void input::fingers_flick ( gesture which, int64_t at, device_frame& held ) {

	fingers_switch ( change_kind::GESTURE, static_cast < int32_t > ( which ), true, at, held );
	fingers_switch ( change_kind::GESTURE, static_cast < int32_t > ( which ), false, at, held );

}

void input::fingers_switch ( change_kind kind, int32_t code, bool down, int64_t at, device_frame& held ) {

	device_change made;

	made.time = at;
	made.kind = kind;
	made.code = code;
	made.down = down;
	stamps_add ( held.changes, made );
	devices_apply ( held, made, true );

}

void input::fingers_slide ( change_kind kind, int32_t code, float value, int64_t at, device_frame& held ) {

	device_change made;

	made.time = at;
	made.kind = kind;
	made.code = code;
	made.before = kind == change_kind::GESTURE_AXIS ? held.touch.spans [ code ] : held.touch.sticks [ code ];
	made.after = value;

	if ( made.before == value )
		return;

	stamps_add ( held.changes, made );
	devices_apply ( held, made, true );

}