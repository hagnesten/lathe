#include "films/av1/restoring/restoring.h"
#include "films/av1/tables/filters/filters.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

void films::av1_mend_frame ( const av1_decoder& of, const raw_picture& before, const raw_picture& clean, raw_picture& to, jobs::pool& on ) {

	int32_t stripes = ( of.head.height + AV1_MEND_LIFT + AV1_MEND_SIDE - 1 ) / AV1_MEND_SIDE;

	jobs::parallel_for ( on, stripes, 1, [ & ] ( const jobs::piece& part ) {

		av1_mend_work* work = stock::create < av1_mend_work > ( stock::memory_tag::DATA );

		for ( int64_t i = part.begin; i < part.end; i++ )
			for ( int32_t plane = 0; plane < ( of.sequence.gray ? 1 : 3 ); plane++ )
				av1_mend_stripe ( of, before, clean, to, plane, static_cast < int32_t > ( i ), *work );

		stock::destroy ( work );

	} );

}

void films::av1_mend_stripe ( const av1_decoder& of, const raw_picture& before, const raw_picture& clean, raw_picture& to, int32_t plane, int32_t stripe, av1_mend_work& work ) {

	const av1_head& head = of.head;
	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;
	int32_t wide = ( head.wide + across ) >> across;
	int32_t high = ( head.height + down ) >> down;
	int64_t stride = clean.strides [ plane ];
	uint16_t* out = to.planes [ plane ].data ( );
	av1_mend_place at;

	at.plane = plane;
	at.top = ( stripe * AV1_MEND_SIDE - AV1_MEND_LIFT ) >> down;
	at.bottom = at.top + ( AV1_MEND_SIDE >> down ) - 1;
	at.y = stock::max ( at.top, 0 );
	at.high = stock::min ( at.bottom + 1, high ) - at.y;

	if ( at.high <= 0 )
		return;

	stock::bytes_copy ( out + at.y * stride, clean.planes [ plane ].data ( ) + at.y * stride, at.high * stride * 2 );

	if ( head.mend [ plane ] == av1_mend_kind::NONE )
		return;

	int32_t shift = head.mend_shift [ plane ];
	int32_t cols = of.mend_cols [ plane ];
	int32_t row = stock::min ( of.mend_rows [ plane ] - 1, ( at.y + ( AV1_MEND_LIFT >> down ) ) >> shift );

	for ( int32_t col = 0; col < cols; col++ ) {

		const av1_mend& by = of.mends [ plane ].data ( ) [ row * cols + col ];
		int32_t end = col == cols - 1 ? wide : stock::min ( wide, ( col + 1 ) << shift );

		if ( by.kind == av1_mend_kind::NONE )
			continue;

		for ( at.x = col << shift; at.x < end; at.x += AV1_MEND_SIDE ) {

			at.wide = stock::min ( AV1_MEND_SIDE, end - at.x );
			av1_mend_gather ( of, before, clean, at, work );

			if ( by.kind == av1_mend_kind::WIENER )
				av1_mend_wiener ( by, at, of.sequence.depth, work, out + at.y * stride + at.x, stride );
			else
				av1_mend_boxes ( by, at, of.sequence.depth, work, out + at.y * stride + at.x, stride );

		}

	}

}

void films::av1_mend_gather ( const av1_decoder& of, const raw_picture& before, const raw_picture& clean, const av1_mend_place& at, av1_mend_work& work ) {

	int32_t across = at.plane ? of.sequence.across : 0;
	int32_t down = at.plane ? of.sequence.down : 0;
	int32_t last_x = ( ( of.head.wide + across ) >> across ) - 1;
	int32_t last_y = ( ( of.head.height + down ) >> down ) - 1;

	for ( int32_t i = -AV1_MEND_REACH; i < at.high + AV1_MEND_REACH; i++ ) {

		int32_t y = stock::clamp ( at.y + i, 0, last_y );
		bool outside = y < at.top || y > at.bottom;

		y = stock::clamp ( y, stock::max ( at.top - 2, 0 ), at.bottom + 2 );

		const raw_picture& from = outside ? before : clean;
		const uint16_t* line = from.planes [ at.plane ].data ( ) + static_cast < int64_t > ( y ) * from.strides [ at.plane ];
		uint16_t* out = work.near + ( i + AV1_MEND_REACH ) * AV1_MEND_STRIDE;

		for ( int32_t j = -AV1_MEND_REACH; j < at.wide + AV1_MEND_REACH; j++ )
			out [ j + AV1_MEND_REACH ] = line [ stock::clamp ( at.x + j, 0, last_x ) ];

	}

}

