#include "graphics/reflections/reflections.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

stock::vector2 graphics::reflections_spread_point ( int32_t index, int32_t count ) {

	uint32_t bits = static_cast < uint32_t > ( index );
	uint32_t turned = 0;

	for ( int32_t i = 0; i < 32; i++ )
		turned |= ( bits >> i & 1u ) << ( 31 - i );

	return { ( static_cast < float > ( index ) + 0.5f ) / static_cast < float > ( count ), static_cast < float > ( turned >> 8 ) / 16777216.0f };

}

stock::vector3 graphics::reflections_half ( stock::vector2 at, float rough ) {

	float spread = stock::max ( rough * rough, REFLECTIONS_LEAST_SPREAD );
	float up = stock::sqrt ( ( 1.0f - at.x ) / ( 1.0f + ( spread * spread - 1.0f ) * at.x ) );
	float out = stock::sqrt ( stock::max ( 1.0f - up * up, 0.0f ) );
	float turn = at.y * 2.0f * stock::pi_float;

	return { out * stock::cos ( turn ), out * stock::sin ( turn ), up };

}

stock::vector2 graphics::reflections_strength ( float facing, float rough ) {

	float spread = stock::max ( rough * rough, REFLECTIONS_LEAST_SPREAD );
	float square = spread * spread;
	float up = stock::max ( facing, 0.0001f );
	float hidden = ( stock::sqrt ( 1.0f + square * ( 1.0f / ( up * up ) - 1.0f ) ) - 1.0f ) * 0.5f;
	stock::vector3 seen = { stock::sqrt ( 1.0f - up * up ), 0.0f, up };
	stock::vector3 bent = stock::normalize ( stock::vector3 { seen.x * spread, 0.0f, up } );
	stock::vector2 sum = { };

	for ( int32_t i = 0; i < REFLECTIONS_TABLE_SAMPLES; i++ ) {

		stock::vector2 at = reflections_spread_point ( i, REFLECTIONS_TABLE_SAMPLES );
		float rise = ( 1.0f - at.x ) * ( 1.0f + bent.z ) - bent.z;
		float out = stock::sqrt ( stock::max ( 1.0f - rise * rise, 0.0f ) );
		float turn = at.y * 2.0f * stock::pi_float;
		stock::vector3 half = stock::normalize ( stock::vector3 { ( out * stock::cos ( turn ) + bent.x ) * spread, out * stock::sin ( turn ) * spread, rise + bent.z } );
		float along = stock::dot ( seen, half );
		float light = 2.0f * along * half.z - seen.z;

		if ( light <= 0.0f )
			continue;

		float blocked = ( stock::sqrt ( 1.0f + square * ( 1.0f / ( light * light ) - 1.0f ) ) - 1.0f ) * 0.5f;
		float part = ( 1.0f + hidden ) / ( 1.0f + hidden + blocked );
		float edge = stock::max ( 1.0f - along, 0.0f );
		float grazing = edge * edge * edge * edge * edge;

		sum.x += part * ( 1.0f - grazing );
		sum.y += part * grazing;

	}

	return sum / static_cast < float > ( REFLECTIONS_TABLE_SAMPLES );

}

stock::vector2 graphics::reflections_sky_share ( stock::vector3 toward, float rough ) {

	stock::vector3 across = stock::normalize ( stock::any_perpendicular ( toward ) );
	stock::vector3 up = stock::cross ( toward, across );
	stock::vector2 sum = { };
	float total = 0.0f;

	for ( int32_t i = 0; i < REFLECTIONS_TABLE_SAMPLES; i++ ) {

		stock::vector3 half = reflections_half ( reflections_spread_point ( i, REFLECTIONS_TABLE_SAMPLES ), rough );
		float light = 2.0f * half.z * half.z - 1.0f;

		if ( light <= 0.0f )
			continue;

		float rise = ( across.y * half.x + up.y * half.y ) * 2.0f * half.z + toward.y * light;

		sum.x += stock::sqrt ( stock::max ( rise, 0.0f ) ) * light;
		sum.y += stock::sqrt ( stock::max ( -rise, 0.0f ) ) * light;
		total += light;

	}

	return sum / total;

}

stock::vector2 graphics::reflections_sky_share_even ( stock::vector3 toward ) {

	stock::vector3 across = stock::normalize ( stock::any_perpendicular ( toward ) );
	stock::vector3 up = stock::cross ( toward, across );
	stock::vector2 sum = { };

	for ( int32_t i = 0; i < REFLECTIONS_TABLE_SAMPLES; i++ ) {

		stock::vector2 at = reflections_spread_point ( i, REFLECTIONS_TABLE_SAMPLES );
		float out = stock::sqrt ( at.x );
		float turn = at.y * 2.0f * stock::pi_float;
		float rise = across.y * out * stock::cos ( turn ) + up.y * out * stock::sin ( turn ) + toward.y * stock::sqrt ( 1.0f - at.x );

		sum.x += stock::sqrt ( stock::max ( rise, 0.0f ) );
		sum.y += stock::sqrt ( stock::max ( -rise, 0.0f ) );

	}

	return sum / static_cast < float > ( REFLECTIONS_TABLE_SAMPLES );

}

