#include "sim/voxels/parting/parting.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/scalar/scalar.h"

int32_t sim::parting_root ( part_work& of, int32_t run ) {

	while ( of.runs [ run ].root != run ) {

		of.runs [ run ].root = of.runs [ of.runs [ run ].root ].root;
		run = of.runs [ run ].root;

	}

	return run;

}

void sim::parting_join ( part_work& of, int32_t a, int32_t b ) {

	a = parting_root ( of, a );
	b = parting_root ( of, b );
	of.runs [ stock::max ( a, b ) ].root = stock::min ( a, b );

}

void sim::parting_gather ( const chunk_grid& of, int32_t slot, part_work& out ) {

	const chunk* held = chunks_stored ( of, slot );

	out.firsts.push ( held ? out.rows.count ( ) : -1 - out.runs.count ( ) );

	if ( !held ) {

		if ( of.table [ slot ] )
			out.runs.push ( { slot, PARTING_EVERY, CHUNKS_ROW_FULL, out.runs.count ( ) } );

		return;

	}

	for ( int32_t row = 0; row < CHUNKS_ROWS; row++ ) {

		uint32_t left = held->rows [ row ];

		out.rows.push ( out.runs.count ( ) );

		while ( left ) {

			uint32_t start = left & ( ~left + 1 );
			uint32_t mask = left & ~( left + start );

			out.runs.push ( { slot, row, mask, out.runs.count ( ) } );
			left &= ~mask;

		}

	}

	out.rows.push ( out.runs.count ( ) );

}

sim::part_span sim::parting_row ( const part_work& of, int32_t slot, int32_t row ) {

	int32_t first = of.firsts [ slot ];

	if ( first >= 0 )
		return { of.rows [ first + row ], of.rows [ first + row + 1 ] };

	first = -1 - first;

	return { first, first < of.runs.count ( ) && of.runs [ first ].slot == slot ? first + 1 : first };

}

void sim::parting_touch ( part_work& of, int32_t slot, int32_t row, int32_t other, int32_t other_row ) {

	part_span mine = parting_row ( of, slot, row );
	part_span near = parting_row ( of, other, other_row );

	for ( int32_t a = mine.from; a < mine.to; a++ )
		for ( int32_t b = near.from; b < near.to; b++ )
			if ( of.runs [ a ].mask & of.runs [ b ].mask )
				parting_join ( of, a, b );

}

void sim::parting_beside ( part_work& of, int32_t slot, int32_t row, int32_t other ) {

	part_span mine = parting_row ( of, slot, row );
	part_span near = parting_row ( of, other, row );

	if ( mine.from < mine.to && near.from < near.to && of.runs [ mine.to - 1 ].mask & 1u << ( CHUNKS_SIDE - 1 ) && of.runs [ near.from ].mask & 1u )
		parting_join ( of, mine.to - 1, near.from );

}

uint32_t sim::parting_hold ( const chunk_grid& of, int32_t slot, int32_t row, uint32_t mask ) {

	const int32_t last = CHUNKS_SIDE - 1;
	int32_t x = slot % of.head->across;
	int32_t z = slot / of.head->across % of.head->deep;
	int32_t y = slot / of.head->across / of.head->deep;
	int32_t up = row / CHUNKS_SIDE;
	int32_t deep = row % CHUNKS_SIDE;
	bool every = row == PARTING_EVERY;
	uint32_t made = 0;

	made |= x == 0 && mask & 1u ? PARTING_LEFT : 0;
	made |= x == of.head->across - 1 && mask & 1u << last ? PARTING_RIGHT : 0;
	made |= y == 0 && ( every || up == 0 ) ? PARTING_BOTTOM : 0;
	made |= y == of.head->up - 1 && ( every || up == last ) ? PARTING_TOP : 0;
	made |= z == 0 && ( every || deep == 0 ) ? PARTING_BACK : 0;
	made |= z == of.head->deep - 1 && ( every || deep == last ) ? PARTING_FRONT : 0;

	return made;

}

