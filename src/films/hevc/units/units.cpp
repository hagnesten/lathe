#include "films/hevc/units/units.h"
#include "films/hevc/asking/asking.h"
#include "films/hevc/beside/beside.h"
#include "films/hevc/guessing/guessing.h"
#include "films/hevc/levels/levels.h"
#include "films/hevc/tables/modes/modes.h"
#include "stock/essentials/basics/basics.h"

films::hevc_task& films::hevc_task_add ( hevc_decoder& of, hevc_walk& in, hevc_work work, int32_t x, int32_t y ) {

	of.tasks.push ( hevc_task ( ) );
	in.tree->count++;

	hevc_task& made = of.tasks.back ( );

	made.work = work;
	made.x = static_cast < uint16_t > ( x );
	made.y = static_cast < uint16_t > ( y );

	return made;

}

void films::hevc_task_inside ( hevc_decoder& of, hevc_walk& in, int32_t plane, int32_t x, int32_t y, int32_t size, int32_t mode ) {

	hevc_task& made = hevc_task_add ( of, in, hevc_work::INSIDE, x, y );

	made.plane = static_cast < uint8_t > ( plane );
	made.size = static_cast < uint8_t > ( size );
	made.mode = static_cast < uint8_t > ( mode );
	made.marks = in.exact ? HEVC_TASK_EXACT : 0;

}

void films::hevc_quant_begin ( const hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y ) {

	if ( in.quant_fresh )
		in.last_quant = in.rules->head.quant;

	int32_t before = in.last_quant;
	int32_t left = x > in.tree_x ? hevc_spot_at ( of, x - 1, y ).quant : before;
	int32_t above = y > in.tree_y ? hevc_spot_at ( of, x, y - 1 ).quant : before;

	in.quant_fresh = false;
	in.quant_known = false;
	in.quant_step = 0;
	in.quant_guess = ( left + above + 1 ) >> 1;

}

void films::hevc_quant_settle ( const hevc_decoder& of, hevc_walk& in ) {

	int32_t extra = 6 * ( of.now.depth - 8 );

	in.quant = ( in.quant_guess + in.quant_step + 52 + 2 * extra ) % ( 52 + extra ) - extra;

}

int32_t films::hevc_quant_chroma ( const hevc_decoder& of, const hevc_walk& in, int32_t plane ) {

	int32_t extra = 6 * ( of.now.depth - 8 );
	int32_t made = stock::clamp ( in.quant + in.rules->head.offsets [ plane - 1 ] + in.chroma_extra [ plane - 1 ], -extra, 57 );

	if ( of.now.chroma != 1 )
		return stock::min ( made, 51 ) + extra;

	return ( made < 30 ? made : made > 43 ? made - 6 : hevc_quants_chroma [ made - 30 ] ) + extra;

}

void films::hevc_tree_walk ( hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, int32_t size, int32_t depth ) {

	int32_t side = 1 << size;
	bool whole = x + side <= of.now.width && y + side <= of.now.height;
	bool split = size > of.now.unit_small;

	if ( in.damaged || in.chances.over )
		return;

	if ( whole && split )
		split = hevc_split_ask ( of, in, x, y, depth );

	if ( size >= of.now.unit - of.look.quant_depth )
		hevc_quant_begin ( of, in, x, y );

	if ( in.rules->head.chroma_told && size >= of.now.unit - of.look.chroma_depth )
		in.chroma_known = false;

	if ( !split ) {

		hevc_unit_walk ( of, in, x, y, size, depth );
		return;

	}

	int32_t half = side >> 1;

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t to_x = x + ( i & 1 ) * half;
		int32_t to_y = y + ( i >> 1 ) * half;

		if ( to_x < of.now.width && to_y < of.now.height )
			hevc_tree_walk ( of, in, to_x, to_y, size - 1, depth + 1 );

	}

}

