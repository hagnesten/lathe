#include "models/trees/coloring/coloring.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"

bool models::coloring_leaf ( const tree_recipe& by, image::picture& out ) {

	tree_sprig sprig;
	stock::list < float > inks;

	if ( !out.create ( TREE_PICTURE, TREE_PICTURE, image::layout::RGBA8 ) )
		return false;

	inks.resize ( TREE_PICTURE * TREE_PICTURE * 4 );

	for ( int32_t i = 0; i < TREE_PICTURE * TREE_PICTURE; i++ ) {

		for ( int32_t c = 0; c < 3; c++ )
			inks [ i * 4 + c ] = ( by.leaf_color [ c ] + by.leaf_mix [ c ] ) * 0.5f;

		inks [ i * 4 + 3 ] = 0.0f;

	}

	coloring_sprig ( by, sprig );

	for ( const tree_sprig_stem& stem : sprig.stems )
		coloring_stem_paint ( by, stem, inks );

	for ( const tree_sprig_leaf& leaf : sprig.leaves )
		coloring_leaf_paint ( by, leaf, inks );

	for ( int32_t y = 0; y < TREE_PICTURE; y++ )
		for ( int32_t x = 0; x < TREE_PICTURE * 4; x++ )
			out.row ( y ) [ x ] = coloring_byte ( inks [ y * TREE_PICTURE * 4 + x ] );

	return true;

}

void models::coloring_sprig ( const tree_recipe& by, tree_sprig& out ) {

	stock::random_state drawn = stock::random_seeded ( static_cast < uint64_t > ( by.leaf_sprig ), 7 );
	int32_t count = stock::max ( by.leaf_sprig, 1 );

	if ( count > 1 && by.leaf_length < TREE_SHOOTS_BELOW ) {

		coloring_shoots ( by, out );

		return;

	}

	if ( count > 1 ) {

		tree_sprig_stem stem;

		stem.y = TREE_PICTURE_EDGE;
		stem.length = 0.8f - TREE_PICTURE_EDGE;
		out.stems.push ( stem );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		tree_sprig_leaf leaf;
		bool last = i == count - 1;
		float place = count > 1 ? static_cast < float > ( i ) / static_cast < float > ( count - 1 ) : 0.0f;
		float angle = ( 62.0f - 34.0f * place + stock::random_between ( drawn, -7.0f, 7.0f ) ) * stock::pi_float / 180.0f;
		float size = stock::random_between ( drawn, 0.85f, 1.0f );
		float side = i % 2 == 0 ? 1.0f : -1.0f;

		leaf.mix = stock::random_unit ( drawn );
		leaf.bright = stock::random_between ( drawn, 0.82f, 1.12f );
		leaf.y = count > 1 ? 0.05f + 0.68f * place : TREE_PICTURE_EDGE;

		if ( last ) {

			leaf.length = 0.985f - leaf.y;
			out.leaves.push ( leaf );

			break;

		}

		leaf.along_x = stock::sin ( angle ) * side;
		leaf.along_y = stock::cos ( angle );
		leaf.length = stock::min ( stock::min ( by.leaf_length, ( by.leaf_width * 0.5f - TREE_PICTURE_EDGE * 2.0f ) / stock::sin ( angle ) ), ( 0.98f - leaf.y ) / stock::max ( leaf.along_y, 0.1f ) ) * size;
		out.leaves.push ( leaf );

	}

}

