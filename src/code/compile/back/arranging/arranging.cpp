#include "code/compile/back/arranging/arranging.h"

void code::arranging_run ( machine_function& into ) {

	arranging_state s;

	s.into = &into;
	arranging_close ( into );
	arranging_shorten ( into );
	arranging_study ( s );
	arranging_turn ( s );
	arranging_study ( s );
	arranging_choose ( s );
	arranging_move ( s );

}

void code::arranging_close ( machine_function& into ) {

	for ( int32_t b = 0; b + 1 < into.blocks.count ( ); b++ ) {

		stock::list < machine_instruction >& code = into.blocks [ b ].code;

		if ( !code.empty ( ) && machine_ends ( code.back ( ).op ) )
			continue;

		machine_instruction& jump = code.emplace ( );

		jump.op = machine_op::JMP;
		jump.target = b + 1;

	}

}

void code::arranging_shorten ( machine_function& into ) {

	for ( machine_block& block : into.blocks ) {

		for ( machine_instruction& one : block.code ) {

			if ( !machine_jumps ( one.op ) )
				continue;

			for ( int32_t i = 0; i < ARRANGING_MOST_JUMPS; i++ ) {

				const stock::list < machine_instruction >& next = into.blocks [ one.target ].code;

				if ( next.count ( ) != 1 || next [ 0 ].op != machine_op::JMP )
					break;

				one.target = next [ 0 ].target;

			}

		}

		int32_t last = block.code.count ( ) - 1;

		if ( last > 0 && block.code [ last ].op == machine_op::JMP && block.code [ last - 1 ].op == machine_op::JCC && block.code [ last - 1 ].target == block.code [ last ].target )
			block.code.remove ( last - 1 );

	}

}

void code::arranging_study ( arranging_state& s ) {

	int32_t count = s.into->blocks.count ( );

	s.graph.successors.clear ( );
	s.graph.successors.resize ( count );

	for ( int32_t b = 0; b < count; b++ )
		machine_successors ( *s.into, b, s.graph.successors [ b ] );

	graph_order ( s.graph, 0 );
	graph_dominators ( s.graph, 0 );

}

bool code::arranging_repeats ( const machine_block& block ) {

	int32_t count = block.code.count ( );

	if ( count < 2 || count > ARRANGING_MOST_REPEATED || block.code [ count - 2 ].op != machine_op::JCC || block.code [ count - 1 ].op != machine_op::JMP )
		return false;

	for ( const machine_instruction& one : block.code )
		if ( one.op == machine_op::CALL || one.op == machine_op::RAW || one.unwind >= 0 )
			return false;

	return true;

}

void code::arranging_turn ( arranging_state& s ) {

	for ( int32_t b = 0; b < s.into->blocks.count ( ); b++ ) {

		stock::list < machine_instruction >& code = s.into->blocks [ b ].code;

		if ( code.empty ( ) || code.back ( ).op != machine_op::JMP )
			continue;

		int32_t header = code.back ( ).target;

		if ( header == b || !graph_dominates ( s.graph, header, b ) || !arranging_repeats ( s.into->blocks [ header ] ) )
			continue;

		code.pop ( );
		code.add ( s.into->blocks [ header ].code.data ( ), s.into->blocks [ header ].code.count ( ) );

	}

}

void code::arranging_choose ( arranging_state& s ) {

	int32_t count = s.into->blocks.count ( );

	graph_loops ( s.graph, s.loops );
	s.waiting.fill ( count, 0 );
	s.place.fill ( count, -1 );
	s.cursor.fill ( s.loops.loops.count ( ) + 1, 0 );

	for ( int32_t b = 0; b < count; b++ )
		for ( int32_t before : s.graph.predecessors [ b ] )
			s.waiting [ b ] += s.graph.number [ before ] >= 0 && !graph_dominates ( s.graph, b, before ) ? 1 : 0;

	for ( int32_t b = 0; b >= 0; b = arranging_next ( s, b ) ) {

		s.place [ b ] = s.order.count ( );
		s.order.push ( b );

		for ( int32_t next : s.graph.successors [ b ] )
			s.waiting [ next ]--;

	}

}

int32_t code::arranging_next ( arranging_state& s, int32_t block ) {

	const machine_block& from = s.into->blocks [ block ];

	for ( int32_t loop = s.loops.of [ block ]; ; loop = s.loops.loops [ loop ].parent ) {

		auto fits = [ & ] ( int32_t next ) { return s.place [ next ] < 0 && s.graph.number [ next ] >= 0 && ( loop < 0 || graph_holds ( s.loops, loop, next ) ); };

		int32_t best = -1;

		for ( const machine_instruction& one : from.code )
			if ( machine_jumps ( one.op ) && fits ( one.target ) && s.waiting [ one.target ] <= 0 && ( best < 0 || one.target < best ) )
				best = one.target;

		if ( best >= 0 )
			return best;

		for ( int32_t& at = s.cursor [ loop + 1 ]; at < s.into->blocks.count ( ); at++ )
			if ( fits ( at ) )
				return at;

		if ( loop < 0 )
			return -1;

	}

}

void code::arranging_move ( arranging_state& s ) {

	stock::list < machine_block > made;

	made.reserve ( s.order.count ( ) );

	for ( int32_t b : s.order )
		made.push ( stock::move ( s.into->blocks [ b ] ) );

	for ( int32_t b = 0; b < made.count ( ); b++ ) {

		stock::list < machine_instruction >& code = made [ b ].code;

		for ( machine_instruction& one : code ) {

			if ( machine_jumps ( one.op ) )
				one.target = s.place [ one.target ];

			if ( one.unwind >= 0 )
				one.unwind = s.place [ one.unwind ];

		}

		int32_t last = code.count ( ) - 1;

		if ( last < 1 || code [ last ].op != machine_op::JMP || code [ last - 1 ].op != machine_op::JCC || code [ last - 1 ].target != b + 1 )
			continue;

		code [ last - 1 ].condition = machine_negate ( code [ last - 1 ].condition );
		code [ last - 1 ].target = code [ last ].target;
		code [ last ].target = b + 1;

	}

	s.into->blocks = stock::move ( made );

}