#include "films/av1/vectors/vectors.h"
#include "films/av1/fields/fields.h"
#include "stock/essentials/basics/basics.h"

bool films::av1_mode_new ( int32_t mode ) {

	return mode == AV1_MODE_NEW || mode == AV1_MODE_NEW_NEW || ( mode >= AV1_MODE_NEAREST_NEW && mode <= AV1_MODE_NEW_NEAR );

}

int32_t films::av1_mode_part ( int32_t mode, int32_t list ) {

	const uint8_t parts [ 8 ] [ 2 ] = {
		{ AV1_MODE_NEAREST, AV1_MODE_NEAREST },
		{ AV1_MODE_NEAR, AV1_MODE_NEAR },
		{ AV1_MODE_NEAREST, AV1_MODE_NEW },
		{ AV1_MODE_NEW, AV1_MODE_NEAREST },
		{ AV1_MODE_NEAR, AV1_MODE_NEW },
		{ AV1_MODE_NEW, AV1_MODE_NEAR },
		{ AV1_MODE_GLOBAL, AV1_MODE_GLOBAL },
		{ AV1_MODE_NEW, AV1_MODE_NEW }
	};

	return mode < AV1_MODE_NEAREST_NEAREST ? mode : parts [ mode - AV1_MODE_NEAREST_NEAREST ] [ list ];

}

void films::av1_move_plain ( const av1_decoder& of, av1_move& move ) {

	if ( of.head.fine_moves )
		return;

	int16_t* parts [ 2 ] = { &move.row, &move.col };

	for ( int16_t* one : parts ) {

		int32_t value = *one;

		if ( of.head.whole_moves )
			value = value > 0 ? ( ( value + 3 ) >> 3 ) << 3 : -( ( ( -value + 3 ) >> 3 ) << 3 );
		else if ( value & 1 )
			value += value > 0 ? -1 : 1;

		*one = static_cast < int16_t > ( value );

	}

}

films::av1_move films::av1_move_global ( const av1_decoder& of, const av1_tile& tile, int32_t ref ) {

	av1_move out;
	const av1_warp& warp = of.kept.warps [ ref ];

	if ( ref <= 0 || warp.kind == av1_warp_kind::NONE )
		return out;

	if ( warp.kind == av1_warp_kind::SHIFT ) {

		out.row = static_cast < int16_t > ( warp.terms [ 0 ] >> 13 );
		out.col = static_cast < int16_t > ( warp.terms [ 1 ] >> 13 );

	} else {

		const int32_t* terms = warp.terms;
		int64_t x = tile.col * 4 + tile.wide * 2 - 1;
		int64_t y = tile.row * 4 + tile.high * 2 - 1;
		int64_t across = ( terms [ 2 ] - AV1_WARP_ONE ) * x + terms [ 3 ] * y + terms [ 0 ];
		int64_t down = terms [ 4 ] * x + ( terms [ 5 ] - AV1_WARP_ONE ) * y + terms [ 1 ];
		int32_t shift = of.head.fine_moves ? 13 : 14;
		int32_t twice = of.head.fine_moves ? 1 : 2;
		int64_t half = static_cast < int64_t > ( 1 ) << ( shift - 1 );

		across = across < 0 ? -( ( half - across ) >> shift ) : ( across + half ) >> shift;
		down = down < 0 ? -( ( half - down ) >> shift ) : ( down + half ) >> shift;
		out.row = static_cast < int16_t > ( stock::clamp < int64_t > ( down * twice, -32767, 32767 ) );
		out.col = static_cast < int16_t > ( stock::clamp < int64_t > ( across * twice, -32767, 32767 ) );

	}

	av1_move_plain ( of, out );

	return out;

}

