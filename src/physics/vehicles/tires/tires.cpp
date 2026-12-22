#include "physics/vehicles/tires/tires.h"
#include "stock/math/scalar/scalar.h"

float physics::tires_curve ( float share, float slide ) {

	if ( share < 1.0f )
		return share * ( 2.0f - share );

	return 1.0f - ( 1.0f - slide ) * stock::min ( ( share - 1.0f ) * 0.5f, 1.0f );

}

physics::tire_push physics::tires_run ( const tire& of, const tire_facts& now, float step, tire_bend& bend ) {

	float along_most = stock::max ( of.slip, TIRES_LEAST ) * TIRES_REACH;
	float across_most = stock::max ( of.side_slip, TIRES_LEAST ) * TIRES_REACH;
	float relaxed = 1.0f / ( 1.0f + stock::abs ( now.rolling ) * step / TIRES_REACH );
	tire_push made;

	bend.along = ( bend.along + now.slip * step ) * relaxed;
	bend.across = ( bend.across + now.side_slip * step ) * relaxed;

	float along = bend.along / along_most;
	float across = bend.across / across_most;
	float share = stock::sqrt ( along * along + across * across );

	if ( share > TIRES_BEND_MOST ) {

		float kept = TIRES_BEND_MOST / share;

		bend.along *= kept;
		bend.across *= kept;
		along *= kept;
		across *= kept;
		share = TIRES_BEND_MOST;

	}

	if ( !( now.load > 0.0f ) ) {

		bend = tire_bend ( );

		return made;

	}

	float grip = now.load * of.grip;
	float side_grip = now.load * of.side_grip;
	float held = share > 0.0f ? tires_curve ( share, of.slide ) / share : 2.0f;
	float firm = TIRES_DAMPING * 2.0f * stock::max ( 1.0f - share, 0.0f );

	made.share = share;
	made.along = stock::clamp ( grip * held * along + now.slip * firm * stock::sqrt ( 2.0f * grip * now.mass / along_most ), -grip, grip );
	made.across = stock::clamp ( side_grip * held * across + now.side_slip * firm * stock::sqrt ( 2.0f * side_grip * now.side_mass / across_most ), -side_grip, side_grip );

	return made;

}