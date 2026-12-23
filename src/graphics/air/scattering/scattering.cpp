#include "graphics/air/scattering/scattering.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

graphics::air_mix graphics::air_mixed ( const air_settings& of, float height ) {

	const stock::vector3 blue = { 0.005802f, 0.013558f, 0.0331f };
	const stock::vector3 ozone = { 0.00065f, 0.001881f, 0.000085f };
	float haze = of.haze * stock::exp ( -height / 1.2f );
	air_mix out;

	out.blue = blue * ( of.blue * stock::exp ( -height / 8.0f ) );
	out.haze = 0.003996f * haze;
	out.lost = out.blue + stock::vector3 { 1.0f, 1.0f, 1.0f } * ( 0.008396f * haze ) + ozone * ( of.ozone * stock::max ( 1.0f - stock::abs ( height - 25.0f ) / 15.0f, 0.0f ) );

	return out;

}

bool graphics::air_way ( float height, float rise, float& length ) {

	float from = AIR_GROUND + height;
	float down = from * from * rise * rise - height * ( 2.0f * AIR_GROUND + height );

	if ( rise < 0.0f && down >= 0.0f ) {

		length = height * ( 2.0f * AIR_GROUND + height ) / ( stock::sqrt ( down ) - from * rise );

		return true;

	}

	float left = ( AIR_THICK - height ) * ( 2.0f * AIR_GROUND + AIR_THICK + height );
	float root = stock::sqrt ( from * from * rise * rise + left );

	length = rise > 0.0f ? left / ( root + from * rise ) : root - from * rise;

	return false;

}

float graphics::air_height ( float height, float rise, float along ) {

	float from = AIR_GROUND + height;
	float more = along * along + 2.0f * from * along * rise;

	return stock::max ( height + more / ( stock::sqrt ( from * from + more ) + from ), 0.0f );

}

stock::vector3 graphics::air_faded ( const stock::vector3& lost, float length ) {

	return { stock::exp ( -lost.x * length ), stock::exp ( -lost.y * length ), stock::exp ( -lost.z * length ) };

}

graphics::air_stride graphics::air_stride_at ( const air_settings& of, float height, float rise, float length, int32_t at, int32_t steps ) {

	float start = static_cast < float > ( at ) / static_cast < float > ( steps );
	float end = static_cast < float > ( at + 1 ) / static_cast < float > ( steps );
	air_stride out;

	out.along = ( start * start + end * end ) * 0.5f * length;
	out.height = air_height ( height, rise, out.along );
	out.mixed = air_mixed ( of, out.height );
	out.faded = air_faded ( out.mixed.lost, ( end * end - start * start ) * length );
	out.share = { ( 1.0f - out.faded.x ) / stock::max ( out.mixed.lost.x, 1.0e-9f ), ( 1.0f - out.faded.y ) / stock::max ( out.mixed.lost.y, 1.0e-9f ), ( 1.0f - out.faded.z ) / stock::max ( out.mixed.lost.z, 1.0e-9f ) };

	return out;

}

float graphics::air_rise ( float height, float rise, float facing, float along, float now ) {

	return ( ( AIR_GROUND + height ) * rise + along * facing ) / ( AIR_GROUND + now );

}

stock::vector3 graphics::air_through ( const air_settings& of, float height, float rise ) {

	const int32_t steps = 64;
	stock::vector3 left = { 1.0f, 1.0f, 1.0f };
	float length = 0.0f;

	air_way ( height, rise, length );

	for ( int32_t i = 0; i < steps; i++ )
		left = left * air_stride_at ( of, height, rise, length, i, steps ).faded;

	return left;

}
float graphics::air_sun_shown ( float height, float rise ) {

	float lowest = -stock::sqrt ( height * ( 2.0f * AIR_GROUND + height ) ) / ( AIR_GROUND + height );

	return stock::smoothstep ( -AIR_SUN_WIDE, AIR_SUN_WIDE, rise - lowest );

}

void graphics::air_through_place ( float height, float rise, float& x, float& y ) {

	float whole = stock::sqrt ( AIR_THICK * ( 2.0f * AIR_GROUND + AIR_THICK ) );
	float side = stock::sqrt ( height * ( 2.0f * AIR_GROUND + height ) );
	float from = AIR_GROUND + height;
	float left = ( AIR_THICK - height ) * ( 2.0f * AIR_GROUND + AIR_THICK + height );
	float root = stock::sqrt ( from * from * rise * rise + left );
	float length = rise > 0.0f ? left / ( root + from * rise ) : root - from * rise;
	float least = AIR_THICK - height;

	x = stock::saturate ( ( length - least ) / ( side + whole - least ) ) * ( AIR_WIDE - 1 ) + 0.5f;
	y = stock::saturate ( side / whole ) * ( AIR_THROUGH_ROWS - 1 ) + 0.5f;

}