void films::av1_mend_wiener ( const av1_mend& by, const av1_mend_place& at, int32_t depth, av1_mend_work& work, uint16_t* to, int64_t stride ) {

	int32_t taps [ 2 ] [ 7 ] = { };
	int32_t first = depth == 12 ? 5 : 3;
	int32_t second = depth == 12 ? 9 : 11;
	int32_t low = -( 1 << ( depth + 6 - first ) );
	int32_t high = ( 1 << ( depth + 8 - first ) ) - 1 + low;
	int32_t most = ( 1 << depth ) - 1;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		taps [ pass ] [ 3 ] = 128;

		for ( int32_t i = 0; i < 3; i++ ) {

			taps [ pass ] [ i ] = by.taps [ pass ] [ i ];
			taps [ pass ] [ 6 - i ] = by.taps [ pass ] [ i ];
			taps [ pass ] [ 3 ] -= 2 * by.taps [ pass ] [ i ];

		}

	}

	for ( int32_t r = 0; r < at.high + 6; r++ )
		for ( int32_t c = 0; c < at.wide; c++ ) {

			const uint16_t* from = work.near + r * AV1_MEND_STRIDE + c;
			int32_t sum = 1 << ( first - 1 );

			for ( int32_t t = 0; t < 7; t++ )
				sum += taps [ 1 ] [ t ] * from [ t ];

			work.mid [ r * AV1_MEND_SIDE + c ] = stock::clamp ( sum >> first, low, high );

		}

	for ( int32_t r = 0; r < at.high; r++ )
		for ( int32_t c = 0; c < at.wide; c++ ) {

			const int32_t* from = work.mid + r * AV1_MEND_SIDE + c;
			int32_t sum = 1 << ( second - 1 );

			for ( int32_t t = 0; t < 7; t++ )
				sum += taps [ 0 ] [ t ] * from [ t * AV1_MEND_SIDE ];

			to [ r * stride + c ] = static_cast < uint16_t > ( stock::clamp ( sum >> second, 0, most ) );

		}

}

void films::av1_mend_boxes ( const av1_mend& by, const av1_mend_place& at, int32_t depth, av1_mend_work& work, uint16_t* to, int64_t stride ) {

	const uint8_t ( &set ) [ 4 ] = av1_box_sets [ by.set ];
	int32_t weights [ 2 ] = { by.boxes [ 0 ], 128 - by.boxes [ 0 ] - by.boxes [ 1 ] };
	int32_t most = ( 1 << depth ) - 1;

	for ( int32_t pass = 0; pass < 2; pass++ )
		if ( set [ pass * 2 ] ) {

			av1_mend_box ( by.set, pass, at, depth, work );
			av1_mend_box_join ( pass, at, work );

		}

	for ( int32_t r = 0; r < at.high; r++ )
		for ( int32_t c = 0; c < at.wide; c++ ) {

			int32_t place = r * AV1_MEND_SIDE + c;
			int32_t own = work.near [ ( r + AV1_MEND_REACH ) * AV1_MEND_STRIDE + c + AV1_MEND_REACH ] << 4;
			int32_t sum = by.boxes [ 1 ] * own + 1024;

			for ( int32_t pass = 0; pass < 2; pass++ )
				sum += weights [ pass ] * ( set [ pass * 2 ] ? work.boxed [ pass ] [ place ] : own );

			to [ r * stride + c ] = static_cast < uint16_t > ( stock::clamp ( sum >> 11, 0, most ) );

		}

}

