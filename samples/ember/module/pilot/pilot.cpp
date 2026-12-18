#include "pilot/pilot.h"

void ember::pilot_steer ( lathe::query < const body&, const player& > players, lathe::query < const body&, const spark& > sparks, lathe::query < const body&, const drifter& > drifters, const arena_state& state, pilot_state& pilot, lathe::input& given ) {

	if ( !pilot.on )
		return;

	given.move.x = 0.0f;
	given.move.y = 0.0f;
	given.buttons = 0u;
	given.pressed = 0u;

	if ( pilot.wait > 0 )
		pilot.wait--;

	if ( state.over ) {

		if ( state.tick - state.over_tick >= EMBER_OVER_WAIT + 30 ) {

			given.buttons = EMBER_BUTTON_START;
			given.pressed = EMBER_BUTTON_START;

		}

		return;

	}

	for ( auto [ me, who ] : players ) {

		float aim_x = 0.0f;
		float aim_y = 0.0f;
		float nearest = 1.0e9f;
		bool danger = false;

		for ( auto [ at, glint ] : sparks ) {

			float dx = at.x - me.x;
			float dy = at.y - me.y;
			float square = dx * dx + dy * dy;

			if ( square < nearest ) {

				nearest = square;
				aim_x = dx;
				aim_y = dy;

			}

		}

		float length = lathe::sqrt ( aim_x * aim_x + aim_y * aim_y );

		if ( length > 0.001f ) {

			aim_x /= length;
			aim_y /= length;

		}

		for ( auto [ at, cold ] : drifters ) {

			if ( cold.age < EMBER_WAKE_TICKS - 10 )
				continue;

			float dx = me.x - at.x;
			float dy = me.y - at.y;
			float far = lathe::sqrt ( dx * dx + dy * dy );
			float room = 150.0f + cold.radius;

			if ( far >= room || far < 0.001f )
				continue;

			float shove = ( room - far ) / room * 2.4f;

			aim_x += dx / far * shove;
			aim_y += dy / far * shove;
			danger = danger || far < cold.radius + EMBER_PLAYER_RADIUS + 36.0f;

		}

		length = lathe::sqrt ( aim_x * aim_x + aim_y * aim_y );

		if ( length > 1.0f ) {

			aim_x /= length;
			aim_y /= length;

		}

		given.move.x = aim_x;
		given.move.y = aim_y;

		if ( danger && pilot.wait == 0 && state.dash_wait == 0 && state.heat > EMBER_DASH_COST * 3.0f ) {

			given.buttons = EMBER_BUTTON_DASH;
			given.pressed = EMBER_BUTTON_DASH;
			pilot.wait = 20;

		}

	}

}