void models::coloring_shoots ( const tree_recipe& by, tree_sprig& out ) {

	stock::random_state drawn = stock::random_seeded ( static_cast < uint64_t > ( by.leaf_sprig ), 11 );
	tree_sprig_stem middle;
	float whole = 0.0f;

	middle.y = TREE_PICTURE_EDGE;
	middle.length = 1.0f - TREE_PICTURE_EDGE * 2.0f - by.leaf_length;
	out.stems.push ( middle );

	for ( int32_t i = 0; i < TREE_SHOOTS; i++ ) {

		tree_sprig_stem shoot;
		float place = static_cast < float > ( i ) / TREE_SHOOTS;
		float angle = ( 52.0f - 14.0f * place + stock::random_between ( drawn, -5.0f, 5.0f ) ) * stock::pi_float / 180.0f;

		shoot.y = middle.y + middle.length * ( 0.14f + 0.66f * place );
		shoot.along_x = stock::sin ( angle ) * ( i % 2 == 0 ? 1.0f : -1.0f );
		shoot.along_y = stock::cos ( angle );
		shoot.length = stock::min ( by.leaf_width * 0.5f / stock::sin ( angle ), ( 1.0f - shoot.y ) / shoot.along_y ) - by.leaf_length;
		shoot.wide = TREE_STEM_WIDE * 0.7f;

		if ( shoot.length > by.leaf_length * 0.3f )
			out.stems.push ( shoot );

	}

	for ( const tree_sprig_stem& stem : out.stems )
		whole += stem.length;

	int32_t beside = stock::max ( by.leaf_sprig - out.stems.count ( ), 0 );
	float walked = 0.0f;
	int32_t placed = 0;

	for ( const tree_sprig_stem& stem : out.stems ) {

		walked += stem.length;

		int32_t until = static_cast < int32_t > ( stock::round ( static_cast < float > ( beside ) * walked / whole ) );
		int32_t count = until - placed;

		for ( int32_t i = 0; i <= count; i++ ) {

			tree_sprig_leaf leaf;
			float at = i == count ? 1.0f : ( static_cast < float > ( i ) + 0.6f ) / ( static_cast < float > ( count ) + 0.4f );
			float turned = i == count ? 0.0f : ( 52.0f - 16.0f * at + stock::random_between ( drawn, -12.0f, 12.0f ) ) * ( ( i + placed ) % 2 == 0 ? 1.0f : -1.0f ) * stock::pi_float / 180.0f;

			leaf.x = stem.x + stem.along_x * stem.length * at;
			leaf.y = stem.y + stem.along_y * stem.length * at;
			leaf.along_x = stem.along_x * stock::cos ( turned ) + stem.along_y * stock::sin ( turned );
			leaf.along_y = stem.along_y * stock::cos ( turned ) - stem.along_x * stock::sin ( turned );
			leaf.mix = stock::random_unit ( drawn );
			leaf.bright = stock::random_between ( drawn, 0.78f, 1.12f );
			leaf.length = stock::min ( by.leaf_length * stock::random_between ( drawn, 0.78f, 1.0f ), coloring_room ( by, leaf ) );

			if ( leaf.length > 0.0f )
				out.leaves.push ( leaf );

		}

		placed = until;

	}

}

float models::coloring_room ( const tree_recipe& by, const tree_sprig_leaf& leaf ) {

	float room = 1.0f;
	float side = by.leaf_width * ( 0.5f - TREE_PICTURE_EDGE );

	if ( leaf.along_x != 0.0f )
		room = stock::min ( room, ( leaf.along_x > 0.0f ? side - leaf.x : side + leaf.x ) / stock::abs ( leaf.along_x ) );

	if ( leaf.along_y != 0.0f )
		room = stock::min ( room, ( leaf.along_y > 0.0f ? 1.0f - TREE_PICTURE_EDGE - leaf.y : leaf.y - TREE_PICTURE_EDGE ) / stock::abs ( leaf.along_y ) );

	return room;

}