void films::av1_stack_make ( const av1_decoder& of, av1_tile& tile ) {

	av1_stack& stack = tile.stack;

	stack.count = 0;
	stack.news = 0;
	stack.found = false;
	stack.still_context = 0;

	for ( int32_t i = 0; i < 2; i++ )
		stack.global [ i ] = av1_move_global ( of, tile, tile.now->refs [ i ] );

	av1_stack_row ( of, tile, -1 );

	bool above = stack.found;

	stack.found = false;
	av1_stack_col ( of, tile, -1 );

	bool left = stack.found;

	stack.found = false;

	if ( stock::max ( tile.wide, tile.high ) <= 16 )
		av1_stack_point ( of, tile, -1, tile.wide );

	above = above || stack.found;

	int32_t close = ( above ? 1 : 0 ) + ( left ? 1 : 0 );
	int32_t near = stack.count;
	int32_t news = stack.news;

	for ( int32_t i = 0; i < near; i++ )
		stack.weights [ i ] += AV1_WEIGHT_CLOSE;

	if ( of.head.field )
		av1_stack_field ( of, tile );

	stack.found = false;
	av1_stack_point ( of, tile, -1, -1 );
	av1_stack_row ( of, tile, -3 );
	above = above || stack.found;
	stack.found = false;
	av1_stack_col ( of, tile, -3 );
	left = left || stack.found;
	stack.found = false;

	if ( tile.high > 1 )
		av1_stack_row ( of, tile, -5 );

	above = above || stack.found;
	stack.found = false;

	if ( tile.wide > 1 )
		av1_stack_col ( of, tile, -5 );

	left = left || stack.found;
	av1_stack_sort ( stack, 0, near );
	av1_stack_sort ( stack, near, stack.count );

	if ( stack.count < 2 )
		av1_stack_more ( of, tile );

	av1_stack_finish ( of, tile, close, ( above ? 1 : 0 ) + ( left ? 1 : 0 ), news );

}

void films::av1_stack_row ( const av1_decoder& of, av1_tile& tile, int32_t down ) {

	int32_t end = stock::min ( stock::min ( tile.wide, of.head.cols - tile.col ), 16 );
	int32_t least = tile.wide >= 16 ? 4 : 1;
	int32_t col = tile.col;
	int32_t row = tile.row + down;

	if ( down < -1 ) {

		row += tile.row & 1;
		col += 1 - ( tile.col & 1 );
		least = stock::max ( least, 2 );

	}

	for ( int32_t i = 0; i < end && av1_inside ( tile, row, col + i ); ) {

		const av1_block* from = av1_block_at ( of, row, col + i );

		if ( !from )
			return;

		int32_t length = stock::max ( stock::min < int32_t > ( tile.wide, av1_wide_4 [ from->size ] ), least );

		av1_stack_near ( of, tile, *from, length * 2 );
		i += length;

	}

}

void films::av1_stack_col ( const av1_decoder& of, av1_tile& tile, int32_t across ) {

	int32_t end = stock::min ( stock::min ( tile.high, of.head.rows - tile.row ), 16 );
	int32_t least = tile.high >= 16 ? 4 : 1;
	int32_t row = tile.row;
	int32_t col = tile.col + across;

	if ( across < -1 ) {

		row += 1 - ( tile.row & 1 );
		col += tile.col & 1;
		least = stock::max ( least, 2 );

	}

	for ( int32_t i = 0; i < end && av1_inside ( tile, row + i, col ); ) {

		const av1_block* from = av1_block_at ( of, row + i, col );

		if ( !from )
			return;

		int32_t length = stock::max ( stock::min < int32_t > ( tile.high, av1_high_4 [ from->size ] ), least );

		av1_stack_near ( of, tile, *from, length * 2 );
		i += length;

	}

}

void films::av1_stack_point ( const av1_decoder& of, av1_tile& tile, int32_t down, int32_t across ) {

	int32_t row = tile.row + down;
	int32_t col = tile.col + across;
	const av1_block* from = av1_inside ( tile, row, col ) ? av1_block_at ( of, row, col ) : nullptr;

	if ( from )
		av1_stack_near ( of, tile, *from, 4 );

}