void graphics::reflections_table ( stock::list < uint16_t >& out ) {

	out.clear ( );
	out.reserve ( REFLECTIONS_ACROSS * REFLECTIONS_ROWS * 4 );

	for ( int32_t y = 0; y < REFLECTIONS_ROWS; y++ ) {

		float rough = static_cast < float > ( y ) / static_cast < float > ( REFLECTIONS_ROUGHS - 1 );

		for ( int32_t x = 0; x < REFLECTIONS_ACROSS; x++ ) {

			float at = static_cast < float > ( x ) / static_cast < float > ( REFLECTIONS_ACROSS - 1 );
			float signed_root = at * 2.0f - 1.0f;
			float rise = signed_root * stock::abs ( signed_root );
			stock::vector3 toward = { stock::sqrt ( 1.0f - rise * rise ), rise, 0.0f };
			bool even = y == REFLECTIONS_ROUGHS;
			stock::vector2 strength = even ? stock::vector2 { } : reflections_strength ( at, rough );
			stock::vector2 share = even ? reflections_sky_share_even ( toward ) : reflections_sky_share ( toward, rough );

			out.push ( stock::half_from_float ( strength.x ) );
			out.push ( stock::half_from_float ( strength.y ) );
			out.push ( stock::half_from_float ( share.x ) );
			out.push ( stock::half_from_float ( share.y ) );

		}

	}

}

float graphics::reflections_level_rough ( int32_t level ) {

	return stock::exp2 ( static_cast < float > ( level - REFLECTIONS_LEVELS + 1 ) * 0.5f );

}