void models::coloring_stem_paint ( const tree_recipe& by, const tree_sprig_stem& stem, stock::list < float >& inks ) {

	for ( int32_t y = 0; y < TREE_PICTURE; y++ ) {

		float py = 1.0f - ( static_cast < float > ( y ) + 0.5f ) / TREE_PICTURE - stem.y;

		for ( int32_t x = 0; x < TREE_PICTURE; x++ ) {

			float px = ( ( static_cast < float > ( x ) + 0.5f ) / TREE_PICTURE - 0.5f ) * by.leaf_width - stem.x;
			float along = px * stem.along_x + py * stem.along_y;
			float aside = stock::abs ( px * stem.along_y - py * stem.along_x );
			float cover = stock::clamp ( ( stem.wide - aside ) * TREE_PICTURE / by.leaf_width + 0.5f, 0.0f, 1.0f );
			float* ink = &inks [ ( y * TREE_PICTURE + x ) * 4 ];

			if ( cover <= ink [ 3 ] || along < 0.0f || along > stem.length )
				continue;

			for ( int32_t c = 0; c < 3; c++ )
				ink [ c ] = ( by.leaf_color [ c ] + by.bark_color [ c ] ) * 0.4f;

			ink [ 3 ] = cover;

		}

	}

}
void models::coloring_leaf_paint ( const tree_recipe& by, const tree_sprig_leaf& leaf, stock::list < float >& inks ) {

	const tree_leaf_shape shape = static_cast < tree_leaf_shape > ( by.leaf_shape );
	bool alone = by.leaf_sprig <= 1;
	float spread = 0.0f;

	for ( int32_t i = 0; i <= 64; i++ )
		spread = stock::max ( spread, coloring_leaf_wide ( shape, static_cast < float > ( i ) / 64.0f ) );

	if ( alone )
		spread = by.leaf_width * 0.5f - by.leaf_width * TREE_PICTURE_EDGE * 2.0f;
	else
		spread *= leaf.length;

	if ( leaf.length <= 0.0f || spread <= 0.0f )
		return;

	float tip_x = leaf.x + leaf.along_x * leaf.length;
	float tip_y = leaf.y + leaf.along_y * leaf.length;
	int32_t left = static_cast < int32_t > ( stock::floor ( ( ( stock::min ( leaf.x, tip_x ) - spread ) / by.leaf_width + 0.5f ) * TREE_PICTURE ) );
	int32_t right = static_cast < int32_t > ( stock::floor ( ( ( stock::max ( leaf.x, tip_x ) + spread ) / by.leaf_width + 0.5f ) * TREE_PICTURE ) ) + 1;
	int32_t top = static_cast < int32_t > ( stock::floor ( ( 1.0f - stock::max ( leaf.y, tip_y ) - spread ) * TREE_PICTURE ) );
	int32_t bottom = static_cast < int32_t > ( stock::floor ( ( 1.0f - stock::min ( leaf.y, tip_y ) + spread ) * TREE_PICTURE ) ) + 1;
	float most = 0.0f;

	for ( int32_t i = 0; i <= 64; i++ )
		most = stock::max ( most, coloring_leaf_wide ( shape, static_cast < float > ( i ) / 64.0f ) );

	for ( int32_t y = stock::max ( top, 1 ); y < stock::min ( bottom, TREE_PICTURE - 1 ); y++ ) {

		for ( int32_t x = stock::max ( left, 1 ); x < stock::min ( right, TREE_PICTURE - 1 ); x++ ) {

			float along = 0.0f;
			float across = 0.0f;
			float cover = 0.0f;
			float wide = 0.0f;

			for ( int32_t s = 0; s < 4; s++ ) {

				float px = ( ( static_cast < float > ( x ) + 0.25f + 0.5f * static_cast < float > ( s & 1 ) ) / TREE_PICTURE - 0.5f ) * by.leaf_width - leaf.x;
				float py = 1.0f - ( static_cast < float > ( y ) + 0.25f + 0.5f * static_cast < float > ( s >> 1 ) ) / TREE_PICTURE - leaf.y;
				float t = ( px * leaf.along_x + py * leaf.along_y ) / leaf.length;
				float u = px * leaf.along_y - py * leaf.along_x;

				if ( t <= 0.0f || t >= 1.0f )
					continue;

				float reach = coloring_leaf_wide ( shape, t ) * ( alone ? spread / most : leaf.length );

				if ( stock::abs ( u ) >= reach )
					continue;

				cover += 0.25f;
				along += t * 0.25f;
				across += u * 0.25f;
				wide += reach * 0.25f;

			}

			if ( cover <= 0.0f )
				continue;

			float* ink = &inks [ ( y * TREE_PICTURE + x ) * 4 ];
			float edge = stock::abs ( across ) / stock::max ( wide, 0.0001f );
			float rib = stock::max ( 1.0f - edge * 9.0f, 0.0f );
			float veins = stock::abs ( stock::sin ( ( along / cover * 9.0f - edge * 1.6f ) * stock::pi_float ) );
			float shade = leaf.bright * ( 0.86f + 0.14f * along / cover - 0.1f * edge * edge + 0.05f * veins + 0.16f * rib );

			for ( int32_t c = 0; c < 3; c++ ) {

				float color = ( by.leaf_color [ c ] + ( by.leaf_mix [ c ] - by.leaf_color [ c ] ) * leaf.mix ) * shade;

				ink [ c ] = ink [ 3 ] > 0.0f ? ink [ c ] + ( color - ink [ c ] ) * cover : color;

			}

			ink [ 3 ] = stock::max ( ink [ 3 ], cover );

		}

	}

}

float models::coloring_leaf_wide ( tree_leaf_shape shape, float along ) {

	float arc = stock::max ( stock::sin ( stock::pi_float * stock::clamp ( along, 0.0f, 1.0f ) ), 0.0f );

	switch ( shape ) {

		case tree_leaf_shape::OVAL:
			return 0.25f * stock::pow ( arc, 0.8f );

		case tree_leaf_shape::ROUND:
			return 0.44f * stock::sqrt ( arc );

		case tree_leaf_shape::LOBED:
			return 0.38f * stock::sqrt ( stock::sin ( stock::pi_float * stock::pow ( stock::clamp ( along, 0.0f, 1.0f ), 1.5f ) ) ) * ( 0.8f - 0.2f * stock::cos ( along * 7.4f * stock::pi_float ) );

		case tree_leaf_shape::POINTED:
			return along < 0.28f ? 0.36f * stock::sqrt ( along / 0.28f ) : 0.36f * stock::pow ( ( 1.0f - along ) / 0.72f, 1.15f );

		case tree_leaf_shape::NEEDLE:
			return along < 0.85f ? 0.026f : 0.026f * ( 1.0f - along ) / 0.15f;

		case tree_leaf_shape::BLADE:
			return along < 0.2f ? 0.075f * stock::sqrt ( along / 0.2f ) : 0.075f * ( 1.0f - along ) / 0.8f;

	}

	return 0.0f;

}

