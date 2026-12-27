#include "program/calming/calming.h"
#include "os/window/monitors/monitors.h"
#include "os/window/window/window.h"
#include "stock/math/scalar/scalar.h"
#include "workshop/pacing/pacing.h"

void program::calming_wake ( calm_state& state, int64_t now, int64_t hold ) {

	state.busy_until = stock::max ( state.busy_until, now + hold );

}

bool program::calming_due ( calm_state& state, int64_t now ) {

	if ( now + CALMING_WATCH >= state.busy_until )
		return true;

	state.known = false;

	return false;

}

void program::calming_see ( calm_state& state, const graphics::canvas_mark& mark, int64_t now ) {

	bool changed = state.known && mark.flat != state.before.flat;

	if ( ( state.known && mark.scenes != state.before.scenes ) || ( changed && state.changed ) )
		calming_wake ( state, now );

	state.before = mark;
	state.known = true;
	state.changed = changed;

}

int64_t program::calming_rest ( const calm_state& state, int64_t now, bool focused, bool hidden ) {

	if ( hidden )
		return CALMING_HIDDEN;

	if ( now < state.busy_until )
		return 0;

	return focused ? CALMING_NEAR : CALMING_AWAY;

}

float program::calming_refresh ( calm_state& state, const os::window* shown, int64_t now ) {

	os::monitor on;

	if ( state.refresh > 0.0f && now < state.looked + CALMING_LOOK )
		return state.refresh;

	state.looked = now;

	if ( shown && os::monitor_find ( shown->monitor_id, on ) && on.refresh >= 1.0f )
		state.refresh = on.refresh;
	else if ( state.refresh <= 0.0f )
		state.refresh = PACING_USUAL;

	return state.refresh;

}

int32_t program::calming_rate ( int32_t cap, float refresh ) {

	int32_t rate = workshop::pacing_rate_drawn ( cap, refresh );

	return calming_synced ( cap, refresh ) ? rate + rate / 4 : rate;

}

bool program::calming_synced ( int32_t cap, float refresh ) {

	return cap == PACING_SCREEN && refresh < static_cast < float > ( CALMING_SMOOTH );

}