void graphics::reflections_cube_make ( const image::picture& panorama, reflection_cube& out ) {

	const stock::vector3 faces [ 6 ] [ 3 ] = {
		{ { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, -1.0f, 0.0f } },
		{ { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f } },
		{ { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
		{ { 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } },
		{ { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } },
		{ { 0.0f, 0.0f, -1.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } }
	};
	int32_t side = REFLECTIONS_CUBE_SIDE;

	for ( stock::list < stock::vector3 >& level : out.levels ) {

		level.clear ( );
		level.reserve ( side * side * 6 );
		side /= 2;

	}

	side = REFLECTIONS_CUBE_SIDE;

	for ( int32_t i = 0; i < side * side * 6; i++ ) {

		const stock::vector3* face = faces [ i / ( side * side ) ];
		float u = ( static_cast < float > ( i % side ) + 0.5f ) * 2.0f / static_cast < float > ( side ) - 1.0f;
		float v = ( static_cast < float > ( i / side % side ) + 0.5f ) * 2.0f / static_cast < float > ( side ) - 1.0f;
		stock::vector3 toward = stock::normalize ( face [ 0 ] + face [ 1 ] * u + face [ 2 ] * v );
		float x = ( stock::atan2 ( toward.x, -toward.z ) / ( 2.0f * stock::pi_float ) + 0.5f ) * static_cast < float > ( panorama.width ) - 0.5f;
		float y = stock::clamp ( stock::acos ( stock::clamp ( toward.y, -1.0f, 1.0f ) ) / stock::pi_float * static_cast < float > ( panorama.height ) - 0.5f, 0.0f, static_cast < float > ( panorama.height - 1 ) );
		int32_t left = static_cast < int32_t > ( stock::floor ( x ) );
		int32_t top = static_cast < int32_t > ( y );
		float part_x = x - static_cast < float > ( left );
		float part_y = y - static_cast < float > ( top );
		stock::vector3 sum = { };

		for ( int32_t corner = 0; corner < 4; corner++ ) {

			int32_t column = ( left + ( corner & 1 ) + panorama.width ) % panorama.width;
			int32_t row = stock::min ( top + ( corner >> 1 ), panorama.height - 1 );
			float share = ( corner & 1 ? part_x : 1.0f - part_x ) * ( corner >> 1 ? part_y : 1.0f - part_y );
			float color [ 4 ] = { };

			panorama.read ( column, row, color );
			sum = sum + stock::vector3 { color [ 0 ], color [ 1 ], color [ 2 ] } * share;

		}

		out.levels [ 0 ].push ( sum );

	}

	for ( int32_t level = 1; level < REFLECTIONS_CUBE_LEVELS; level++ ) {

		const stock::list < stock::vector3 >& finer = out.levels [ level - 1 ];

		side /= 2;

		for ( int32_t i = 0; i < side * side * 6; i++ ) {

			int32_t first = i / ( side * side ) * side * side * 4 + i / side % side * side * 4 + i % side * 2;

			out.levels [ level ].push ( ( finer [ first ] + finer [ first + 1 ] + finer [ first + side * 2 ] + finer [ first + side * 2 + 1 ] ) * 0.25f );

		}

	}

}

stock::vector3 graphics::reflections_cube_read ( const reflection_cube& from, int32_t level, stock::vector3 toward ) {

	stock::vector3 size = stock::abs ( toward );
	int32_t side = REFLECTIONS_CUBE_SIDE >> level;
	int32_t face = 0;
	float u = 0.0f;
	float v = -toward.y;
	float far = size.x;

	if ( size.x >= size.y && size.x >= size.z ) {

		face = toward.x > 0.0f ? 0 : 1;
		u = toward.x > 0.0f ? -toward.z : toward.z;

	} else if ( size.y >= size.z ) {

		face = toward.y > 0.0f ? 2 : 3;
		u = toward.x;
		v = toward.y > 0.0f ? toward.z : -toward.z;
		far = size.y;

	} else {

		face = toward.z > 0.0f ? 4 : 5;
		u = toward.z > 0.0f ? toward.x : -toward.x;
		far = size.z;

	}

	float most = static_cast < float > ( side - 1 );
	float x = stock::clamp ( ( u / far * 0.5f + 0.5f ) * static_cast < float > ( side ) - 0.5f, 0.0f, most );
	float y = stock::clamp ( ( v / far * 0.5f + 0.5f ) * static_cast < float > ( side ) - 0.5f, 0.0f, most );
	int32_t left = static_cast < int32_t > ( x );
	int32_t top = static_cast < int32_t > ( y );
	int32_t right = stock::min ( left + 1, side - 1 );
	int32_t below = stock::min ( top + 1, side - 1 );
	float part_x = x - static_cast < float > ( left );
	float part_y = y - static_cast < float > ( top );
	const stock::vector3* texels = from.levels [ level ].data ( ) + face * side * side;

	return ( texels [ top * side + left ] * ( 1.0f - part_x ) + texels [ top * side + right ] * part_x ) * ( 1.0f - part_y ) + ( texels [ below * side + left ] * ( 1.0f - part_x ) + texels [ below * side + right ] * part_x ) * part_y;

}

void graphics::reflections_level_make ( const reflection_cube& from, int32_t level, image::picture& out ) {

	reflection_ray rays [ REFLECTIONS_SAMPLES ];
	float rough = reflections_level_rough ( level );
	float square = rough * rough * rough * rough;
	float texel = 4.0f * stock::pi_float / static_cast < float > ( REFLECTIONS_CUBE_SIDE * REFLECTIONS_CUBE_SIDE * 6 );
	float total = 0.0f;
	int32_t count = 0;

	for ( int32_t i = 0; i < REFLECTIONS_SAMPLES; i++ ) {

		stock::vector3 half = reflections_half ( reflections_spread_point ( i, REFLECTIONS_SAMPLES ), rough );
		float light = 2.0f * half.z * half.z - 1.0f;

		if ( light <= 0.0f )
			continue;

		float bottom = half.z * half.z * ( square - 1.0f ) + 1.0f;
		float chance = square / ( stock::pi_float * bottom * bottom ) * 0.25f;
		float covered = 1.0f / ( chance * static_cast < float > ( REFLECTIONS_SAMPLES ) );
		reflection_ray& ray = rays [ count++ ];

		ray.toward = { half.x * half.z * 2.0f, half.y * half.z * 2.0f, light };
		ray.weight = light;
		ray.level = stock::clamp ( static_cast < int32_t > ( stock::floor ( stock::log2 ( covered / texel ) * 0.5f + 1.0f ) ), 0, REFLECTIONS_CUBE_LEVELS - 1 );
		total += light;

	}

	int32_t wide = REFLECTIONS_WIDE >> level;
	int32_t high = wide / 2;

	if ( !out.create ( wide, high, image::layout::RGBA32F ) )
		return;

	for ( int32_t y = 0; y < high; y++ ) {

		float down = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( high ) * stock::pi_float;
		float rise = stock::cos ( down );
		float flat = stock::sin ( down );

		for ( int32_t x = 0; x < wide; x++ ) {

			float around = ( ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( wide ) - 0.5f ) * 2.0f * stock::pi_float;
			stock::vector3 toward = { flat * stock::sin ( around ), rise, -flat * stock::cos ( around ) };
			stock::vector3 across = { -toward.z / flat, 0.0f, toward.x / flat };
			stock::vector3 up = stock::cross ( toward, across );
			stock::vector3 sum = { };

			for ( int32_t i = 0; i < count; i++ )
				sum = sum + reflections_cube_read ( from, rays [ i ].level, across * rays [ i ].toward.x + up * rays [ i ].toward.y + toward * rays [ i ].toward.z ) * rays [ i ].weight;

			const float color [ 4 ] = { sum.x / total, sum.y / total, sum.z / total, 1.0f };

			stock::bytes_copy ( out.row ( y ) + x * 16, color, 16 );

		}

	}

}