void films::hevc_unit_mark ( hevc_decoder& of, const hevc_walk& in, int32_t depth, uint8_t marks ) {

	int32_t count = 1 << ( in.size - 2 );
	hevc_spot made;

	made.depth = static_cast < uint8_t > ( depth );
	made.marks = marks;
	made.quant = static_cast < int8_t > ( in.quant );

	for ( int32_t y = 0; y < count; y++ ) {

		hevc_spot* row = &hevc_spot_at ( of, in.x, in.y + y * 4 );

		for ( int32_t x = 0; x < count; x++ )
			row [ x ] = made;

	}

}

void films::hevc_edges_mark ( hevc_decoder& of, const hevc_box& at, uint8_t left, uint8_t top ) {

	if ( ( at.x & 7 ) == 0 )
		for ( int32_t i = 0; i < at.high; i += 4 )
			hevc_spot_at ( of, at.x, at.y + i ).edges |= left;

	if ( ( at.y & 7 ) == 0 )
		for ( int32_t i = 0; i < at.wide; i += 4 )
			hevc_spot_at ( of, at.x + i, at.y ).edges |= top;

}

void films::hevc_unit_walk ( hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, int32_t size, int32_t depth ) {

	int32_t side = 1 << size;
	hevc_box box = { x, y, side, side };
	bool still = in.rules->head.kind == hevc_slice_kind::I;
	bool merged = false;
	bool plain = false;

	in.x = x;
	in.y = y;
	in.size = size;
	in.part = 0;
	in.exact = of.look.exact && avc_bin ( in.chances, HEVC_CHANCE_EXACT );
	in.tree->exact = in.tree->exact || in.exact;
	hevc_quant_settle ( of, in );

	bool skipped = !still && hevc_skip_ask ( of, in, x, y );

	in.inside = still || ( !skipped && avc_bin ( in.chances, HEVC_CHANCE_INSIDE ) );
	hevc_unit_mark ( of, in, depth, static_cast < uint8_t > ( ( in.inside ? HEVC_SPOT_INSIDE : 0 ) | ( skipped ? HEVC_SPOT_SKIPPED : 0 ) | ( in.exact ? HEVC_SPOT_EXACT : 0 ) ) );
	hevc_edges_mark ( of, box, HEVC_EDGE_LEFT_TURN, HEVC_EDGE_TOP_TURN );

	if ( !skipped && ( !in.inside || size == of.now.unit_small ) )
		in.part = hevc_part_ask ( of, in );

	if ( in.inside ) {

		plain = in.part == 0 && of.now.plain && size >= of.now.plain_small && size <= of.now.plain_big && avc_chances_last ( in.chances );

		if ( plain )
			hevc_unit_plain ( of, in );
		else
			hevc_unit_inside ( of, in );

	} else
		hevc_unit_moved ( of, in, skipped, merged );

	if ( !skipped && !plain && !in.damaged && ( in.inside || ( in.part == 0 && merged ) || avc_bin ( in.chances, HEVC_CHANCE_ANY ) ) ) {

		in.splits = in.inside ? of.now.splits_inside + ( in.part != 0 ? 1 : 0 ) : of.now.splits_moved;
		hevc_turn_walk ( of, in, box, box, size, 0, 0, hevc_coded { 0, { 1, 1 } } );

	}

	if ( in.quant_step != 0 )
		for ( int32_t down = 0; down < side; down += 4 )
			for ( int32_t across = 0; across < side; across += 4 )
				hevc_spot_at ( of, x + across, y + down ).quant = static_cast < int8_t > ( in.quant );

	in.last_quant = in.quant;

}

