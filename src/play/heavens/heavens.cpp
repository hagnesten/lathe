#include "play/heavens/heavens.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

double play::heavens_days ( const lathe::day_3d& of, double seconds ) {

	int32_t year = stock::clamp ( of.year, 1901, 2099 );
	int32_t month = stock::clamp ( of.month, 1, 12 );
	int32_t day = stock::clamp ( of.day, 1, 31 );
	int32_t whole = 367 * year - 7 * ( year + ( month + 9 ) / 12 ) / 4 + 275 * month / 9 + day - 730531;

	return static_cast < double > ( whole ) - 0.5 + ( static_cast < double > ( of.hour ) - static_cast < double > ( of.zone ) + seconds * static_cast < double > ( of.pace ) / 3600.0 ) / 24.0;

}

play::heavens_place play::heavens_turned ( double along, double beside, double days ) {

	double tilt = ( 23.439 - 0.0000004 * days ) * stock::pi / 180.0;
	double a = along * stock::pi / 180.0;
	double b = beside * stock::pi / 180.0;

	return { stock::atan2 ( stock::sin ( a ) * stock::cos ( b ) * stock::cos ( tilt ) - stock::sin ( b ) * stock::sin ( tilt ), stock::cos ( a ) * stock::cos ( b ) ), stock::asin ( stock::sin ( b ) * stock::cos ( tilt ) + stock::cos ( b ) * stock::sin ( tilt ) * stock::sin ( a ) ) };

}

play::heavens_place play::heavens_sun ( double days ) {

	double round = ( 357.528 + 0.9856003 * days ) * stock::pi / 180.0;

	return heavens_turned ( 280.46 + 0.9856474 * days + 1.915 * stock::sin ( round ) + 0.02 * stock::sin ( 2.0 * round ), 0.0, days );

}

play::heavens_place play::heavens_moon ( double days ) {

	const double along [ 6 ] [ 3 ] = { { 6.29, 135.0, 477198.87 }, { -1.27, 259.3, -413335.36 }, { 0.66, 235.7, 890534.22 }, { 0.21, 269.9, 954397.74 }, { -0.19, 357.5, 35999.05 }, { -0.11, 186.5, 966404.03 } };
	const double beside [ 4 ] [ 3 ] = { { 5.13, 93.3, 483202.02 }, { 0.28, 228.2, 960400.89 }, { -0.28, 318.3, 6003.15 }, { -0.17, 217.6, -407332.21 } };
	double centuries = days / 36525.0;
	double a = 218.32 + 481267.881 * centuries;
	double b = 0.0;

	for ( const double ( &one ) [ 3 ] : along )
		a += one [ 0 ] * stock::sin ( ( one [ 1 ] + one [ 2 ] * centuries ) * stock::pi / 180.0 );

	for ( const double ( &one ) [ 3 ] : beside )
		b += one [ 0 ] * stock::sin ( ( one [ 1 ] + one [ 2 ] * centuries ) * stock::pi / 180.0 );

	return heavens_turned ( a, b, days );

}

stock::vector3 play::heavens_toward ( const lathe::day_3d& of, double days, const heavens_place& place ) {

	double latitude = static_cast < double > ( stock::clamp ( of.latitude, -90.0f, 90.0f ) ) * stock::pi / 180.0;
	double turned = ( 280.460625 + 360.985647368 * days + static_cast < double > ( of.longitude ) ) * stock::pi / 180.0 - place.across;
	double north = static_cast < double > ( of.north ) * stock::pi / 180.0;
	double east = -stock::cos ( place.up ) * stock::sin ( turned );
	double ahead = stock::sin ( place.up ) * stock::cos ( latitude ) - stock::cos ( place.up ) * stock::cos ( turned ) * stock::sin ( latitude );
	double high = stock::sin ( place.up ) * stock::sin ( latitude ) + stock::cos ( place.up ) * stock::cos ( turned ) * stock::cos ( latitude );

	return { static_cast < float > ( east * stock::cos ( north ) + ahead * stock::sin ( north ) ), static_cast < float > ( high ), static_cast < float > ( east * stock::sin ( north ) - ahead * stock::cos ( north ) ) };

}

play::heavens_view play::heavens_seen ( const lathe::day_3d& of, double seconds ) {

	double days = heavens_days ( of, seconds );
	heavens_view out;

	out.sun = heavens_toward ( of, days, heavens_sun ( days ) );
	out.moon = heavens_toward ( of, days, heavens_moon ( days ) );
	out.pole = heavens_toward ( of, days, { 0.0, stock::pi * 0.5 } );
	out.spring = heavens_toward ( of, days, { } );

	return out;

}

void play::heavens_apply ( const lathe::day_3d& of, double seconds, graphics::mesh_light& out ) {

	heavens_view seen = heavens_seen ( of, seconds );
	graphics::night_look& night = out.night;
	bool moonlit = seen.sun.y < HEAVENS_MOON_RISES;
	stock::vector3 from = moonlit ? seen.moon : seen.sun;
	float shone = stock::max ( of.moonlight, 0.0f ) * ( 1.0f - stock::dot ( seen.sun, seen.moon ) ) * 0.5f * ( 1.0f - stock::smoothstep ( HEAVENS_MOON_WHOLE, HEAVENS_MOON_RISES, seen.sun.y ) );

	float dark = 1.0f - stock::smoothstep ( HEAVENS_STARS_WHOLE, HEAVENS_STARS_RISE, seen.sun.y );

	night.on = true;
	night.stars = stock::clamp ( of.stars, 0.0f, 100.0f ) * dark;
	night.moon_size = stock::clamp ( of.moon_size, 0.0f, 20.0f );
	stock::bytes_copy ( night.sun, &seen.sun, 12 );
	stock::bytes_copy ( night.moon, &seen.moon, 12 );
	stock::bytes_copy ( night.pole, &seen.pole, 12 );
	stock::bytes_copy ( night.spring, &seen.spring, 12 );
	out.sun [ 0 ] = -from.x;
	out.sun [ 1 ] = -from.y;
	out.sun [ 2 ] = -from.z;

	for ( int32_t i = 0; i < 3; i++ ) {

		night.moon_light [ i ] = out.sun_color [ i ] * stock::lerp ( HEAVENS_MOON_DAY, HEAVENS_MOON_NIGHT, dark );
		out.sun_color [ i ] *= moonlit ? shone : 1.0f;

	}

	if ( moonlit )
		out.sun_size = 0.0f;

}