void films::av1_stack_field ( const av1_decoder& of, av1_tile& tile ) {

	int32_t wide = tile.wide;
	int32_t high = tile.high;
	int32_t across = wide >= 16 ? 4 : 2;
	int32_t down = high >= 16 ? 4 : 2;

	for ( int32_t row = 0; row < stock::min ( high, 16 ); row += down )
		for ( int32_t col = 0; col < stock::min ( wide, 16 ); col += across )
			av1_stack_field_point ( of, tile, row, col );

	if ( high < 2 || high >= 16 || wide < 2 || wide >= 16 )
		return;

	const int32_t places [ 3 ] [ 2 ] = { { high, -2 }, { high, wide }, { high - 2, wide } };

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t row = ( tile.row & 15 ) + places [ i ] [ 0 ];
		int32_t col = ( tile.col & 15 ) + places [ i ] [ 1 ];

		if ( row >= 0 && row < 16 && col >= 0 && col < 16 )
			av1_stack_field_point ( of, tile, places [ i ] [ 0 ], places [ i ] [ 1 ] );

	}

}

void films::av1_stack_field_point ( const av1_decoder& of, av1_tile& tile, int32_t down, int32_t across ) {

	av1_stack& stack = tile.stack;
	int32_t row = ( tile.row + down ) | 1;
	int32_t col = ( tile.col + across ) | 1;
	bool first = down == 0 && across == 0;

	if ( !av1_inside ( tile, row, col ) )
		return;

	if ( first )
		stack.still_context = 1;

	const av1_past& past = of.field.data ( ) [ static_cast < int64_t > ( row >> 1 ) * ( of.head.cols >> 1 ) + ( col >> 1 ) ];

	if ( past.span == 0 )
		return;

	av1_move moves [ 2 ];
	bool far = false;

	for ( int32_t i = 0; i < ( tile.now->refs [ 1 ] > 0 ? 2 : 1 ); i++ ) {

		moves [ i ] = av1_move_stretch ( past.move, av1_order_gap ( of, of.head.order, of.head.orders [ tile.now->refs [ i ] ] ), past.span );
		av1_move_plain ( of, moves [ i ] );

		int32_t rows = moves [ i ].row - stack.global [ i ].row;
		int32_t cols = moves [ i ].col - stack.global [ i ].col;

		far = far || rows >= 16 || rows <= -16 || cols >= 16 || cols <= -16;

	}

	if ( first )
		stack.still_context = far ? 1 : 0;

	av1_stack_add ( tile, moves, 2 );

}

void films::av1_stack_near ( const av1_decoder& of, av1_tile& tile, const av1_block& from, int32_t weight ) {

	const av1_block& now = *tile.now;
	av1_stack& stack = tile.stack;

	if ( !from.inter )
		return;

	bool pair = now.refs [ 1 ] > 0;
	bool global = ( from.mode == AV1_MODE_GLOBAL || from.mode == AV1_MODE_GLOBAL_GLOBAL ) && stock::min ( av1_wide_4 [ from.size ], av1_high_4 [ from.size ] ) >= 2;

	for ( int32_t i = 0; i < ( pair ? 1 : 2 ); i++ ) {

		if ( from.refs [ i ] != now.refs [ 0 ] || ( pair && from.refs [ 1 ] != now.refs [ 1 ] ) )
			continue;

		av1_move moves [ 2 ];

		for ( int32_t k = 0; k < ( pair ? 2 : 1 ); k++ ) {

			moves [ k ] = global && now.refs [ k ] > 0 && of.kept.warps [ now.refs [ k ] ].kind > av1_warp_kind::SHIFT ? stack.global [ k ] : from.moves [ i + k ];
			av1_move_plain ( of, moves [ k ] );

		}

		stack.news += av1_mode_new ( from.mode ) ? 1 : 0;
		stack.found = true;
		av1_stack_add ( tile, moves, weight );

	}

}

void films::av1_stack_add ( av1_tile& tile, const av1_move* moves, int32_t weight ) {

	av1_stack& stack = tile.stack;
	bool pair = tile.now->refs [ 1 ] > 0;

	for ( int32_t i = 0; i < stack.count; i++ )
		if ( stack.moves [ i ] [ 0 ] == moves [ 0 ] && ( !pair || stack.moves [ i ] [ 1 ] == moves [ 1 ] ) ) {

			stack.weights [ i ] += weight;
			return;

		}

	if ( stack.count >= AV1_STACK )
		return;

	stack.moves [ stack.count ] [ 0 ] = moves [ 0 ];
	stack.moves [ stack.count ] [ 1 ] = moves [ 1 ];
	stack.weights [ stack.count++ ] = weight;

}

