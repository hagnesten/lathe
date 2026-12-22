#include "films/vp9/smoothing/smoothing.h"
#include "films/vp9/tables/tables.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void films::vp9_smooth_levels ( vp9_decoder& of ) {

	const vp9_head& head = of.head;
	const vp9_kept& kept = of.kept;
	int32_t scale = 1 << ( head.smooth >> 5 );

	for ( int32_t s = 0; s < VP9_SEGMENTS; s++ ) {

		int32_t level = head.smooth;

		if ( vp9_feature ( of, s, VP9_FEATURE_SMOOTH ) )
			level = stock::clamp ( kept.values [ s ] [ VP9_FEATURE_SMOOTH ] + ( kept.absolute ? 0 : level ), 0, VP9_SMOOTH_MOST );

		for ( int32_t ref = 0; ref < 4; ref++ )
			for ( int32_t mode = 0; mode < 2; mode++ ) {

				int32_t add = head.shifted ? ( kept.ref_shifts [ ref ] + ( ref > 0 ? kept.mode_shifts [ mode ] : 0 ) ) * scale : 0;

				of.smooths [ s ] [ ref ] [ mode ] = static_cast < uint8_t > ( stock::clamp ( level + add, 0, VP9_SMOOTH_MOST ) );

			}

	}

}

bool films::vp9_smooth_flat ( const uint16_t* at, int64_t across, int32_t first, int32_t last, int32_t limit ) {

	for ( int32_t i = first; i <= last; i++ )
		if ( stock::abs ( at [ i * across ] - at [ 0 ] ) > limit || stock::abs ( at [ ( -1 - i ) * across ] - at [ -across ] ) > limit )
			return false;

	return true;

}

void films::vp9_smooth_narrow ( uint16_t* at, int64_t across, bool rough, int32_t depth ) {

	const int32_t low = -( 1 << ( depth - 1 ) );
	const int32_t high = ( 1 << ( depth - 1 ) ) - 1;
	int32_t p1 = at [ -2 * across ] + low;
	int32_t p0 = at [ -across ] + low;
	int32_t q0 = at [ 0 ] + low;
	int32_t q1 = at [ across ] + low;
	int32_t change = stock::clamp ( ( rough ? stock::clamp ( p1 - q1, low, high ) : 0 ) + 3 * ( q0 - p0 ), low, high );
	int32_t one = stock::min ( change + 4, high ) >> 3;
	int32_t two = stock::min ( change + 3, high ) >> 3;

	at [ 0 ] = static_cast < uint16_t > ( stock::clamp ( q0 - one, low, high ) - low );
	at [ -across ] = static_cast < uint16_t > ( stock::clamp ( p0 + two, low, high ) - low );

	if ( rough )
		return;

	int32_t half = ( one + 1 ) >> 1;

	at [ across ] = static_cast < uint16_t > ( stock::clamp ( q1 - half, low, high ) - low );
	at [ -2 * across ] = static_cast < uint16_t > ( stock::clamp ( p1 + half, low, high ) - low );

}

void films::vp9_smooth_wide ( uint16_t* at, int64_t across, int32_t log ) {

	int32_t reach = 1 << ( log - 1 );
	int32_t taps = reach - 1;
	int32_t values [ 16 ];
	int32_t sum = 0;

	for ( int32_t i = 0; i < reach * 2; i++ )
		values [ i ] = at [ ( i - reach ) * across ];

	for ( int32_t j = -taps; j <= taps; j++ )
		sum += values [ stock::max ( 1 + j, 0 ) ];

	for ( int32_t i = 1; i < reach * 2 - 1; i++ ) {

		at [ ( i - reach ) * across ] = static_cast < uint16_t > ( ( sum + values [ i ] + ( 1 << ( log - 1 ) ) ) >> log );
		sum += values [ stock::min ( i + 1 + taps, reach * 2 - 1 ) ] - values [ stock::max ( i - taps, 0 ) ];

	}

}

void films::vp9_smooth_edge ( const vp9_smooth& by ) {

	const int32_t up = by.depth - 8;
	int32_t shift = by.sharp > 4 ? 2 : by.sharp > 0 ? 1 : 0;
	int32_t near = by.sharp > 0 ? stock::clamp ( by.level >> shift, 1, 9 - by.sharp ) : stock::max ( 1, by.level >> shift );
	const int32_t limit = near << up;
	const int32_t edge = ( 2 * ( by.level + 2 ) + near ) << up;
	const int32_t rough = ( by.level >> 4 ) << up;
	const int64_t across = by.across;

	for ( int32_t i = 0; i < by.count; i++ ) {

		uint16_t* at = by.at + i * by.along;
		int32_t p3 = at [ -4 * across ];
		int32_t p2 = at [ -3 * across ];
		int32_t p1 = at [ -2 * across ];
		int32_t p0 = at [ -across ];
		int32_t q0 = at [ 0 ];
		int32_t q1 = at [ across ];
		int32_t q2 = at [ 2 * across ];
		int32_t q3 = at [ 3 * across ];

		if ( stock::abs ( p0 - q0 ) * 2 + stock::abs ( p1 - q1 ) / 2 > edge )
			continue;

		if ( stock::abs ( p3 - p2 ) > limit || stock::abs ( p2 - p1 ) > limit || stock::abs ( p1 - p0 ) > limit || stock::abs ( q1 - q0 ) > limit || stock::abs ( q2 - q1 ) > limit || stock::abs ( q3 - q2 ) > limit )
			continue;

		if ( by.reach == 0 || !vp9_smooth_flat ( at, across, 1, 3, 1 << up ) )
			vp9_smooth_narrow ( at, across, stock::abs ( p1 - p0 ) > rough || stock::abs ( q1 - q0 ) > rough, by.depth );
		else
			vp9_smooth_wide ( at, across, by.reach == 1 || !vp9_smooth_flat ( at, across, 4, 7, 1 << up ) ? 3 : 4 );

	}

}

