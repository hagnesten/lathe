#include "play/phoning/phoning.h"
#include "play/session/session.h"
#include "os/time/clock/clock.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void play::phoning_look ( void* given, uint32_t which, lathe::phone_look& out ) {

	phoning_state& of = static_cast < play_state* > ( given )->phoning;

	if ( !of.here || which >= lathe::PHONE_SENSES )
		return;

	int64_t now = os::clock_now ( );

	of.asked [ which ] = now;
	out = of.known;
	out.place.age = out.place.answer == lathe::PHONE_KNOWN ? static_cast < float > ( static_cast < double > ( now - of.placed ) / 1.0e9 ) : 0.0f;

}

void play::phoning_begin ( phoning_state& of, bool here ) {

	of = phoning_state ( );
	of.here = here;
	of.known.place.answer = here ? lathe::PHONE_ASKING : lathe::PHONE_NONE;
	of.known.heading.answer = of.known.place.answer;

}

uint32_t play::phoning_wanted ( const phoning_state& of, int64_t now ) {

	uint32_t wanted = 0;

	for ( uint32_t i = 0; i < lathe::PHONE_SENSES; i++ )
		if ( of.asked [ i ] != 0 && now - of.asked [ i ] < PHONING_KEPT )
			wanted |= 1u << i;

	return wanted;

}

void play::phoning_refuse ( phoning_state& of, uint32_t which ) {

	if ( which == lathe::PHONE_PLACE )
		of.known.place = { lathe::PHONE_REFUSED };
	else
		of.known.heading = { lathe::PHONE_REFUSED };

}

bool play::phoning_place ( phoning_state& of, const double ( &given ) [ 4 ], int64_t now ) {

	if ( given [ 0 ] < -90.0 || given [ 0 ] > 90.0 || given [ 1 ] < -180.0 || given [ 1 ] > 180.0 || given [ 2 ] < 0.0 )
		return false;

	of.known.place = { lathe::PHONE_KNOWN, given [ 0 ], given [ 1 ], static_cast < float > ( given [ 2 ] ), static_cast < float > ( given [ 3 ] ) };
	of.placed = now;

	return true;

}

void play::phoning_head ( phoning_state& of, double degrees ) {

	double turns = stock::floor ( degrees / 360.0 );

	of.known.heading = { lathe::PHONE_KNOWN, static_cast < float > ( degrees - turns * 360.0 ) };

}

double play::phoning_facing ( double alpha, double beta, double gamma, double turned ) {

	double a = alpha / PHONING_DEGREES;
	double b = beta / PHONING_DEGREES;
	double g = gamma / PHONING_DEGREES;
	double o = turned / PHONING_DEGREES;
	double across_east = stock::cos ( a ) * stock::cos ( g ) - stock::sin ( a ) * stock::sin ( b ) * stock::sin ( g );
	double across_north = stock::sin ( a ) * stock::cos ( g ) + stock::cos ( a ) * stock::sin ( b ) * stock::sin ( g );
	double up_east = -stock::sin ( a ) * stock::cos ( b );
	double up_north = stock::cos ( a ) * stock::cos ( b );
	double behind_east = -stock::cos ( a ) * stock::sin ( g ) - stock::sin ( a ) * stock::sin ( b ) * stock::cos ( g );
	double behind_north = -stock::sin ( a ) * stock::sin ( g ) + stock::cos ( a ) * stock::sin ( b ) * stock::cos ( g );
	double east = up_east * stock::cos ( o ) + across_east * stock::sin ( o ) + behind_east;
	double north = up_north * stock::cos ( o ) + across_north * stock::sin ( o ) + behind_north;

	return stock::atan2 ( east, north ) * PHONING_DEGREES;

}