void films::av1_stack_sort ( av1_stack& stack, int32_t start, int32_t end ) {

	while ( end > start ) {

		int32_t last = start;

		for ( int32_t i = start + 1; i < end; i++ )
			if ( stack.weights [ i - 1 ] < stack.weights [ i ] ) {

				stock::swap ( stack.weights [ i - 1 ], stack.weights [ i ] );
				stock::swap ( stack.moves [ i - 1 ] [ 0 ], stack.moves [ i ] [ 0 ] );
				stock::swap ( stack.moves [ i - 1 ] [ 1 ], stack.moves [ i ] [ 1 ] );
				last = i;

			}

		end = last;

	}

}

void films::av1_stack_more ( const av1_decoder& of, av1_tile& tile ) {

	av1_stack& stack = tile.stack;
	bool pair = tile.now->refs [ 1 ] > 0;
	av1_move same [ 2 ] [ 2 ];
	av1_move other [ 2 ] [ 2 ];
	int32_t same_count [ 2 ] = { };
	int32_t other_count [ 2 ] = { };
	int32_t across = stock::min ( stock::min ( 16, tile.wide ), of.head.cols - tile.col );
	int32_t down = stock::min ( stock::min ( 16, tile.high ), of.head.rows - tile.row );
	int32_t most = stock::min ( across, down );

	for ( int32_t pass = 0; pass < 2; pass++ )
		for ( int32_t i = 0; i < most && stack.count < 2; ) {

			int32_t row = pass ? tile.row + i : tile.row - 1;
			int32_t col = pass ? tile.col - 1 : tile.col + i;
			const av1_block* from = av1_inside ( tile, row, col ) ? av1_block_at ( of, row, col ) : nullptr;

			if ( !from )
				break;

			if ( pair )
				av1_stack_more_pair ( of, tile, *from, same, same_count, other, other_count );
			else
				av1_stack_more_single ( of, tile, *from );

			i += pass ? av1_high_4 [ from->size ] : av1_wide_4 [ from->size ];

		}

	if ( !pair ) {

		for ( int32_t i = stack.count; i < 2; i++ )
			stack.moves [ i ] [ 0 ] = stack.global [ 0 ];

		return;

	}

	av1_move both [ 2 ] [ 2 ];

	for ( int32_t list = 0; list < 2; list++ ) {

		int32_t count = 0;

		for ( int32_t i = 0; i < same_count [ list ]; i++ )
			both [ count++ ] [ list ] = same [ list ] [ i ];

		for ( int32_t i = 0; i < other_count [ list ] && count < 2; i++ )
			both [ count++ ] [ list ] = other [ list ] [ i ];

		while ( count < 2 )
			both [ count++ ] [ list ] = stack.global [ list ];

	}

	int32_t from = stack.count == 1 && both [ 0 ] [ 0 ] == stack.moves [ 0 ] [ 0 ] && both [ 0 ] [ 1 ] == stack.moves [ 0 ] [ 1 ] ? 1 : 0;

	for ( int32_t i = from; stack.count < 2; i++ ) {

		stack.moves [ stack.count ] [ 0 ] = both [ i ] [ 0 ];
		stack.moves [ stack.count ] [ 1 ] = both [ i ] [ 1 ];
		stack.weights [ stack.count++ ] = 2;

	}

}

void films::av1_stack_more_single ( const av1_decoder& of, av1_tile& tile, const av1_block& from ) {

	const av1_head& head = of.head;
	av1_stack& stack = tile.stack;

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t ref = from.refs [ i ];
		av1_move move = from.moves [ i ];
		int32_t at = 0;

		if ( ref <= 0 )
			continue;

		if ( head.behind [ ref ] != head.behind [ tile.now->refs [ 0 ] ] ) {

			move.row = static_cast < int16_t > ( -move.row );
			move.col = static_cast < int16_t > ( -move.col );

		}

		while ( at < stack.count && !( move == stack.moves [ at ] [ 0 ] ) )
			at++;

		if ( at < stack.count )
			continue;

		stack.moves [ at ] [ 0 ] = move;
		stack.weights [ at ] = 2;
		stack.count++;

	}

}

