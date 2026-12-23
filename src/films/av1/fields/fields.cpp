#include "films/av1/fields/fields.h"
#include "films/av1/tables/filters/filters.h"
#include "stock/essentials/basics/basics.h"

films::av1_move films::av1_move_stretch ( const av1_move& move, int32_t over, int32_t span ) {

	int32_t share = stock::clamp ( over, -AV1_SPAN_MOST, AV1_SPAN_MOST ) * av1_span_shares [ stock::min ( span, AV1_SPAN_MOST ) ];
	int32_t row = move.row * share;
	int32_t col = move.col * share;

	row = row < 0 ? -( ( 8192 - row ) >> 14 ) : ( row + 8192 ) >> 14;
	col = col < 0 ? -( ( 8192 - col ) >> 14 ) : ( col + 8192 ) >> 14;

	av1_move out;

	out.row = static_cast < int16_t > ( stock::clamp ( row, -AV1_MOVE_MOST, AV1_MOVE_MOST ) );
	out.col = static_cast < int16_t > ( stock::clamp ( col, -AV1_MOVE_MOST, AV1_MOVE_MOST ) );

	return out;

}

void films::av1_field_make ( av1_decoder& of ) {

	const av1_head& head = of.head;
	const uint8_t after [ 3 ] = { AV1_BACK, AV1_BACK2, AV1_FAR };
	int32_t left = 1;

	of.field.fill ( static_cast < int64_t > ( head.cols >> 1 ) * ( head.rows >> 1 ), av1_past { } );

	if ( of.frames [ of.slots [ head.refs [ 0 ] ] ].orders [ AV1_FAR ] != head.orders [ AV1_GOLDEN ] )
		av1_field_add ( of, AV1_LAST, -1 );

	for ( uint8_t ref : after )
		if ( head.behind [ ref ] && ( ref != AV1_FAR || left >= 0 ) && av1_field_add ( of, ref, 1 ) )
			left--;

	if ( left >= 0 )
		av1_field_add ( of, AV1_LAST2, -1 );

}

int32_t films::av1_field_step ( int32_t move ) {

	return move >= 0 ? move >> 6 : -( -move >> 6 );

}

bool films::av1_field_add ( av1_decoder& of, int32_t ref, int32_t way ) {

	const av1_head& head = of.head;
	const av1_frame& from = of.frames [ of.slots [ head.refs [ ref - 1 ] ] ];

	if ( from.rows != head.rows || from.cols != head.cols || from.kind == av1_kind::KEY || from.kind == av1_kind::INTRA )
		return false;

	int32_t reach = av1_order_gap ( of, head.orders [ ref ], head.order );
	int32_t across = head.cols >> 1;
	int32_t down = head.rows >> 1;

	if ( reach > AV1_SPAN_MOST || reach < -AV1_SPAN_MOST )
		return true;

	for ( int32_t y = 0; y < down; y++ )
		for ( int32_t x = 0; x < across; x++ ) {

			const av1_past& one = from.past.data ( ) [ static_cast < int64_t > ( y ) * across + x ];

			if ( one.span == 0 )
				continue;

			av1_move move = av1_move_stretch ( one.move, reach * way, one.span );
			int32_t row = y + way * av1_field_step ( move.row );
			int32_t col = x + way * av1_field_step ( move.col );
			int32_t near_row = y & ~7;
			int32_t near_col = x & ~7;

			if ( row < 0 || row >= down || row < near_row || row >= near_row + 8 )
				continue;

			if ( col < 0 || col >= across || col < near_col - AV1_REACH_ACROSS || col >= near_col + 8 + AV1_REACH_ACROSS )
				continue;

			of.field.data ( ) [ static_cast < int64_t > ( row ) * across + col ] = one;

		}

	return true;

}

void films::av1_past_keep ( av1_decoder& of ) {

	const av1_head& head = of.head;
	av1_frame& to = of.frames [ of.now ];
	int32_t across = head.cols >> 1;
	int32_t down = head.rows >> 1;

	to.past.fill ( static_cast < int64_t > ( across ) * down, av1_past { } );

	if ( head.intra || of.sequence.order_bits == 0 )
		return;

	for ( int32_t y = 0; y < down; y++ )
		for ( int32_t x = 0; x < across; x++ ) {

			const av1_block* from = av1_block_at ( of, y * 2 + 1, x * 2 + 1 );

			for ( int32_t i = 0; from && i < 2; i++ ) {

				int32_t ref = from->refs [ i ];
				const av1_move& move = from->moves [ i ];

				if ( ref <= 0 || av1_order_gap ( of, head.orders [ ref ], head.order ) >= 0 )
					continue;

				if ( move.row > AV1_MOVE_KEPT || move.row < -AV1_MOVE_KEPT || move.col > AV1_MOVE_KEPT || move.col < -AV1_MOVE_KEPT )
					continue;

				int32_t span = av1_order_gap ( of, head.order, head.orders [ ref ] );
				av1_past& one = to.past.data ( ) [ static_cast < int64_t > ( y ) * across + x ];

				one.move = move;
				one.span = static_cast < int8_t > ( span > 0 && span <= AV1_SPAN_MOST ? span : 0 );

			}

		}

}