void sim::parting_find ( const chunk_grid& of, uint32_t hold, part_work& out ) {

	const int32_t last = CHUNKS_SIDE - 1;
	stock::list < int32_t > places;

	out.runs.clear ( );
	out.firsts.clear ( );
	out.rows.clear ( );
	out.pieces.clear ( );

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ )
		parting_gather ( of, slot, out );

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ ) {

		int32_t x = slot % of.head->across;
		int32_t z = slot / of.head->across % of.head->deep;
		int32_t y = slot / of.head->across / of.head->deep;

		if ( out.firsts [ slot ] >= 0 ) {

			for ( int32_t row = 0; row < CHUNKS_ROWS; row++ ) {

				if ( row % CHUNKS_SIDE < last )
					parting_touch ( out, slot, row, slot, row + 1 );

				if ( row / CHUNKS_SIDE < last )
					parting_touch ( out, slot, row, slot, row + CHUNKS_SIDE );

			}

		}

		for ( int32_t row = 0; row < CHUNKS_ROWS && x + 1 < of.head->across; row++ )
			parting_beside ( out, slot, row, slot + 1 );

		for ( int32_t i = 0; i < CHUNKS_SIDE; i++ ) {

			if ( z + 1 < of.head->deep )
				parting_touch ( out, slot, i * CHUNKS_SIDE + last, slot + of.head->across, i * CHUNKS_SIDE );

			if ( y + 1 < of.head->up )
				parting_touch ( out, slot, last * CHUNKS_SIDE + i, slot + of.head->across * of.head->deep, i );

		}

	}

	places.resize ( out.runs.count ( ) );

	for ( int32_t i = 0; i < out.runs.count ( ); i++ ) {

		int32_t root = parting_root ( out, i );
		const part_run run = out.runs [ i ];

		out.runs [ i ].root = root;

		if ( root == i ) {

			part_piece made;

			made.root = i;
			made.low = { of.head->across * CHUNKS_SIDE, of.head->up * CHUNKS_SIDE, of.head->deep * CHUNKS_SIDE };
			made.high = { -1, -1, -1 };
			places [ i ] = out.pieces.count ( );
			out.pieces.push ( made );

		}

		part_piece& piece = out.pieces [ places [ root ] ];
		bool every = run.row == PARTING_EVERY;
		int32_t x = run.slot % of.head->across * CHUNKS_SIDE;
		int32_t z = run.slot / of.head->across % of.head->deep * CHUNKS_SIDE + ( every ? 0 : run.row % CHUNKS_SIDE );
		int32_t y = run.slot / of.head->across / of.head->deep * CHUNKS_SIDE + ( every ? 0 : run.row / CHUNKS_SIDE );
		int32_t wide = stock::bit_count ( run.mask );
		int32_t from = x + stock::trailing_zeros ( run.mask );
		int32_t more = every ? last : 0;

		piece.count += every ? CHUNKS_CELLS : wide;
		piece.held = piece.held || ( parting_hold ( of, run.slot, run.row, run.mask ) & hold );
		piece.low = { stock::min ( piece.low.x, from ), stock::min ( piece.low.y, y ), stock::min ( piece.low.z, z ) };
		piece.high = { stock::max ( piece.high.x, from + wide - 1 ), stock::max ( piece.high.y, y + more ), stock::max ( piece.high.z, z + more ) };

	}

}

bool sim::parting_take ( chunk_grid& of, part_work& work, const part_piece& piece, stock::list < uint8_t >& made, chunk_place& corner ) {

	chunk_grid grid;
	int32_t across = ( piece.high.x - piece.low.x + CHUNKS_SIDE ) / CHUNKS_SIDE;
	int32_t up = ( piece.high.y - piece.low.y + CHUNKS_SIDE ) / CHUNKS_SIDE;
	int32_t deep = ( piece.high.z - piece.low.z + CHUNKS_SIDE ) / CHUNKS_SIDE;

	if ( !chunks_clear ( made, across, up, deep, across * up * deep ) || !chunks_open ( made.data ( ), made.count ( ), grid ) )
		return false;

	corner = piece.low;

	for ( const part_run& run : work.runs ) {

		if ( run.root != piece.root )
			continue;

		int32_t x = run.slot % of.head->across * CHUNKS_SIDE;
		int32_t z = run.slot / of.head->across % of.head->deep * CHUNKS_SIDE;
		int32_t y = run.slot / of.head->across / of.head->deep * CHUNKS_SIDE;
		int32_t first = run.row == PARTING_EVERY ? 0 : run.row;
		int32_t past = run.row == PARTING_EVERY ? CHUNKS_ROWS : run.row + 1;

		for ( int32_t row = first; row < past; row++ ) {

			for ( int32_t i = 0; i < CHUNKS_SIDE; i++ ) {

				if ( !( run.mask & 1u << i ) )
					continue;

				int32_t cx = x + i;
				int32_t cy = y + row / CHUNKS_SIDE;
				int32_t cz = z + row % CHUNKS_SIDE;

				chunks_set ( grid, cx - corner.x, cy - corner.y, cz - corner.z, chunks_kind ( of, cx, cy, cz ) );

			}

		}

	}

	stock::list < uint8_t > runs;

	chunks_write ( grid, runs );
	parting_drop ( of, work, piece );

	return chunks_read ( runs.data ( ), runs.count ( ), made );

}

void sim::parting_drop ( chunk_grid& of, part_work& work, const part_piece& piece ) {

	for ( const part_run& run : work.runs ) {

		if ( run.root != piece.root )
			continue;

		if ( run.row == PARTING_EVERY ) {

			of.table [ run.slot ] = 0;
			of.head->solid -= CHUNKS_CELLS;

			continue;

		}

		chunk* held = chunks_unpack ( of, run.slot );

		for ( int32_t i = 0; held && i < CHUNKS_SIDE; i++ )
			if ( run.mask & 1u << i )
				chunks_put ( of, *held, run.row * CHUNKS_SIDE + i, 0 );

	}

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ )
		chunks_settle ( of, slot );

	of.head->changes++;

}