#include "code/compile/back/registers/ranges/ranges.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"

void code::ranges_graph ( register_state& s ) {

	const machine_function& f = *s.into;

	s.graph.successors.resize ( f.blocks.count ( ) );

	for ( int32_t b = 0; b < f.blocks.count ( ); b++ ) {

		stock::list < int32_t >& next = s.graph.successors [ b ];
		machine_op last = machine_op::NOP;

		for ( const machine_instruction& one : f.blocks [ b ].code ) {

			last = one.op;

			if ( ( one.op == machine_op::JCC || one.op == machine_op::JMP ) && !next.has ( one.target ) )
				next.push ( one.target );

			if ( one.op == machine_op::CALL && one.unwind >= 0 && !next.has ( one.unwind ) )
				next.push ( one.unwind );

		}

		if ( last != machine_op::JMP && last != machine_op::RET && last != machine_op::UD2 && b + 1 < f.blocks.count ( ) && !next.has ( b + 1 ) )
			next.push ( b + 1 );

	}

	graph_order ( s.graph, 0 );
	s.heat.fill ( f.blocks.count ( ), 1.0 );
	s.loops.of.fill ( f.blocks.count ( ), -1 );

	if ( s.brief )
		return;

	graph_dominators ( s.graph, 0 );
	graph_loops ( s.graph, s.loops );
	ranges_heat ( s );

}

void code::ranges_heat ( register_state& s ) {

	const machine_function& f = *s.into;
	stock::list < uint8_t > landing;

	landing.fill ( f.blocks.count ( ), 0 );

	for ( const machine_block& block : f.blocks )
		for ( const machine_instruction& one : block.code )
			if ( one.op == machine_op::CALL && one.unwind >= 0 )
				landing [ one.unwind ] = 1;

	for ( int32_t block : s.graph.order ) {

		bool reached = s.graph.number [ block ] == 0;

		for ( int32_t before : s.graph.predecessors [ block ] )
			reached = reached || ( s.graph.number [ before ] < s.graph.number [ block ] && !landing [ before ] );

		if ( !reached )
			landing [ block ] = 1;

		for ( int32_t i = stock::min ( graph_depth ( s.loops, block ), RANGES_DEEPEST ); i > 0; i-- )
			s.heat [ block ] *= RANGES_PER_LOOP;

		if ( landing [ block ] )
			s.heat [ block ] *= RANGES_LANDING;

	}

}

void code::ranges_crossing ( register_state& s ) {

	const machine_function& f = *s.into;
	int32_t blocks = f.blocks.count ( );
	int32_t count = 0;
	stock::list < int32_t > made_in;
	stock::list < register_spot > used;
	stock::list < register_spot > written;
	register_accesses access;

	s.crossing.fill ( f.classes.count ( ), -1 );
	made_in.fill ( f.classes.count ( ), -1 );

	for ( int32_t b = 0; b < blocks; b++ ) {

		for ( const machine_instruction& one : f.blocks [ b ].code ) {

			accesses_of ( one, access );

			for ( int32_t i = 0; i < access.read_count; i++ ) {

				int32_t v = access.reads [ i ] - MACHINE_FIRST_VIRTUAL;

				if ( v < 0 || made_in [ v ] == b )
					continue;

				if ( s.crossing [ v ] < 0 )
					s.crossing [ v ] = count++;

				used.push ( { b, v } );

			}

			for ( int32_t i = 0; i < access.write_count; i++ ) {

				int32_t v = access.writes [ i ] - MACHINE_FIRST_VIRTUAL;

				if ( v < 0 || made_in [ v ] == b )
					continue;

				made_in [ v ] = b;
				written.push ( { b, v } );

			}

		}

	}

	stock::list < uint64_t > defined;

	s.words = ( count + 63 ) / 64;
	s.entering.fill ( blocks * s.words, 0 );
	s.leaving.fill ( blocks * s.words, 0 );
	defined.fill ( blocks * s.words, 0 );

	for ( const register_spot& one : used )
		s.entering [ one.block * s.words + s.crossing [ one.value ] / 64 ] |= 1ull << ( s.crossing [ one.value ] % 64 );

	for ( const register_spot& one : written )
		if ( s.crossing [ one.value ] >= 0 )
			defined [ one.block * s.words + s.crossing [ one.value ] / 64 ] |= 1ull << ( s.crossing [ one.value ] % 64 );

	ranges_flow ( s, defined );

}