void films::av1_stack_more_pair ( const av1_decoder& of, const av1_tile& tile, const av1_block& from, av1_move ( &same ) [ 2 ] [ 2 ], int32_t ( &same_count ) [ 2 ], av1_move ( &other ) [ 2 ] [ 2 ], int32_t ( &other_count ) [ 2 ] ) {

	const av1_head& head = of.head;

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t ref = from.refs [ i ];

		for ( int32_t list = 0; ref > 0 && list < 2; list++ ) {

			int32_t wanted = tile.now->refs [ list ];
			av1_move move = from.moves [ i ];

			if ( ref == wanted && same_count [ list ] < 2 ) {

				same [ list ] [ same_count [ list ]++ ] = move;
				continue;

			}

			if ( other_count [ list ] >= 2 )
				continue;

			if ( head.behind [ ref ] != head.behind [ wanted ] ) {

				move.row = static_cast < int16_t > ( -move.row );
				move.col = static_cast < int16_t > ( -move.col );

			}

			other [ list ] [ other_count [ list ]++ ] = move;

		}

	}

}

void films::av1_stack_finish ( const av1_decoder& of, av1_tile& tile, int32_t close, int32_t all, int32_t news ) {

	av1_stack& stack = tile.stack;
	int32_t down = AV1_MOVE_BORDER + tile.high * 32;
	int32_t across = AV1_MOVE_BORDER + tile.wide * 32;

	for ( int32_t i = 0; i < stack.count; i++ ) {

		stack.further [ i ] = 0;

		if ( i + 1 < stack.count )
			stack.further [ i ] = stack.weights [ i ] < AV1_WEIGHT_CLOSE ? 2 : stack.weights [ i + 1 ] < AV1_WEIGHT_CLOSE ? 1 : 0;

		for ( av1_move& one : stack.moves [ i ] ) {

			one.row = static_cast < int16_t > ( stock::clamp < int32_t > ( one.row, -tile.row * 32 - down, ( of.head.rows - tile.high - tile.row ) * 32 + down ) );
			one.col = static_cast < int16_t > ( stock::clamp < int32_t > ( one.col, -tile.col * 32 - across, ( of.head.cols - tile.wide - tile.col ) * 32 + across ) );

		}

	}

	news = stock::min ( news, 1 );

	if ( close == 0 ) {

		stack.new_context = stock::min ( all, 1 );
		stack.near_context = all;

	} else if ( close == 1 ) {

		stack.new_context = 3 - news;
		stack.near_context = 2 + all;

	} else {

		stack.new_context = 5 - news;
		stack.near_context = 5;

	}

}

void films::av1_moves_set ( const av1_decoder& of, av1_tile& tile, int32_t which ) {

	av1_block& now = *tile.now;
	const av1_stack& stack = tile.stack;

	for ( int32_t i = 0; i < ( now.refs [ 1 ] > 0 ? 2 : 1 ); i++ ) {

		int32_t mode = tile.copied ? AV1_MODE_NEW : av1_mode_part ( now.mode, i );
		av1_move from;

		if ( tile.copied ) {

			from = stack.moves [ 0 ] [ 0 ];

			if ( from == av1_move { } )
				from = stack.moves [ 1 ] [ 0 ];

			if ( from == av1_move { } ) {

				int32_t square = of.sequence.large ? 32 : 16;

				if ( tile.row - square < tile.row_start )
					from.col = static_cast < int16_t > ( -( square * 4 + AV1_COPY_WAIT_PIXELS ) * 8 );
				else
					from.row = static_cast < int16_t > ( -square * 32 );

			}

		} else if ( mode == AV1_MODE_GLOBAL )
			from = stack.global [ i ];
		else
			from = stack.moves [ mode == AV1_MODE_NEAREST || ( mode == AV1_MODE_NEW && stack.count <= 1 ) ? 0 : which ] [ i ];

		int32_t row = from.row;
		int32_t col = from.col;

		if ( mode == AV1_MODE_NEW ) {

			int32_t joint = av1_take ( tile.bits, tile.chances.moves [ tile.copied ? 1 : 0 ].joint, 4 );

			if ( joint & 2 )
				row += av1_move_read ( of, tile, 0 );

			if ( joint & 1 )
				col += av1_move_read ( of, tile, 1 );

		}

		if ( !av1_move_good ( of, tile, row, col ) ) {

			tile.problem = "a part of an AV1 frame moves further than it may";
			row = 0;
			col = 0;

		}

		now.moves [ i ].row = static_cast < int16_t > ( row );
		now.moves [ i ].col = static_cast < int16_t > ( col );

	}

}