void films::hevc_unit_plain ( hevc_decoder& of, hevc_walk& in ) {

	in.bits.at = avc_chances_place ( in.chances );
	avc_even ( in.bits );

	for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ ) {

		int32_t wide = ( 1 << in.size ) >> ( plane == 0 ? 0 : of.shift_across );
		int32_t high = ( 1 << in.size ) >> ( plane == 0 ? 0 : of.shift_down );
		int32_t bits = of.now.plain_depths [ plane == 0 ? 0 : 1 ];
		int32_t first = of.values.count ( );
		hevc_task& made = hevc_task_add ( of, in, hevc_work::PLAIN, plane == 0 ? in.x : in.x >> of.shift_across, plane == 0 ? in.y : in.y >> of.shift_down );

		made.plane = static_cast < uint8_t > ( plane );
		made.mode = static_cast < uint8_t > ( wide );
		made.marks = static_cast < uint8_t > ( high );
		made.scale = static_cast < int8_t > ( of.now.depth - bits );
		made.values = first;
		made.count = wide * high;
		of.values.resize ( first + wide * high );

		for ( int32_t i = 0; i < wide * high; i++ )
			of.values [ first + i ] = avc_take ( in.bits, bits );

	}

	if ( of.now.plain_kept ) {

		in.tree->exact = true;

		for ( int32_t y = 0; y < 1 << in.size; y += 4 )
			for ( int32_t x = 0; x < 1 << in.size; x += 4 )
				hevc_spot_at ( of, in.x + x, in.y + y ).marks |= HEVC_SPOT_EXACT;

	}

	in.damaged = in.damaged || in.bits.over;
	avc_chances_open ( in.chances, in.bits );

}

int32_t films::hevc_mode_beside ( const hevc_spot* from ) {

	return from && ( from->marks & HEVC_SPOT_INSIDE ) != 0 ? from->mode : HEVC_MODE_EVEN;

}

int32_t films::hevc_mode_told ( const hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, bool likely ) {

	int32_t left = hevc_mode_beside ( hevc_beside_left ( of, in, x, y ) );
	int32_t above = y > in.tree_y ? hevc_mode_beside ( hevc_beside_above ( of, in, x, y ) ) : HEVC_MODE_EVEN;
	int32_t list [ 3 ] = { left, above, 0 };

	if ( left == above ) {

		list [ 0 ] = left < 2 ? 0 : left;
		list [ 1 ] = left < 2 ? 1 : 2 + ( ( left + 29 ) & 31 );
		list [ 2 ] = left < 2 ? HEVC_MODE_DOWN : 2 + ( ( left - 1 ) & 31 );

	} else if ( left != 0 && above != 0 )
		list [ 2 ] = 0;
	else if ( left != 1 && above != 1 )
		list [ 2 ] = 1;
	else
		list [ 2 ] = HEVC_MODE_DOWN;

	if ( likely )
		return list [ hevc_even_run ( in, 2 ) ];

	if ( list [ 0 ] > list [ 1 ] )
		stock::swap ( list [ 0 ], list [ 1 ] );

	if ( list [ 0 ] > list [ 2 ] )
		stock::swap ( list [ 0 ], list [ 2 ] );

	if ( list [ 1 ] > list [ 2 ] )
		stock::swap ( list [ 1 ], list [ 2 ] );

	int32_t mode = hevc_even_bins ( in, 5 );

	for ( int32_t one : list )
		if ( mode >= one )
			mode++;

	return mode;

}

int32_t films::hevc_mode_chroma ( const hevc_decoder& of, int32_t told, int32_t luma ) {

	const int32_t modes [ 4 ] = { 0, HEVC_MODE_DOWN, HEVC_MODE_ACROSS, HEVC_MODE_EVEN };
	int32_t mode = told == HEVC_CHROMA_AS_LUMA ? luma : modes [ told ] == luma ? HEVC_MODE_LAST : modes [ told ];

	return of.now.chroma == 2 ? hevc_modes_narrow [ mode ] : mode;

}