void code::ranges_flow ( register_state& s, const stock::list < uint64_t >& defined ) {

	bool changed = s.words > 0;

	while ( changed ) {

		changed = false;

		for ( int32_t i = s.graph.order.count ( ) - 1; i >= 0; i-- ) {

			int32_t block = s.graph.order [ i ];
			uint64_t* leaving = &s.leaving [ block * s.words ];
			uint64_t* entering = &s.entering [ block * s.words ];

			for ( int32_t next : s.graph.successors [ block ] )
				for ( int32_t w = 0; w < s.words; w++ )
					leaving [ w ] |= s.entering [ next * s.words + w ];

			for ( int32_t w = 0; w < s.words; w++ ) {

				uint64_t added = leaving [ w ] & ~defined [ block * s.words + w ] & ~entering [ w ];

				entering [ w ] |= added;
				changed = changed || added != 0;

			}

		}

	}

}

void code::ranges_add ( register_state& s, int32_t reg, int32_t start, int32_t end ) {

	if ( !machine_is_virtual ( reg ) )
		return ranges_mark ( &s.taken [ reg * s.stretch ], start, end );

	int32_t& first = s.first_span [ reg - MACHINE_FIRST_VIRTUAL ];

	if ( first >= 0 && s.spans [ first ].start == end + 1 ) {

		s.spans [ first ].start = start;

		return;

	}

	s.spans.push ( { start, end, first } );
	first = s.spans.count ( ) - 1;

}

void code::ranges_weigh ( register_state& s, const machine_instruction& one, const register_accesses& access, double heat ) {

	for ( int32_t i = 0; i < access.read_count; i++ )
		if ( machine_is_virtual ( access.reads [ i ] ) )
			s.wishes [ access.reads [ i ] - MACHINE_FIRST_VIRTUAL ].heat += heat;

	for ( int32_t i = 0; i < access.write_count; i++ )
		if ( machine_is_virtual ( access.writes [ i ] ) )
			s.wishes [ access.writes [ i ] - MACHINE_FIRST_VIRTUAL ].heat += heat;

	if ( !accesses_is_copy ( one ) || machine_is_virtual ( one.a.reg ) == machine_is_virtual ( one.b.reg ) )
		return;

	if ( machine_is_virtual ( one.a.reg ) )
		ranges_hint ( s.wishes [ one.a.reg - MACHINE_FIRST_VIRTUAL ], one.b.reg, heat );
	else
		ranges_hint ( s.wishes [ one.b.reg - MACHINE_FIRST_VIRTUAL ], one.a.reg, heat );

}

void code::ranges_hint ( register_wish& wish, int32_t hint, double heat ) {

	if ( heat < wish.hint_heat )
		return;

	wish.hint = hint;
	wish.hint_heat = heat;

}