bool films::av1_move_good ( const av1_decoder& of, const av1_tile& tile, int32_t row, int32_t col ) {

	if ( row <= -AV1_MOVE_LIMIT || row >= AV1_MOVE_LIMIT || col <= -AV1_MOVE_LIMIT || col >= AV1_MOVE_LIMIT )
		return false;

	if ( !tile.copied )
		return true;

	if ( ( row | col ) & 7 )
		return false;

	int32_t top = tile.row * 4 + ( row >> 3 );
	int32_t left = tile.col * 4 + ( col >> 3 );
	int32_t bottom = top + tile.high * 4;
	int32_t right = left + tile.wide * 4;

	if ( tile.has_color && tile.wide < 2 && of.sequence.across )
		left -= 4;

	if ( tile.has_color && tile.high < 2 && of.sequence.down )
		top -= 4;

	if ( top < tile.row_start * 4 || left < tile.col_start * 4 || bottom > tile.row_end * 4 || right > tile.col_end * 4 )
		return false;

	int32_t shift = of.sequence.large ? 7 : 6;
	int32_t now_row = ( tile.row * 4 ) >> shift;
	int32_t now_col = ( tile.col * 4 ) >> 6;
	int32_t from_row = ( bottom - 1 ) >> shift;
	int32_t from_col = ( right - 1 ) >> 6;
	int32_t across = ( ( tile.col_end - tile.col_start - 1 ) >> 4 ) + 1;

	if ( from_row * across + from_col >= now_row * across + now_col - AV1_COPY_WAIT )
		return false;

	int32_t slope = 1 + AV1_COPY_WAIT + ( of.sequence.large ? 1 : 0 );

	return from_row <= now_row && from_col < now_col - AV1_COPY_WAIT + slope * ( now_row - from_row );

}

int32_t films::av1_move_read ( const av1_decoder& of, av1_tile& tile, int32_t way ) {

	av1_part_chances& chances = tile.chances.moves [ tile.copied ? 1 : 0 ].parts [ way ];
	av1_bits& bits = tile.bits;
	bool minus = av1_flag ( bits, chances.sign );
	int32_t kind = av1_take ( bits, chances.class_of, 11 );
	int32_t whole = 0;
	int32_t part = 3;
	int32_t last = 1;
	int32_t base = kind ? 2 << ( kind + 2 ) : 0;

	if ( kind == 0 )
		whole = av1_take ( bits, chances.half, 2 );

	for ( int32_t i = 0; i < kind; i++ )
		whole |= av1_take ( bits, chances.bits [ i ], 2 ) << i;

	if ( !of.head.whole_moves )
		part = av1_take ( bits, kind ? chances.part : chances.small_part [ whole ], 4 );

	if ( of.head.fine_moves )
		last = av1_take ( bits, kind ? chances.fine : chances.small_fine, 2 );

	int32_t size = base + ( ( whole << 3 ) | ( part << 1 ) | last ) + 1;

	return minus ? -size : size;

}