void films::hevc_unit_inside ( hevc_decoder& of, hevc_walk& in ) {

	int32_t parts = in.part != 0 ? 4 : 1;
	int32_t half = 1 << ( in.size - 1 );
	int32_t side = parts == 4 ? half : half * 2;
	bool likely [ 4 ] = { };

	for ( int32_t i = 0; i < parts; i++ )
		likely [ i ] = avc_bin ( in.chances, HEVC_CHANCE_LIKELY );

	for ( int32_t i = 0; i < parts; i++ ) {

		int32_t x = in.x + ( i & 1 ) * half;
		int32_t y = in.y + ( i >> 1 ) * half;

		in.modes [ i ] = static_cast < uint8_t > ( hevc_mode_told ( of, in, x, y, likely [ i ] ) );

		for ( int32_t down = 0; down < side; down += 4 )
			for ( int32_t across = 0; across < side; across += 4 )
				hevc_spot_at ( of, x + across, y + down ).mode = in.modes [ i ];

	}

	for ( int32_t i = parts; i < 4; i++ )
		in.modes [ i ] = in.modes [ 0 ];

	if ( of.now.chroma == 0 )
		return;

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( i == 0 || ( parts == 4 && of.now.chroma == 3 ) )
			in.chroma_told [ i ] = static_cast < uint8_t > ( avc_bin ( in.chances, HEVC_CHANCE_CHROMA_MODE ) ? hevc_even_bins ( in, 2 ) : HEVC_CHROMA_AS_LUMA );
		else
			in.chroma_told [ i ] = in.chroma_told [ 0 ];

		in.chroma_modes [ i ] = static_cast < uint8_t > ( hevc_mode_chroma ( of, in.chroma_told [ i ], in.modes [ of.now.chroma == 3 ? i : 0 ] ) );

	}

}

int32_t films::hevc_parts_make ( int32_t kind, const hevc_walk& in, hevc_box* out ) {

	int32_t side = 1 << in.size;
	int32_t cut = kind == 4 || kind == 6 ? side >> 2 : kind == 5 || kind == 7 ? side - ( side >> 2 ) : side >> 1;

	if ( kind == 0 ) {

		out [ 0 ] = hevc_box { in.x, in.y, side, side };
		return 1;

	}

	if ( kind == 3 ) {

		for ( int32_t i = 0; i < 4; i++ )
			out [ i ] = hevc_box { in.x + ( i & 1 ) * cut, in.y + ( i >> 1 ) * cut, cut, cut };

		return 4;

	}

	if ( kind == 1 || kind == 4 || kind == 5 ) {

		out [ 0 ] = hevc_box { in.x, in.y, side, cut };
		out [ 1 ] = hevc_box { in.x, in.y + cut, side, side - cut };

	} else {

		out [ 0 ] = hevc_box { in.x, in.y, cut, side };
		out [ 1 ] = hevc_box { in.x + cut, in.y, side - cut, side };

	}

	return 2;

}

void films::hevc_unit_moved ( hevc_decoder& of, hevc_walk& in, bool skipped, bool& merged ) {

	hevc_box parts [ 4 ];
	int32_t count = hevc_parts_make ( in.part, in, parts );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i > 0 )
			hevc_edges_mark ( of, parts [ i ], parts [ i ].x > in.x ? HEVC_EDGE_LEFT_MOVE : 0, parts [ i ].y > in.y ? HEVC_EDGE_TOP_MOVE : 0 );

		hevc_part_walk ( of, in, parts [ i ], i, skipped, merged );

	}

}

void films::hevc_part_walk ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, int32_t index, bool skipped, bool& merged ) {

	hevc_motion made;

	merged = skipped || avc_bin ( in.chances, HEVC_CHANCE_MERGE );

	if ( merged )
		hevc_merge_guess ( of, in, at, index, hevc_merge_ask ( in ), made );
	else
		hevc_part_told ( of, in, at, index, made );

	stock::list < hevc_motion >& motions = of.pictures [ of.current ].motions;

	for ( int32_t y = 0; y < at.high; y += 4 ) {

		hevc_motion* row = &motions [ ( ( at.y + y ) >> 2 ) * of.across + ( at.x >> 2 ) ];

		for ( int32_t x = 0; x < at.wide >> 2; x++ )
			row [ x ] = made;

	}

	hevc_task& task = hevc_task_add ( of, in, hevc_work::MOVE, at.x, at.y );

	task.mode = static_cast < uint8_t > ( at.wide );
	task.marks = static_cast < uint8_t > ( at.high );

}