void graphics::air_through_cell ( int32_t x, int32_t y, float& height, float& rise ) {

	float whole = stock::sqrt ( AIR_THICK * ( 2.0f * AIR_GROUND + AIR_THICK ) );
	float side = whole * static_cast < float > ( y ) / ( AIR_THROUGH_ROWS - 1 );

	height = side * side / ( stock::sqrt ( side * side + AIR_GROUND * AIR_GROUND ) + AIR_GROUND );

	float least = AIR_THICK - height;
	float length = least + ( side + whole - least ) * static_cast < float > ( x ) / ( AIR_WIDE - 1 );
	float left = ( AIR_THICK - height ) * ( 2.0f * AIR_GROUND + AIR_THICK + height );

	rise = length > 0.0f ? stock::clamp ( ( left - length * length ) / ( 2.0f * ( AIR_GROUND + height ) * length ), -1.0f, 1.0f ) : 1.0f;

}

stock::vector3 graphics::air_read ( const air_tables& from, float x, float y ) {

	float across = stock::clamp ( x - 0.5f, 0.0f, AIR_WIDE - 1.0f );
	float down = stock::clamp ( y - 0.5f, 0.0f, AIR_ROWS - 1.0f );
	int32_t left = stock::min ( static_cast < int32_t > ( across ), AIR_WIDE - 2 );
	int32_t top = stock::min ( static_cast < int32_t > ( down ), AIR_ROWS - 2 );
	float part_x = across - static_cast < float > ( left );
	float part_y = down - static_cast < float > ( top );
	const float* first = from.cells.data ( ) + ( top * AIR_WIDE + left ) * 4;
	const float* under = first + AIR_WIDE * 4;
	float sum [ 3 ] = { };

	for ( int32_t c = 0; c < 3; c++ )
		sum [ c ] = stock::lerp ( stock::lerp ( first [ c ], first [ 4 + c ], part_x ), stock::lerp ( under [ c ], under [ 4 + c ], part_x ), part_y );

	return { sum [ 0 ], sum [ 1 ], sum [ 2 ] };

}

stock::vector3 graphics::air_sunlight ( const air_tables& from, float height, float rise ) {

	float x = 0.0f;
	float y = 0.0f;

	air_through_place ( height, rise, x, y );

	return air_read ( from, x, y ) * air_sun_shown ( height, rise );

}

stock::vector3 graphics::air_many ( const air_tables& from, float height, float sun_rise ) {

	return air_read ( from, ( sun_rise * 0.5f + 0.5f ) * ( AIR_MANY_SIDE - 1 ) + 0.5f, AIR_THROUGH_ROWS + stock::sqrt ( height / AIR_THICK ) * ( AIR_MANY_SIDE - 1 ) + 0.5f );

}

stock::vector3 graphics::air_grounded ( const air_tables& from, float sun_rise ) {

	return stock::vector3 { from.of.ground [ 0 ], from.of.ground [ 1 ], from.of.ground [ 2 ] } * ( air_sunlight ( from, 0.0f, sun_rise ) * ( stock::max ( sun_rise, 0.0f ) / stock::pi_float ) + air_many ( from, 0.0f, sun_rise ) );

}