void films::av1_mend_box ( int32_t set, int32_t pass, const av1_mend_place& at, int32_t depth, av1_mend_work& work ) {

	int32_t reach = av1_box_sets [ set ] [ pass * 2 ];
	int32_t strength = av1_box_sets [ set ] [ pass * 2 + 1 ];
	int32_t count = ( 2 * reach + 1 ) * ( 2 * reach + 1 );
	int32_t scale = ( ( 1 << 20 ) + count * count * strength / 2 ) / ( count * count * strength );
	int32_t share = ( 4096 + count / 2 ) / count;
	int32_t up = depth - 8;

	for ( int32_t i = -1; i < at.high + 1; i += pass ? 1 : 2 ) {

		uint32_t squares [ AV1_MEND_STRIDE ] = { };
		uint32_t plain [ AV1_MEND_STRIDE ] = { };

		for ( int32_t dy = -reach; dy <= reach; dy++ ) {

			const uint16_t* line = work.near + ( i + dy + AV1_MEND_REACH ) * AV1_MEND_STRIDE;

			for ( int32_t x = 0; x < at.wide + 6; x++ ) {

				squares [ x ] += static_cast < uint32_t > ( line [ x ] ) * line [ x ];
				plain [ x ] += line [ x ];

			}

		}

		for ( int32_t j = -1; j < at.wide + 1; j++ ) {

			uint32_t a = 0;
			uint32_t b = 0;

			for ( int32_t dx = -reach; dx <= reach; dx++ ) {

				a += squares [ j + dx + AV1_MEND_REACH ];
				b += plain [ j + dx + AV1_MEND_REACH ];

			}

			uint32_t near = up ? ( a + ( 1u << ( 2 * up - 1 ) ) ) >> ( 2 * up ) : a;
			uint32_t mean = up ? ( b + ( 1u << ( up - 1 ) ) ) >> up : b;
			int64_t spread = static_cast < int64_t > ( near ) * count - static_cast < int64_t > ( mean ) * mean;
			int64_t z = ( stock::max < int64_t > ( spread, 0 ) * scale + ( 1 << 19 ) ) >> 20;
			int32_t part = z >= 255 ? 256 : z == 0 ? 1 : static_cast < int32_t > ( ( ( z << 8 ) + z / 2 ) / ( z + 1 ) );
			int32_t place = ( i + 1 ) * AV1_BOX_STRIDE + j + 1;

			work.shares [ place ] = part;
			work.sums [ place ] = static_cast < int32_t > ( ( static_cast < int64_t > ( 256 - part ) * b * share + 2048 ) >> 12 );

		}

	}

}

void films::av1_mend_box_join ( int32_t pass, const av1_mend_place& at, av1_mend_work& work ) {

	for ( int32_t i = 0; i < at.high; i++ ) {

		bool single = !pass && ( i & 1 );
		int32_t shift = single ? 8 : 9;
		const int32_t side = AV1_BOX_STRIDE;

		for ( int32_t j = 0; j < at.wide; j++ ) {

			const int32_t* a = work.shares + ( i + 1 ) * side + j + 1;
			const int32_t* b = work.sums + ( i + 1 ) * side + j + 1;
			int32_t share = 0;
			int32_t sum = 0;

			if ( pass ) {

				share = 4 * ( a [ 0 ] + a [ -1 ] + a [ 1 ] + a [ -side ] + a [ side ] ) + 3 * ( a [ -side - 1 ] + a [ 1 - side ] + a [ side - 1 ] + a [ side + 1 ] );
				sum = 4 * ( b [ 0 ] + b [ -1 ] + b [ 1 ] + b [ -side ] + b [ side ] ) + 3 * ( b [ -side - 1 ] + b [ 1 - side ] + b [ side - 1 ] + b [ side + 1 ] );

			} else if ( single ) {

				share = 6 * a [ 0 ] + 5 * ( a [ -1 ] + a [ 1 ] );
				sum = 6 * b [ 0 ] + 5 * ( b [ -1 ] + b [ 1 ] );

			} else {

				share = 6 * ( a [ -side ] + a [ side ] ) + 5 * ( a [ -side - 1 ] + a [ 1 - side ] + a [ side - 1 ] + a [ side + 1 ] );
				sum = 6 * ( b [ -side ] + b [ side ] ) + 5 * ( b [ -side - 1 ] + b [ 1 - side ] + b [ side - 1 ] + b [ side + 1 ] );

			}

			int32_t own = work.near [ ( i + AV1_MEND_REACH ) * AV1_MEND_STRIDE + j + AV1_MEND_REACH ];

			work.boxed [ pass ] [ i * AV1_MEND_SIDE + j ] = ( share * own + sum + ( 1 << ( shift - 1 ) ) ) >> shift;

		}

	}

}