void films::hevc_part_told ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, int32_t index, hevc_motion& out ) {

	hevc_move steps [ 2 ];
	bool guesses [ 2 ] = { };
	bool used [ 2 ] = { true, false };
	const hevc_head& head = in.rules->head;

	if ( head.kind == hevc_slice_kind::B ) {

		int32_t depth = hevc_spot_at ( of, in.x, in.y ).depth;

		if ( at.wide + at.high != 12 && avc_bin ( in.chances, HEVC_CHANCE_LISTS + depth ) )
			used [ 1 ] = true;
		else {

			used [ 1 ] = avc_bin ( in.chances, HEVC_CHANCE_LISTS + 4 );
			used [ 0 ] = !used [ 1 ];

		}

	}

	for ( int32_t list = 0; list < 2; list++ ) {

		if ( !used [ list ] )
			continue;

		out.refs [ list ] = static_cast < int8_t > ( head.counts [ list ] > 1 ? hevc_ref_ask ( in, list ) : 0 );

		if ( list == 0 || !head.second_still || !used [ 0 ] )
			steps [ list ] = hevc_step_ask ( in );

		guesses [ list ] = avc_bin ( in.chances, HEVC_CHANCE_GUESS );

	}

	for ( int32_t list = 0; list < 2; list++ ) {

		if ( !used [ list ] )
			continue;

		hevc_move from = hevc_move_guess ( of, in, at, index, list, out.refs [ list ], guesses [ list ] ? 1 : 0 );

		out.moves [ list ].x = static_cast < int16_t > ( from.x + steps [ list ].x );
		out.moves [ list ].y = static_cast < int16_t > ( from.y + steps [ list ].y );

	}

}

void films::hevc_turn_coded ( const hevc_decoder& of, hevc_walk& in, int32_t size, int32_t depth, bool split, const hevc_coded& before, hevc_coded& to ) {

	to = before;

	if ( of.now.chroma == 0 ) {

		to = hevc_coded { };
		return;

	}

	if ( size == 2 && of.now.chroma != 3 )
		return;

	for ( int32_t i = 0; i < 2; i++ ) {

		to.chroma [ i ] = 0;

		if ( before.chroma [ i ] == 0 )
			continue;

		to.chroma [ i ] = avc_bin ( in.chances, HEVC_CHANCE_CODED_CHROMA + depth ) ? 1 : 0;

		if ( of.now.chroma == 2 && ( !split || size == 3 ) && avc_bin ( in.chances, HEVC_CHANCE_CODED_CHROMA + depth ) )
			to.chroma [ i ] |= 2;

	}

}

void films::hevc_turn_walk ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, const hevc_box& base, int32_t size, int32_t depth, int32_t block, const hevc_coded& before ) {

	bool parted = in.part != 0 && depth == 0;
	bool split = size > of.now.turn_big || ( parted && in.inside ) || ( parted && of.now.splits_moved == 0 && size > of.now.turn_small );
	hevc_coded coded;

	if ( in.damaged || in.chances.over )
		return;

	if ( size <= of.now.turn_big && size > of.now.turn_small && depth < in.splits && !( parted && in.inside ) )
		split = avc_bin ( in.chances, HEVC_CHANCE_TURN_SPLIT + 5 - size );

	hevc_turn_coded ( of, in, size, depth, split, before, coded );

	if ( split ) {

		int32_t half = at.wide >> 1;

		for ( int32_t i = 0; i < 4; i++ )
			hevc_turn_walk ( of, in, hevc_box { at.x + ( i & 1 ) * half, at.y + ( i >> 1 ) * half, half, half }, at, size - 1, depth + 1, i, coded );

		return;

	}

	bool chroma = ( size > 2 || of.now.chroma == 3 ) && ( coded.chroma [ 0 ] | coded.chroma [ 1 ] ) != 0;

	coded.luma = !in.inside && depth == 0 && !chroma ? 1 : avc_bin ( in.chances, HEVC_CHANCE_CODED_LUMA + ( depth == 0 ? 1 : 0 ) ) ? 1 : 0;

	if ( depth > 0 )
		hevc_edges_mark ( of, at, HEVC_EDGE_LEFT_TURN, HEVC_EDGE_TOP_TURN );

	hevc_turn_unit ( of, in, at, base, size, block, coded );

}