bool models::coloring_bark ( const tree_recipe& by, image::picture& color, image::picture& bumps ) {

	stock::list < float > high;
	stock::list < float > dark;

	if ( !color.create ( TREE_PICTURE, TREE_PICTURE, image::layout::RGBA8 ) || !bumps.create ( TREE_PICTURE, TREE_PICTURE, image::layout::RGBA8 ) )
		return false;

	bumps.srgb = false;
	high.resize ( TREE_PICTURE * TREE_PICTURE );
	dark.resize ( TREE_PICTURE * TREE_PICTURE );

	for ( int32_t y = 0; y < TREE_PICTURE; y++ )
		for ( int32_t x = 0; x < TREE_PICTURE; x++ )
			high [ y * TREE_PICTURE + x ] = coloring_bark_high ( by, ( static_cast < float > ( x ) + 0.5f ) / TREE_PICTURE, ( static_cast < float > ( y ) + 0.5f ) / TREE_PICTURE, dark [ y * TREE_PICTURE + x ] );

	for ( int32_t y = 0; y < TREE_PICTURE; y++ ) {

		for ( int32_t x = 0; x < TREE_PICTURE; x++ ) {

			const int32_t last = TREE_PICTURE - 1;
			uint8_t* ink = color.row ( y ) + x * 4;
			uint8_t* bump = bumps.row ( y ) + x * 4;
			float shade = 1.0f - by.bark_deep * dark [ y * TREE_PICTURE + x ];
			float across = ( high [ y * TREE_PICTURE + ( x + 1 & last ) ] - high [ y * TREE_PICTURE + ( x - 1 & last ) ] ) * by.bark_deep * TREE_BUMP_DEEP;
			float up = ( high [ ( y - 1 & last ) * TREE_PICTURE + x ] - high [ ( y + 1 & last ) * TREE_PICTURE + x ] ) * by.bark_deep * TREE_BUMP_DEEP;
			float length = stock::sqrt ( across * across + up * up + 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				ink [ c ] = coloring_byte ( by.bark_color [ c ] * shade );

			ink [ 3 ] = 255;
			bump [ 0 ] = coloring_byte ( 0.5f - 0.5f * across / length );
			bump [ 1 ] = coloring_byte ( 0.5f - 0.5f * up / length );
			bump [ 2 ] = coloring_byte ( 0.5f + 0.5f / length );
			bump [ 3 ] = 255;

		}

	}

	return true;

}

float models::coloring_bark_high ( const tree_recipe& by, float x, float y, float& dark ) {

	float grain = coloring_clouds ( x, y, 16, 8, 11u );
	float high = 0.0f;

	switch ( static_cast < tree_bark > ( by.bark ) ) {

		case tree_bark::RIDGED: {

			float bent = x + ( coloring_clouds ( x, y, 4, 3, 23u ) - 0.5f ) * 0.22f;
			float ridge = stock::abs ( 2.0f * coloring_noise ( bent, y, 12, 3, 5u ) - 1.0f );

			high = stock::min ( ridge * 1.9f, 1.0f ) * 0.8f + grain * 0.2f;
			dark = ( 1.0f - high ) * 0.85f;

			return high;

		}

		case tree_bark::PLATED: {

			float bent = ( coloring_clouds ( x, y, 6, 6, 31u ) - 0.5f ) * 0.06f;
			float gap = coloring_plates ( x + bent, y + bent, 6, 4, 3u );

			high = stock::min ( gap * 4.0f, 1.0f ) * 0.75f + grain * 0.25f;
			dark = ( 1.0f - high ) * 0.9f;

			return high;

		}

		case tree_bark::BANDED: {

			float dash = coloring_noise ( x, y, 4, 40, 17u ) * coloring_noise ( x, y, 7, 26, 19u );
			float mark = stock::clamp ( ( dash - 0.42f ) * 9.0f, 0.0f, 1.0f );
			float patch = stock::clamp ( ( coloring_clouds ( x, y, 3, 3, 41u ) - 0.66f ) * 8.0f, 0.0f, 1.0f );

			mark = stock::max ( mark, patch * stock::clamp ( grain * 1.6f, 0.0f, 1.0f ) );
			dark = stock::min ( mark * 1.75f + ( 1.0f - grain ) * 0.12f, 1.9f );

			return 0.6f + grain * 0.15f - mark * 0.4f;

		}

		case tree_bark::RINGED: {

			float bent = y + ( coloring_clouds ( x, y, 4, 4, 13u ) - 0.5f ) * 0.05f;
			float turn = bent * 9.0f;
			float saw = turn - stock::floor ( turn );

			high = saw * 0.7f + coloring_clouds ( x, y, 32, 6, 29u ) * 0.3f;
			dark = stock::max ( 0.85f - saw * 2.2f, 0.0f ) + ( 1.0f - grain ) * 0.3f;

			return high;

		}

		case tree_bark::SMOOTH:
			break;

	}

	high = coloring_clouds ( x, y, 6, 4, 37u ) * 0.5f + grain * 0.2f;
	dark = ( 0.7f - high ) * 0.6f;

	return high;

}

float models::coloring_noise ( float x, float y, int32_t across, int32_t up, uint32_t seed ) {

	float fx = x * static_cast < float > ( across );
	float fy = y * static_cast < float > ( up );
	int32_t ix = static_cast < int32_t > ( stock::floor ( fx ) );
	int32_t iy = static_cast < int32_t > ( stock::floor ( fy ) );
	float tx = fx - static_cast < float > ( ix );
	float ty = fy - static_cast < float > ( iy );
	int32_t x0 = ( ix % across + across ) % across;
	int32_t y0 = ( iy % up + up ) % up;
	int32_t x1 = ( x0 + 1 ) % across;
	int32_t y1 = ( y0 + 1 ) % up;

	tx = tx * tx * ( 3.0f - 2.0f * tx );
	ty = ty * ty * ( 3.0f - 2.0f * ty );

	float low = coloring_drawn ( x0, y0, seed ) * ( 1.0f - tx ) + coloring_drawn ( x1, y0, seed ) * tx;
	float high = coloring_drawn ( x0, y1, seed ) * ( 1.0f - tx ) + coloring_drawn ( x1, y1, seed ) * tx;

	return low + ( high - low ) * ty;

}

float models::coloring_clouds ( float x, float y, int32_t across, int32_t up, uint32_t seed ) {

	return coloring_noise ( x, y, across, up, seed ) * 0.55f + coloring_noise ( x, y, across * 2, up * 2, seed + 1u ) * 0.3f + coloring_noise ( x, y, across * 4, up * 4, seed + 2u ) * 0.15f;

}

float models::coloring_plates ( float x, float y, int32_t across, int32_t up, uint32_t seed ) {

	float fx = x * static_cast < float > ( across );
	float fy = y * static_cast < float > ( up );
	int32_t ix = static_cast < int32_t > ( stock::floor ( fx ) );
	int32_t iy = static_cast < int32_t > ( stock::floor ( fy ) );
	float nearest = 8.0f;
	float second = 8.0f;

	for ( int32_t j = iy - 1; j <= iy + 1; j++ ) {

		for ( int32_t i = ix - 1; i <= ix + 1; i++ ) {

			int32_t cx = ( i % across + across ) % across;
			int32_t cy = ( j % up + up ) % up;
			float dx = static_cast < float > ( i ) + 0.15f + 0.7f * coloring_drawn ( cx, cy, seed ) - fx;
			float dy = static_cast < float > ( j ) + 0.15f + 0.7f * coloring_drawn ( cx, cy, seed + 1u ) - fy;
			float apart = stock::sqrt ( dx * dx + dy * dy );

			second = stock::min ( second, stock::max ( apart, nearest ) );
			nearest = stock::min ( nearest, apart );

		}

	}

	return second - nearest;

}

uint32_t models::coloring_hash ( int32_t x, int32_t y, uint32_t seed ) {

	uint32_t value = seed * 374761393u + static_cast < uint32_t > ( x ) * 668265263u + static_cast < uint32_t > ( y ) * 2246822519u;

	value = ( value ^ value >> 13 ) * 1274126177u;
	value = ( value ^ value >> 16 ) * 2654435761u;

	return value ^ value >> 15;

}

float models::coloring_drawn ( int32_t x, int32_t y, uint32_t seed ) {

	return static_cast < float > ( coloring_hash ( x, y, seed ) >> 8 ) / 16777215.0f;

}

uint8_t models::coloring_byte ( float value ) {

	return static_cast < uint8_t > ( stock::round ( stock::clamp ( value, 0.0f, 1.0f ) * 255.0f ) );

}