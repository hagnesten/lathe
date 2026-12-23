#include "graphics/scaling/scaling.h"
#include "stock/math/scalar/scalar.h"

float graphics::scaling_of ( const scaling_settings& settings, int32_t steps ) {

	return stock::max ( settings.scale - static_cast < float > ( steps ) * SCALING_STEP, stock::min ( settings.least, settings.scale ) );

}

double graphics::scaling_spent ( const gpu::timing_frame& timed ) {

	int64_t spent = 0;

	for ( const gpu::timing_pass& one : timed.passes )
		if ( one.depth == 0 )
			spent += one.length;

	return static_cast < double > ( spent ) * 1.0e-9;

}

bool graphics::scaling_step ( scaling_eye& eye, const scaling_settings& settings, uint64_t timed, double spent ) {

	if ( timed <= eye.changed || timed == eye.seen )
		return false;

	double steadily = stock::min ( spent, eye.before );
	float now = scaling_of ( settings, eye.steps );
	float larger = scaling_of ( settings, eye.steps - 1 );
	double room = 1.0 / static_cast < double > ( settings.rate );
	double grown = spent * static_cast < double > ( larger * larger / ( now * now ) );
	int32_t steps = eye.steps;

	eye.seen = timed;
	eye.before = spent;
	eye.calm = eye.steps > 0 && grown < room * SCALING_AIM ? eye.calm + 1 : 0;

	if ( steadily > room * SCALING_OVER ) {

		double wanted = static_cast < double > ( now ) * stock::sqrt ( room * SCALING_AIM / steadily );

		while ( static_cast < double > ( scaling_of ( settings, steps ) ) > wanted && scaling_of ( settings, steps ) > scaling_of ( settings, steps + 1 ) )
			steps++;

	} else if ( eye.calm >= SCALING_CALM ) {

		steps--;

	}

	if ( steps == eye.steps )
		return false;

	eye.steps = steps;
	eye.calm = 0;
	eye.before = 0.0;

	return true;

}