#include "play/looking/looking.h"
#include "world/cells/cells.h"

bool play::looking_held ( const play_state& state ) {

	lathe::cursor told;

	if ( !state.playing || state.paused || !state.in )
		return false;

	world::cells_resource ( *state.in, state.in->types.cursor, told );

	if ( told.mode == lathe::CURSOR_SHOWN || told.mode == lathe::CURSOR_HELD )
		return told.mode == lathe::CURSOR_HELD;

	return looking_bound ( state );

}

bool play::looking_bound ( const play_state& state ) {

	int32_t player = state.shared ? input::seating_player ( state.seats, SEATING_KEYBOARD ) : 0;

	if ( !state.controlled || player < 0 )
		return false;

	const input::action_player& of = player == 0 ? state.player : state.seats.others [ player - 1 ];

	for ( const input::action& one : state.controls.actions )
		for ( const input::binding& bound : one.bindings )
			if ( bound.source == input::bind_source::MOTION && input::actions_live ( one, of ) )
				return true;

	return false;

}

void play::looking_blind ( gui::pointer_state& pointer ) {

	pointer.looking = true;
	pointer.inside = false;
	pointer.down = false;
	pointer.wheel = 0.0f;

}