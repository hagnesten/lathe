#include "play/sculpting/sculpting.h"
#include "image/decoding/decoding.h"
#include "image/png/png.h"
#include "stock/math/scalar/scalar.h"

bool play::sculpting_ground_read ( const uint8_t* bytes, int64_t size, sculpt_ground& out, stock::text& why ) {

	image::picture read;

	out = sculpt_ground ( );

	if ( !image::decoding_read ( bytes, size, nullptr, read, why ) )
		return false;

	if ( read.width < 2 || read.height < 2 || read.width > FIELDS_CELLS_MOST + 1 || read.height > FIELDS_CELLS_MOST + 1 ) {

		why = "a picture of heights is 2 to 16385 pixels each way";

		return false;

	}

	out.width = read.width;
	out.height = read.height;
	out.srgb = read.srgb;
	out.heights.reserve ( read.width * read.height );
	out.clear.reserve ( read.width * read.height );

	for ( int32_t y = 0; y < read.height; y++ ) {

		for ( int32_t x = 0; x < read.width; x++ ) {

			float seen [ 4 ];

			read.read ( x, y, seen );
			out.heights.push ( stock::is_finite ( seen [ 0 ] ) ? stock::saturate ( seen [ 0 ] ) : 0.0f );
			out.clear.push ( seen [ 3 ] < 0.5f ? 1 : 0 );

		}

	}

	return true;

}