bool films::av1_overlaps ( const av1_decoder& of, const av1_tile& tile ) {

	int32_t right = stock::min ( of.head.cols, tile.col + tile.wide );
	int32_t bottom = stock::min ( of.head.rows, tile.row + tile.high );

	for ( int32_t col = tile.col; tile.above && col < right; col += 2 ) {

		const av1_block* from = av1_block_at ( of, tile.row - 1, col | 1 );

		if ( from && from->refs [ 0 ] > 0 )
			return true;

	}

	for ( int32_t row = tile.row; tile.left && row < bottom; row += 2 ) {

		const av1_block* from = av1_block_at ( of, row | 1, tile.col - 1 );

		if ( from && from->refs [ 0 ] > 0 )
			return true;

	}

	return false;

}

void films::av1_samples_find ( const av1_decoder& of, av1_tile& tile ) {

	bool corner_left = true;
	bool corner_right = true;

	tile.sample_count = 0;
	tile.samples_seen = 0;

	if ( tile.above ) {

		int32_t wide = av1_wide_4 [ tile.above->size ];

		if ( tile.wide <= wide ) {

			int32_t before = tile.col & ( wide - 1 );

			corner_left = before == 0;
			corner_right = wide - before <= tile.wide;
			av1_sample_add ( of, tile, -1, 0 );

		} else
			for ( int32_t i = 0; i < stock::min ( tile.wide, of.head.cols - tile.col ); ) {

				const av1_block* from = av1_block_at ( of, tile.row - 1, tile.col + i );

				if ( !from )
					break;

				av1_sample_add ( of, tile, -1, i );
				i += stock::min < int32_t > ( tile.wide, av1_wide_4 [ from->size ] );

			}

	}

	if ( tile.left ) {

		int32_t high = av1_high_4 [ tile.left->size ];

		if ( tile.high <= high ) {

			corner_left = corner_left && ( tile.row & ( high - 1 ) ) == 0;
			av1_sample_add ( of, tile, 0, -1 );

		} else
			for ( int32_t i = 0; i < stock::min ( tile.high, of.head.rows - tile.row ); ) {

				const av1_block* from = av1_block_at ( of, tile.row + i, tile.col - 1 );

				if ( !from )
					break;

				av1_sample_add ( of, tile, i, -1 );
				i += stock::min < int32_t > ( tile.high, av1_high_4 [ from->size ] );

			}

	}

	if ( corner_left )
		av1_sample_add ( of, tile, -1, -1 );

	if ( corner_right && stock::max ( tile.wide, tile.high ) <= 16 )
		av1_sample_add ( of, tile, -1, tile.wide );

	if ( tile.sample_count == 0 && tile.samples_seen > 0 )
		tile.sample_count = 1;

}

void films::av1_sample_add ( const av1_decoder& of, av1_tile& tile, int32_t down, int32_t across ) {

	int32_t row = tile.row + down;
	int32_t col = tile.col + across;

	if ( tile.samples_seen >= AV1_SAMPLES || !av1_inside ( tile, row, col ) )
		return;

	const av1_block* from = av1_block_at ( of, row, col );
	const av1_block& now = *tile.now;

	if ( !from || from->refs [ 0 ] != now.refs [ 0 ] || from->refs [ 1 ] != -1 )
		return;

	int32_t y = from->row * 4 + av1_high_4 [ from->size ] * 2 - 1;
	int32_t x = from->col * 4 + av1_wide_4 [ from->size ] * 2 - 1;
	int32_t rows = from->moves [ 0 ].row - now.moves [ 0 ].row;
	int32_t cols = from->moves [ 0 ].col - now.moves [ 0 ].col;
	bool good = ( rows < 0 ? -rows : rows ) + ( cols < 0 ? -cols : cols ) <= stock::clamp ( stock::max ( tile.wide, tile.high ) * 4, 16, 112 );

	tile.samples_seen++;

	if ( !good && tile.samples_seen > 1 )
		return;

	int32_t ( &to ) [ 4 ] = tile.samples [ tile.sample_count ];

	to [ 0 ] = y * 8;
	to [ 1 ] = x * 8;
	to [ 2 ] = y * 8 + from->moves [ 0 ].row;
	to [ 3 ] = x * 8 + from->moves [ 0 ].col;
	tile.sample_count += good ? 1 : 0;

}