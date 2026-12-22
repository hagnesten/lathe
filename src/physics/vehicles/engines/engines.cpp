#include "physics/vehicles/engines/engines.h"
#include "stock/math/scalar/scalar.h"

float physics::engines_share ( const engine& of, float speed ) {

	bool rising = speed < of.peak;
	float span = stock::max ( rising ? of.peak - of.idle : of.limit - of.peak, 1.0f );
	float away = stock::min ( stock::abs ( speed - of.peak ) / span, 1.0f );

	return 1.0f - ( 1.0f - ( rising ? ENGINES_LOW_SHARE : ENGINES_HIGH_SHARE ) ) * away * away;

}

float physics::engines_torque ( const engine& of, float speed, float throttle ) {

	float idling = stock::clamp ( ( of.idle - speed ) / ( of.idle * ENGINES_IDLE_BAND ), 0.0f, 1.0f );
	float allowed = stock::clamp ( ( of.limit - speed ) / ( of.limit * ENGINES_LIMIT_BAND ), 0.0f, 1.0f );
	float open = stock::max ( throttle, idling ) * allowed;

	return of.torque * ( engines_share ( of, speed ) * open - of.drag * ( 1.0f - open ) * speed / of.limit );

}

float physics::engines_run ( const engine& of, float speed, float throttle, float step ) {

	return stock::max ( speed + engines_torque ( of, speed, throttle ) * step / of.inertia, 0.0f );

}

float physics::engines_ratio ( const gearbox& of, int32_t gear ) {

	if ( gear == 0 )
		return 0.0f;

	if ( gear < 0 )
		return -of.reverse * of.axle;

	float at = of.gears > 1 ? static_cast < float > ( gear - 1 ) / static_cast < float > ( of.gears - 1 ) : 0.0f;

	return of.axle / ( ( 1.0f - at ) / of.low + at / of.high );

}

int32_t physics::engines_shift ( const gearbox& of, int32_t gear, float wheel_speed ) {

	if ( gear < 1 )
		return gear;

	if ( gear < of.gears && wheel_speed * engines_ratio ( of, gear ) > of.shift_up )
		return gear + 1;

	if ( gear > 1 && wheel_speed * engines_ratio ( of, gear ) < of.shift_down && wheel_speed * engines_ratio ( of, gear - 1 ) < of.shift_up )
		return gear - 1;

	return gear;

}

float physics::engines_clutch ( const engine& of, float speed, float driven, float throttle ) {

	if ( driven >= of.idle )
		return ENGINES_CLUTCH * of.torque;

	if ( !( throttle > 0.0f ) )
		return 0.0f;

	return ENGINES_CLUTCH * of.torque * stock::clamp ( ( speed - of.idle ) / ( of.idle * ENGINES_BITE ), 0.0f, 1.0f );

}