void films::vp9_smooth_square ( vp9_decoder& of, int32_t plane, int32_t pass, int32_t row, int32_t col ) {

	vp9_picture& now = of.pictures [ of.now ];
	int32_t across = plane > 0 ? of.kept.across : 0;
	int32_t down = plane > 0 ? of.kept.down : 0;
	int64_t stride = now.strides [ plane ];
	uint16_t* pixels = now.planes [ plane ].data ( );
	int32_t half = pass == 0 ? across : down;
	vp9_smooth by;

	by.across = pass == 0 ? 1 : stride;
	by.along = pass == 0 ? stride : 1;
	by.sharp = of.head.sharp;
	by.depth = of.kept.depth;

	for ( int32_t r = row; r < stock::min ( row + 8, of.rows ); r += 1 << down )
		for ( int32_t c = col; c < stock::min ( col + 8, of.cols ); c += 1 << across ) {

			const vp9_block& block = of.blocks.data ( ) [ of.grid.data ( ) [ r * of.cols + c ] ];
			bool moved = block.mode == VP9_MODE_NEAREST || block.mode == VP9_MODE_NEAR || block.mode == VP9_MODE_NEW;

			by.level = of.smooths [ block.segment ] [ stock::max < int32_t > ( block.refs [ 0 ], 0 ) ] [ moved ? 1 : 0 ];

			if ( by.level == 0 )
				continue;

			int32_t tx = block.tx;

			if ( plane > 0 )
				tx = block.size < VP9_BLOCK_8X8 ? 0 : stock::min < int32_t > ( tx, vp9_tx_most [ vp9_plane_size [ block.size ] [ across ] [ down ] ] );

			int32_t size = half ? stock::max < int32_t > ( block.size, VP9_BLOCK_16X16 ) : block.size;
			int32_t place = pass == 0 ? c : r;
			int32_t span = pass == 0 ? vp9_wide_8 [ size ] : vp9_high_8 [ size ];
			bool inside = block.refs [ 0 ] <= 0 || !block.skip;
			int32_t side = pass == 0 ? r : c;
			int32_t side_half = pass == 0 ? down : across;
			int32_t side_end = pass == 0 ? of.rows : of.cols;
			int32_t place_end = pass == 0 ? of.cols : of.rows;

			by.count = side_half && side + 1 >= side_end ? 4 : 8;

			for ( int32_t step = 0; step < 2; step++ ) {

				int32_t edge = ( ( place & 7 ) >> half ) * 2 + step;
				int32_t luma = place * 8 + step * ( 4 << half );
				bool of_block = luma % ( span * 8 ) == 0;
				bool of_tx = edge % ( 1 << tx ) == 0;

				if ( luma == 0 || luma >= place_end * 8 )
					continue;

				if ( pass == 1 && across && ( of.cols & 1 ) && ( edge & 1 ) && c + 1 >= of.cols )
					of_tx = false;

				if ( !of_block && !( of_tx && inside ) )
					continue;

				int32_t reach = tx == 0 && edge % 8 == 0 ? 1 : stock::min ( tx, 2 );

				if ( half && reach == 2 && ( luma >> 3 ) == place_end - 1 )
					reach = 1;

				int32_t x = ( c * 8 ) >> across;
				int32_t y = ( r * 8 ) >> down;

				by.reach = reach;
				by.at = pixels + ( y + ( pass == 1 ? step * 4 : 0 ) ) * stride + x + ( pass == 0 ? step * 4 : 0 );
				vp9_smooth_edge ( by );

			}

		}

}

void films::vp9_smooth_frame ( vp9_decoder& of, jobs::pool& on ) {

	int32_t across = ( of.cols + 7 ) >> 3;
	int32_t down = ( of.rows + 7 ) >> 3;

	vp9_smooth_levels ( of );

	for ( int32_t front = 0; front < across + 2 * ( down - 1 ); front++ ) {

		int32_t first = stock::max ( 0, ( front - across + 2 ) / 2 );
		int32_t last = stock::min ( down - 1, front / 2 );

		jobs::parallel_for ( on, last - first + 1, 1, [ & ] ( const jobs::piece& part ) {

			for ( int64_t i = part.begin; i < part.end; i++ ) {

				int32_t row = first + static_cast < int32_t > ( i );
				int32_t col = front - 2 * row;

				for ( int32_t plane = 0; plane < 3; plane++ )
					for ( int32_t pass = 0; pass < 2; pass++ )
						vp9_smooth_square ( of, plane, pass, row * 8, col * 8 );

			}

		} );

	}

}