bool play::sculpting_ground_write ( const sculpt_ground& from, stock::text& out ) {

	image::picture made;
	stock::list < uint8_t > bytes;
	bool holed = false;

	for ( uint8_t one : from.clear )
		holed = holed || one != 0;

	if ( !made.create ( from.width, from.height, holed ? image::layout::GRAY_ALPHA16 : image::layout::GRAY16 ) )
		return false;

	made.srgb = from.srgb;

	for ( int32_t i = 0; i < from.heights.count ( ); i++ ) {

		const float shown [ 4 ] = { from.heights [ i ], from.heights [ i ], from.heights [ i ], from.clear [ i ] ? 0.0f : 1.0f };

		made.write ( i % from.width, i / from.width, shown );

	}

	if ( !image::png_write ( made, bytes ) )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

bool play::sculpting_paint_read ( const uint8_t* bytes, int64_t size, sculpt_paint& out, stock::text& why ) {

	image::picture read;

	out = sculpt_paint ( );

	if ( !image::decoding_read ( bytes, size, nullptr, read, why ) )
		return false;

	out.width = read.width;
	out.height = read.height;
	out.srgb = read.srgb;
	out.shares.reserve ( read.width * read.height * SCULPTING_LAYERS );

	for ( int32_t y = 0; y < read.height; y++ ) {

		for ( int32_t x = 0; x < read.width; x++ ) {

			float seen [ 4 ];

			read.read ( x, y, seen );
			out.shares.add ( seen, SCULPTING_LAYERS );

		}

	}

	return true;

}

bool play::sculpting_paint_write ( const sculpt_paint& from, stock::text& out ) {

	image::picture made;
	stock::list < uint8_t > bytes;

	if ( !made.create ( from.width, from.height, image::layout::RGB8 ) )
		return false;

	made.srgb = from.srgb;

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {

		const float* at = from.shares.data ( ) + i * SCULPTING_LAYERS;
		const float shown [ 4 ] = { at [ 0 ], at [ 1 ], at [ 2 ], 1.0f };

		made.write ( i % from.width, i / from.width, shown );

	}

	if ( !image::png_write ( made, bytes ) )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

play::sculpt_reach play::sculpting_reach ( const sculpt_touch& touch, int32_t width, int32_t height ) {

	sculpt_reach out;
	float across = static_cast < float > ( width - 1 ) / stock::max ( touch.size.x, 1.0e-6f );
	float down = static_cast < float > ( height - 1 ) / stock::max ( touch.size.z, 1.0e-6f );
	float x = ( touch.x + touch.size.x * 0.5f ) * across;
	float z = ( touch.z + touch.size.z * 0.5f ) * down;
	float most_x = static_cast < float > ( width );
	float most_z = static_cast < float > ( height );

	out.left = static_cast < int32_t > ( stock::ceil ( stock::clamp ( x - touch.radius * across, 0.0f, most_x ) ) );
	out.right = static_cast < int32_t > ( stock::floor ( stock::clamp ( x + touch.radius * across, -1.0f, most_x - 1.0f ) ) );
	out.top = static_cast < int32_t > ( stock::ceil ( stock::clamp ( z - touch.radius * down, 0.0f, most_z ) ) );
	out.bottom = static_cast < int32_t > ( stock::floor ( stock::clamp ( z + touch.radius * down, -1.0f, most_z - 1.0f ) ) );

	return out;

}

float play::sculpting_fall ( const sculpt_touch& touch, int32_t x, int32_t z, int32_t width, int32_t height, bool& inside ) {

	float across = static_cast < float > ( x ) / static_cast < float > ( width - 1 ) * touch.size.x - touch.size.x * 0.5f - touch.x;
	float down = static_cast < float > ( z ) / static_cast < float > ( height - 1 ) * touch.size.z - touch.size.z * 0.5f - touch.z;
	float left = 1.0f - stock::sqrt ( across * across + down * down ) / stock::max ( touch.radius, 1.0e-6f );

	inside = left >= 0.0f;

	return inside ? left * left * ( 3.0f - 2.0f * left ) : 0.0f;

}

int32_t play::sculpting_dab ( sculpt_ground& into, const sculpt_touch& touch ) {

	sculpt_reach reach = sculpting_reach ( touch, into.width, into.height );
	stock::list < float > before;
	int32_t changed = 0;
	int32_t left = stock::max ( reach.left - 1, 0 );
	int32_t top = stock::max ( reach.top - 1, 0 );
	int32_t wide = stock::min ( reach.right + 1, into.width - 1 ) - left + 1;
	int32_t high = stock::min ( reach.bottom + 1, into.height - 1 ) - top + 1;
	float lift = touch.share * touch.radius / stock::max ( touch.size.y, 1.0e-6f );

	if ( reach.right < reach.left || reach.bottom < reach.top )
		return 0;

	for ( int32_t z = 0; touch.mode == sculpt_mode::SMOOTH && z < high; z++ )
		before.add ( into.heights.data ( ) + ( top + z ) * into.width + left, wide );

	auto even = [ & ] ( int32_t x, int32_t z ) {

		float sum = 0.0f;
		int32_t count = 0;

		for ( int32_t j = stock::max ( z - top - 1, 0 ); j <= stock::min ( z - top + 1, high - 1 ); j++ ) {

			for ( int32_t i = stock::max ( x - left - 1, 0 ); i <= stock::min ( x - left + 1, wide - 1 ); i++ ) {

				sum += before [ j * wide + i ];
				count++;

			}

		}

		return sum / static_cast < float > ( count );

	};

	for ( int32_t z = reach.top; z <= reach.bottom; z++ ) {

		for ( int32_t x = reach.left; x <= reach.right; x++ ) {

			bool inside = false;
			float fall = sculpting_fall ( touch, x, z, into.width, into.height, inside );
			float& height = into.heights [ z * into.width + x ];
			uint8_t& clear = into.clear [ z * into.width + x ];
			float was = height;
			uint8_t open = clear;

			if ( !inside )
				continue;

			if ( touch.mode == sculpt_mode::RAISE )
				height += lift * fall;
			else if ( touch.mode == sculpt_mode::LOWER )
				height -= lift * fall;
			else if ( touch.mode == sculpt_mode::SMOOTH )
				height = stock::lerp ( height, even ( x, z ), stock::saturate ( touch.share * fall ) );
			else if ( touch.mode == sculpt_mode::FLATTEN )
				height = stock::lerp ( height, touch.level, stock::saturate ( touch.share * fall ) );
			else if ( touch.mode == sculpt_mode::CUT )
				clear = 1;
			else if ( touch.mode == sculpt_mode::FILL )
				clear = 0;

			height = stock::saturate ( height );
			changed += height != was || clear != open ? 1 : 0;

		}

	}

	return changed;

}

int32_t play::sculpting_brush ( sculpt_paint& into, const sculpt_touch& touch ) {

	sculpt_reach reach = sculpting_reach ( touch, into.width, into.height );
	int32_t changed = 0;

	for ( int32_t z = reach.top; z <= reach.bottom; z++ ) {

		for ( int32_t x = reach.left; x <= reach.right; x++ ) {

			bool inside = false;
			float share = stock::saturate ( touch.share * sculpting_fall ( touch, x, z, into.width, into.height, inside ) );
			float* at = into.shares.data ( ) + ( z * into.width + x ) * SCULPTING_LAYERS;

			for ( int32_t layer = touch.layer; share > 0.0f && layer <= SCULPTING_LAYERS; layer++ )
				if ( layer > 0 )
					at [ layer - 1 ] = stock::lerp ( at [ layer - 1 ], layer == touch.layer ? 1.0f : 0.0f, share );

			changed += share > 0.0f ? 1 : 0;

		}

	}

	return changed;

}

play::forming_relief play::sculpting_relief ( const sculpt_ground& from ) {

	forming_relief made;

	made.columns = from.width - 1;
	made.rows = from.height - 1;
	made.heights = from.heights;
	forming_relief_seal ( made, from.clear );

	return made;

}

float play::sculpting_height ( const forming_relief& of, stock::vector3 size, float x, float z ) {

	float across = stock::clamp ( ( x / size.x + 0.5f ) * static_cast < float > ( of.columns ), 0.0f, static_cast < float > ( of.columns ) );
	float down = stock::clamp ( ( z / size.z + 0.5f ) * static_cast < float > ( of.rows ), 0.0f, static_cast < float > ( of.rows ) );
	int32_t left = stock::min ( static_cast < int32_t > ( across ), of.columns - 1 );
	int32_t top = stock::min ( static_cast < int32_t > ( down ), of.rows - 1 );
	const float* near = of.heights.data ( ) + top * ( of.columns + 1 ) + left;
	const float* far = near + of.columns + 1;
	float u = across - static_cast < float > ( left );
	float v = down - static_cast < float > ( top );

	return ( v > u ? near [ 0 ] + v * ( far [ 0 ] - near [ 0 ] ) + u * ( far [ 1 ] - far [ 0 ] ) : near [ 0 ] + u * ( near [ 1 ] - near [ 0 ] ) + v * ( far [ 1 ] - near [ 1 ] ) ) * size.y;

}

bool play::sculpting_ray ( const forming_relief& of, stock::vector3 size, stock::vector3 from, stock::vector3 way, float& distance ) {

	const float start [ 3 ] = { from.x, from.y, from.z };
	const float along [ 3 ] = { way.x, way.y, way.z };
	const float low [ 3 ] = { size.x * -0.5f, 0.0f, size.z * -0.5f };
	const float high [ 3 ] = { size.x * 0.5f, size.y, size.z * 0.5f };
	float enter = 0.0f;
	float leave = 1.0e9f;

	if ( !of.problem.empty ( ) || of.columns < 1 || of.rows < 1 || size.x <= 0.0f || size.y <= 0.0f || size.z <= 0.0f )
		return false;

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		if ( stock::abs ( along [ axis ] ) < 1.0e-8f ) {

			if ( start [ axis ] < low [ axis ] || start [ axis ] > high [ axis ] )
				return false;

			continue;

		}

		float one = ( low [ axis ] - start [ axis ] ) / along [ axis ];
		float two = ( high [ axis ] - start [ axis ] ) / along [ axis ];

		enter = stock::max ( enter, stock::min ( one, two ) );
		leave = stock::min ( leave, stock::max ( one, two ) );

	}

	if ( leave < enter )
		return false;

	auto above = [ & ] ( float at ) {

		stock::vector3 point = from + way * at;

		return point.y - sculpting_height ( of, size, point.x, point.z );

	};

	float cells = stock::max ( stock::abs ( way.x ) * static_cast < float > ( of.columns ) / size.x, stock::abs ( way.z ) * static_cast < float > ( of.rows ) / size.z ) * ( leave - enter );
	int32_t steps = static_cast < int32_t > ( stock::clamp ( cells * 2.0f, 1.0f, 65536.0f ) ) + 1;
	float slack = size.y * 1.0e-4f;
	float last = enter;

	if ( above ( enter ) < -slack )
		return false;

	for ( int32_t i = 1; i <= steps; i++ ) {

		float at = stock::lerp ( enter, leave, static_cast < float > ( i ) / static_cast < float > ( steps ) );

		if ( above ( at ) > slack ) {

			last = at;

			continue;

		}

		for ( int32_t half = 0; half < SCULPTING_HALVES; half++ ) {

			float middle = ( last + at ) * 0.5f;

			if ( above ( middle ) > 0.0f )
				last = middle;
			else
				at = middle;

		}

		distance = at;

		return true;

	}

	return false;

}

float play::sculpting_grain ( int32_t x, int32_t z, uint32_t seed ) {

	uint32_t mixed = static_cast < uint32_t > ( x ) * 0x9E3779B1u ^ static_cast < uint32_t > ( z ) * 0x85EBCA77u ^ seed * 0xC2B2AE3Du;

	mixed = ( mixed ^ mixed >> 15 ) * 0x2C1B3C6Du;
	mixed = ( mixed ^ mixed >> 12 ) * 0x297A2D39u;
	mixed ^= mixed >> 15;

	return static_cast < float > ( mixed >> 8 ) / 16777215.0f;

}

float play::sculpting_noise ( float x, float z, uint32_t seed ) {

	int32_t left = static_cast < int32_t > ( stock::floor ( x ) );
	int32_t top = static_cast < int32_t > ( stock::floor ( z ) );
	float u = x - static_cast < float > ( left );
	float v = z - static_cast < float > ( top );

	u = u * u * u * ( u * ( u * 6.0f - 15.0f ) + 10.0f );
	v = v * v * v * ( v * ( v * 6.0f - 15.0f ) + 10.0f );

	return stock::lerp ( stock::lerp ( sculpting_grain ( left, top, seed ), sculpting_grain ( left + 1, top, seed ), u ), stock::lerp ( sculpting_grain ( left, top + 1, seed ), sculpting_grain ( left + 1, top + 1, seed ), u ), v );

}

void play::sculpting_hills ( sculpt_ground& into, stock::vector3 size, float level, float amount, float apart, uint32_t seed ) {

	for ( int32_t i = 0; i < into.heights.count ( ); i++ ) {

		float x = static_cast < float > ( i % into.width ) / static_cast < float > ( into.width - 1 ) * size.x / apart;
		float z = static_cast < float > ( i / into.width ) / static_cast < float > ( into.height - 1 ) * size.z / apart;
		float sum = 0.0f;
		float whole = 0.0f;
		float part = 1.0f;

		for ( int32_t octave = 0; octave < SCULPTING_OCTAVES; octave++ ) {

			sum += ( sculpting_noise ( x, z, seed + static_cast < uint32_t > ( octave ) ) - 0.5f ) * part;
			whole += part;
			part *= 0.45f;
			x *= 2.0f;
			z *= 2.0f;

		}

		into.heights [ i ] = stock::saturate ( level + sum / whole * 2.0f * amount );

	}

}