void code::ranges_trace ( register_state& s ) {

	machine_function& f = *s.into;
	int32_t registers = MACHINE_FIRST_VIRTUAL + f.classes.count ( );
	int32_t position = 0;
	stock::list < int32_t > open;
	stock::list < int32_t > crossing;
	register_accesses access;

	s.block_start.clear ( );
	s.block_end.clear ( );
	s.spans.clear ( );
	s.first_span.fill ( f.classes.count ( ), -1 );
	s.wishes.clear ( );
	s.wishes.resize ( f.classes.count ( ) );
	open.fill ( registers, -1 );
	crossing.fill ( s.words * 64, -1 );

	for ( int32_t v = 0; v < f.classes.count ( ); v++ )
		if ( s.crossing [ v ] >= 0 )
			crossing [ s.crossing [ v ] ] = v + MACHINE_FIRST_VIRTUAL;

	for ( const machine_block& block : f.blocks ) {

		s.block_start.push ( position );
		position += block.code.count ( ) * 2;
		s.block_end.push ( position - 1 );

	}

	f.saved = 0;
	s.stretch = position / 64 + 1;
	s.taken.fill ( MACHINE_FIRST_VIRTUAL * s.stretch, 0 );

	for ( int32_t b = f.blocks.count ( ) - 1; b >= 0; b-- ) {

		const stock::list < machine_instruction >& code = f.blocks [ b ].code;

		if ( code.empty ( ) )
			continue;

		for ( int32_t w = 0; w < s.words; w++ )
			for ( uint64_t left = s.leaving [ b * s.words + w ]; left != 0; left &= left - 1 )
				if ( int32_t reg = crossing [ w * 64 + stock::trailing_zeros ( left ) ]; reg >= 0 )
					open [ reg ] = s.block_end [ b ];

		for ( int32_t i = code.count ( ) - 1; i >= 0; i-- ) {

			int32_t at = s.block_start [ b ] + i * 2;

			accesses_of ( code [ i ], access );
			ranges_weigh ( s, code [ i ], access, s.heat [ b ] );

			for ( int32_t k = 0; k < access.write_count; k++ ) {

				int32_t reg = access.writes [ k ];

				ranges_add ( s, reg, at + 1, stock::max ( open [ reg ], at + 1 ) );
				open [ reg ] = -1;

				if ( !machine_is_virtual ( reg ) && ( f.rules.saved & ( 1u << reg ) ) )
					f.saved |= 1u << reg;

			}

			for ( int32_t k = 0; k < access.read_count; k++ )
				if ( open [ access.reads [ k ] ] < 0 )
					open [ access.reads [ k ] ] = at;

		}

		for ( int32_t w = 0; w < s.words; w++ ) {

			for ( uint64_t left = s.entering [ b * s.words + w ]; left != 0; left &= left - 1 ) {

				int32_t reg = crossing [ w * 64 + stock::trailing_zeros ( left ) ];

				if ( reg < 0 )
					continue;

				ranges_add ( s, reg, s.block_start [ b ], open [ reg ] );
				open [ reg ] = -1;

			}

		}

		for ( int32_t reg = 0; reg < MACHINE_FIRST_VIRTUAL; reg++ ) {

			if ( open [ reg ] >= 0 )
				ranges_add ( s, reg, s.block_start [ b ], open [ reg ] );

			open [ reg ] = -1;

		}

	}

	if ( f.exception_slot >= 0 )
		ranges_mark ( &s.taken [ MACHINE_RBP * s.stretch ], 0, s.stretch * 64 - 1 );

}

bool code::ranges_live ( const register_state& s, const stock::list < uint64_t >& bits, int32_t block, int32_t value ) {

	int32_t at = s.crossing [ value ];

	return at >= 0 && ( bits [ block * s.words + at / 64 ] & ( 1ull << ( at % 64 ) ) ) != 0;

}

void code::ranges_mark ( uint64_t* bits, int32_t start, int32_t end ) {

	for ( int32_t w = start / 64; w <= end / 64; w++ ) {

		uint64_t from = w == start / 64 ? ~0ull << ( start % 64 ) : ~0ull;
		uint64_t to = w == end / 64 ? ~0ull >> ( 63 - end % 64 ) : ~0ull;

		bits [ w ] |= from & to;

	}

}

bool code::ranges_marked ( const uint64_t* bits, int32_t start, int32_t end ) {

	for ( int32_t w = start / 64; w <= end / 64; w++ ) {

		uint64_t from = w == start / 64 ? ~0ull << ( start % 64 ) : ~0ull;
		uint64_t to = w == end / 64 ? ~0ull >> ( 63 - end % 64 ) : ~0ull;

		if ( bits [ w ] & from & to )
			return true;

	}

	return false;

}