void films::hevc_turn_unit ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, const hevc_box& base, int32_t size, int32_t block, const hevc_coded& coded ) {

	int32_t half = 1 << ( in.size - 1 );
	int32_t part = in.part != 0 && in.inside ? ( at.y - in.y >= half ? 2 : 0 ) + ( at.x - in.x >= half ? 1 : 0 ) : 0;
	int32_t mode = in.inside ? in.modes [ part ] : -1;
	bool chroma = ( coded.chroma [ 0 ] | coded.chroma [ 1 ] ) != 0;

	if ( coded.luma != 0 || chroma ) {

		if ( of.look.quant_told && !in.quant_known ) {

			in.quant_step = hevc_quant_ask ( in );
			in.quant_known = true;

			int32_t reach = HEVC_DELTA_MOST + 3 * ( of.now.depth - 8 );

			if ( in.quant_step >= reach || in.quant_step < -reach ) {

				in.quant_step = 0;
				in.damaged = true;

			}

			hevc_quant_settle ( of, in );

		}

		if ( in.rules->head.chroma_told && chroma && !in.exact && !in.chroma_known )
			hevc_chroma_ask ( of, in );

	}

	if ( in.inside )
		hevc_task_inside ( of, in, 0, at.x, at.y, size, mode );

	if ( coded.luma != 0 ) {

		for ( int32_t y = 0; y < at.high; y += 4 )
			for ( int32_t x = 0; x < at.wide; x += 4 )
				hevc_spot_at ( of, at.x + x, at.y + y ).marks |= HEVC_SPOT_CODED;

		hevc_levels_read ( of, in, at.x, at.y, size, 0, mode, 0 );

	}

	if ( of.now.chroma == 0 )
		return;

	if ( size > 2 || of.now.chroma == 3 ) {

		bool crossed = of.look.cross && of.now.chroma == 3 && coded.luma != 0 && ( !in.inside || in.chroma_told [ part ] == HEVC_CHROMA_AS_LUMA );

		hevc_turn_chroma ( of, in, at, of.now.chroma == 3 ? size : size - 1, part, coded, crossed );

	} else if ( block == 3 )
		hevc_turn_chroma ( of, in, base, 2, 0, coded, false );

}

void films::hevc_turn_chroma ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, int32_t size, int32_t part, const hevc_coded& coded, bool crossed ) {

	int32_t x = at.x >> of.shift_across;
	int32_t y = at.y >> of.shift_down;
	int32_t mode = in.inside ? in.chroma_modes [ part ] : -1;

	for ( int32_t plane = 1; plane < 3; plane++ ) {

		int32_t scale = crossed ? hevc_cross_ask ( in, plane - 1 ) : 0;

		for ( int32_t i = 0; i < ( of.now.chroma == 2 ? 2 : 1 ); i++ ) {

			int32_t down = y + ( i << size );

			if ( in.inside )
				hevc_task_inside ( of, in, plane, x, down, size, mode );

			if ( ( coded.chroma [ plane - 1 ] >> i ) & 1 )
				hevc_levels_read ( of, in, x, down, size, plane, mode, scale );
			else if ( scale != 0 ) {

				hevc_task& made = hevc_task_add ( of, in, hevc_work::CHANGE, x, down );

				made.plane = static_cast < uint8_t > ( plane );
				made.size = static_cast < uint8_t > ( size );
				made.scale = static_cast < int8_t > ( scale );

			}

		}

	}

}