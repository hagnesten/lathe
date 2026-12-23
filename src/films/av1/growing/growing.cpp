#include "films/av1/growing/growing.h"
#include "films/av1/tables/filters/filters.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"

void films::av1_grow ( const av1_decoder& of, const raw_picture& from, raw_picture& to, jobs::pool& on ) {

	for ( int32_t plane = 0; plane < ( of.sequence.gray ? 1 : 3 ); plane++ )
		av1_grow_plane ( of, from, to, plane, on );

}

void films::av1_grow_plane ( const av1_decoder& of, const raw_picture& from, raw_picture& to, int32_t plane, jobs::pool& on ) {

	const av1_head& head = of.head;
	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;
	int32_t small = ( head.width + across ) >> across;
	int32_t large = ( head.wide + across ) >> across;
	int32_t high = ( head.height + down ) >> down;
	int32_t step = ( ( small << AV1_GROW_PLACES ) + large / 2 ) / large;
	int32_t extra = large * step - ( small << AV1_GROW_PLACES );
	int32_t first = ( ( -( ( large - small ) << ( AV1_GROW_PLACES - 1 ) ) + large / 2 ) / large + ( 1 << ( AV1_GROW_EXTRA - 1 ) ) - extra / 2 ) & AV1_GROW_MASK;
	int32_t last = ( head.cols >> across ) * 4 - 1;
	int32_t most = ( 1 << of.sequence.depth ) - 1;

	jobs::parallel_for ( on, high, 16, [ & ] ( const jobs::piece& part ) {

		for ( int64_t y = part.begin; y < part.end; y++ ) {

			const uint16_t* in = from.planes [ plane ].data ( ) + y * from.strides [ plane ];
			uint16_t* out = to.planes [ plane ].data ( ) + y * to.strides [ plane ];

			for ( int32_t x = 0; x < large; x++ ) {

				int32_t place = first - ( 1 << AV1_GROW_PLACES ) + x * step;
				int32_t whole = place >> AV1_GROW_PLACES;
				const int16_t* taps = av1_grow_taps [ ( place & AV1_GROW_MASK ) >> AV1_GROW_EXTRA ];
				int32_t sum = 64;

				for ( int32_t k = 0; k < 8; k++ )
					sum += in [ stock::clamp ( whole + k - 3, 0, last ) ] * taps [ k ];

				out [ x ] = static_cast < uint16_t > ( stock::clamp ( sum >> 7, 0, most ) );

			}

		}

	} );

}