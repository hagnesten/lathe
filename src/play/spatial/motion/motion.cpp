#include "play/spatial/motion/motion.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

void play::motion_follow ( motion& state, const stock::vector3d& place, double seconds, float sound_speed ) {

	if ( !( seconds > 0.0 ) ) {

		if ( !state.known )
			state.place = place;

		state.known = true;

		return;

	}

	stock::vector3 moved = stock::relative ( place, state.place ) * static_cast < float > ( 1.0 / seconds );
	bool jumped = !state.known || stock::length ( moved ) > sound_speed * MOTION_JUMP;

	state.velocity = jumped ? stock::vector3 ( ) : state.velocity + ( moved - state.velocity ) * static_cast < float > ( 1.0 - stock::exp ( -seconds / MOTION_SETTLE ) );
	state.place = place;
	state.known = true;

}

float play::motion_doppler ( stock::vector3 listener, stock::vector3 source, stock::vector3 toward_source, float amount, float sound_speed ) {

	if ( !( amount > 0.0f ) )
		return 1.0f;

	float reached = sound_speed + stock::dot ( listener, toward_source ) * amount;
	float left = stock::max ( sound_speed + stock::dot ( source, toward_source ) * amount, sound_speed / MOTION_DOPPLER_MOST );

	return stock::clamp ( reached / left, 1.0f / MOTION_DOPPLER_MOST, MOTION_DOPPLER_MOST );

}