stock::vector3 graphics::air_many_make ( const air_tables& from, float height, float sun_rise ) {

	const int32_t ways = 32;
	const int32_t steps = 16;
	const stock::vector3 white = { 1.0f, 1.0f, 1.0f };
	stock::vector3 sun = { stock::sqrt ( stock::max ( 1.0f - sun_rise * sun_rise, 0.0f ) ), sun_rise, 0.0f };
	stock::vector3 light = { };
	stock::vector3 kept = { };

	for ( int32_t w = 0; w < ways; w++ ) {

		float rise = 1.0f - ( static_cast < float > ( w ) + 0.5f ) * 2.0f / ways;
		float flat = stock::sqrt ( 1.0f - rise * rise );
		float turn = static_cast < float > ( w ) * 2.39996323f;
		float facing = flat * stock::cos ( turn ) * sun.x + rise * sun.y;
		stock::vector3 view = white;
		float length = 0.0f;
		bool ground = air_way ( height, rise, length );

		for ( int32_t i = 0; i < steps; i++ ) {

			air_stride at = air_stride_at ( from.of, height, rise, length, i, steps );
			stock::vector3 bent = view * at.share * ( at.mixed.blue + white * at.mixed.haze );

			light = light + bent * air_sunlight ( from, at.height, air_rise ( height, sun_rise, facing, at.along, at.height ) ) * ( 0.25f / stock::pi_float );
			kept = kept + bent;
			view = view * at.faded;

		}

		if ( ground )
			light = light + view * air_grounded ( from, air_rise ( height, sun_rise, facing, length, 0.0f ) );

	}

	kept = white - kept * ( 1.0f / ways );

	return { light.x / ways / kept.x, light.y / ways / kept.y, light.z / ways / kept.z };

}
void graphics::air_tables_make ( const air_settings& of, air_tables& out ) {

	out.of = of;
	out.cells.resize ( AIR_WIDE * AIR_ROWS * 4 );
	stock::bytes_zero ( out.cells.data ( ), static_cast < int64_t > ( out.cells.count ( ) ) * 4 );

	for ( int32_t y = 0; y < AIR_THROUGH_ROWS; y++ ) {

		for ( int32_t x = 0; x < AIR_WIDE; x++ ) {

			float height = 0.0f;
			float rise = 0.0f;

			air_through_cell ( x, y, height, rise );

			stock::vector3 through = air_through ( of, height, rise );

			stock::bytes_copy ( out.cells.data ( ) + ( y * AIR_WIDE + x ) * 4, &through, 12 );

		}

	}

	stock::list < float > many;

	many.reserve ( AIR_MANY_SIDE * AIR_MANY_SIDE * 3 );

	for ( int32_t y = 0; y < AIR_MANY_SIDE; y++ ) {

		float share = static_cast < float > ( y ) / ( AIR_MANY_SIDE - 1 );

		for ( int32_t x = 0; x < AIR_MANY_SIDE; x++ ) {

			stock::vector3 made = air_many_make ( out, stock::min ( share * share * AIR_THICK, AIR_THICK - 0.01f ), static_cast < float > ( x ) * 2.0f / ( AIR_MANY_SIDE - 1 ) - 1.0f );

			many.add ( &made.x, 3 );

		}

	}

	for ( int32_t i = 0; i < AIR_MANY_SIDE * AIR_MANY_SIDE; i++ )
		stock::bytes_copy ( out.cells.data ( ) + ( ( AIR_THROUGH_ROWS + i / AIR_MANY_SIDE ) * AIR_WIDE + i % AIR_MANY_SIDE ) * 4, many.data ( ) + i * 3, 12 );

}

stock::vector3 graphics::air_light ( const air_tables& from, float height, const stock::vector3& look, const stock::vector3& sun ) {

	const stock::vector3 white = { 1.0f, 1.0f, 1.0f };
	const float forward = AIR_HAZE_FORWARD;
	stock::vector3 light = { };
	stock::vector3 view = white;
	float facing = stock::dot ( look, sun );
	float around = 1.0f + facing * facing;
	float bottom = 1.0f + forward * forward - 2.0f * forward * facing;
	float blue = 3.0f / ( 16.0f * stock::pi_float ) * around;
	float haze = 3.0f / ( 8.0f * stock::pi_float ) * ( 1.0f - forward * forward ) * around / ( ( 2.0f + forward * forward ) * bottom * stock::sqrt ( bottom ) );
	float length = 0.0f;
	bool ground = air_way ( height, look.y, length );

	for ( int32_t i = 0; i < AIR_STEPS; i++ ) {

		air_stride at = air_stride_at ( from.of, height, look.y, length, i, AIR_STEPS );
		float rise = air_rise ( height, sun.y, facing, at.along, at.height );
		stock::vector3 once = air_sunlight ( from, at.height, rise ) * ( at.mixed.blue * blue + white * ( at.mixed.haze * haze ) );
		stock::vector3 often = air_many ( from, at.height, rise ) * ( at.mixed.blue + white * at.mixed.haze );

		light = light + view * at.share * ( once + often );
		view = view * at.faded;

	}

	return ground ? light + view * air_grounded ( from, air_rise ( height, sun.y, facing, length, 0.0f ) ) : light;

}