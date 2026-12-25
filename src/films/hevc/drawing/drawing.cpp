#include "films/hevc/drawing/drawing.h"
#include "films/hevc/inside/inside.h"
#include "films/hevc/scales/scales.h"
#include "films/hevc/shifting/shifting.h"
#include "films/hevc/turning/turning.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::hevc_plain_draw ( hevc_decoder& of, const hevc_task& task ) {

	int32_t stride = of.strides [ task.plane ];
	uint16_t* out = of.pictures [ of.current ].planes [ task.plane ].data ( ) + static_cast < int64_t > ( task.y ) * stride + task.x;
	const uint32_t* from = of.values.data ( ) + task.values;

	for ( int32_t y = 0; y < task.marks; y++ )
		for ( int32_t x = 0; x < task.mode; x++ )
			out [ static_cast < int64_t > ( y ) * stride + x ] = static_cast < uint16_t > ( *from++ << task.scale );

}

void films::hevc_change_draw ( hevc_decoder& of, const hevc_task& task, int32_t* luma ) {

	int32_t side = 1 << task.size;
	int32_t stride = of.strides [ task.plane ];
	int32_t most = ( 1 << of.now.depth ) - 1;
	uint16_t* out = of.pictures [ of.current ].planes [ task.plane ].data ( ) + static_cast < int64_t > ( task.y ) * stride + task.x;
	bool still = ( task.marks & HEVC_TASK_STILL ) != 0 && task.size > 2;
	const uint8_t* weights = of.now.scaled && !still ? hevc_weights_at ( of, task.matrix, task.size ) : nullptr;
	int32_t room [ HEVC_BLOCK_MOST ];
	int32_t* made = task.plane == 0 ? luma : room;

	hevc_change_make ( of, task, weights, made );

	if ( task.scale != 0 )
		for ( int32_t i = 0; i < side * side; i++ )
			made [ i ] += ( task.scale * luma [ i ] ) >> 3;

	for ( int32_t y = 0; y < side; y++ ) {

		uint16_t* row = out + static_cast < int64_t > ( y ) * stride;

		for ( int32_t x = 0; x < side; x++ )
			row [ x ] = static_cast < uint16_t > ( stock::clamp ( row [ x ] + made [ y * side + x ], 0, most ) );

	}

}

void films::hevc_tree_lost ( hevc_decoder& of, int32_t x, int32_t y ) {

	int32_t from = -1;

	for ( int32_t i = 0; i < HEVC_PICTURES; i++ )
		if ( i != of.current && of.pictures [ i ].serial > 0 && ( from < 0 || of.pictures [ i ].serial > of.pictures [ from ].serial ) )
			from = i;

	for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ ) {

		int32_t wide = ( 1 << of.now.unit ) >> ( plane == 0 ? 0 : of.shift_across );
		int32_t high = ( 1 << of.now.unit ) >> ( plane == 0 ? 0 : of.shift_down );
		int32_t stride = of.strides [ plane ];
		int64_t first = static_cast < int64_t > ( y ) * high * stride + x * wide;
		uint16_t* out = of.pictures [ of.current ].planes [ plane ].data ( ) + first;

		for ( int32_t row = 0; row < high; row++ ) {

			uint16_t* to = out + static_cast < int64_t > ( row ) * stride;

			if ( from >= 0 )
				stock::bytes_copy ( to, of.pictures [ from ].planes [ plane ].data ( ) + first + static_cast < int64_t > ( row ) * stride, wide * 2 );
			else
				for ( int32_t i = 0; i < wide; i++ )
					to [ i ] = static_cast < uint16_t > ( 1 << ( of.now.depth - 1 ) );

		}

	}

}

void films::hevc_tree_draw ( hevc_decoder& of, int32_t x, int32_t y ) {

	const hevc_tree& tree = of.trees [ y * of.now.across + x ];
	int32_t luma [ HEVC_BLOCK_MOST ];

	if ( tree.slice < 0 || tree.damaged )
		hevc_tree_lost ( of, x, y );

	for ( int32_t i = 0; i < tree.count; i++ ) {

		const hevc_task& task = of.tasks [ tree.first + i ];

		if ( task.work == hevc_work::MOVE )
			hevc_move_draw ( of, task );
		else if ( task.work == hevc_work::INSIDE )
			hevc_inside_draw ( of, task );
		else if ( task.work == hevc_work::PLAIN )
			hevc_plain_draw ( of, task );
		else
			hevc_change_draw ( of, task, luma );

	}

}