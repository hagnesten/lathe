#include "code/compile/middle/deciding/deciding.h"

int32_t code::deciding_end ( const ir_function& from, const stock::list < stock::list < int32_t > >& predecessors, int32_t side ) {

	const ir_instruction& first = from.values [ from.blocks [ side ].code [ 0 ] ];

	return first.op == ir_op::JUMP && predecessors [ side ].count ( ) == 1 ? static_cast < int32_t > ( first.number ) : side;

}

bool code::deciding_fits ( const ir_function& from, int32_t next, int32_t by_yes, int32_t by_no ) {

	int32_t chosen = 0;

	for ( int32_t at : from.blocks [ next ].code ) {

		const ir_instruction& phi = from.values [ at ];

		if ( phi.op != ir_op::PHI || ir_phi_value ( from, phi, by_yes ) == ir_phi_value ( from, phi, by_no ) )
			continue;

		if ( ( phi.type != ir_type::I32 && phi.type != ir_type::I64 ) || ++chosen > DECIDING_MOST )
			return false;

	}

	return true;

}

void code::deciding_join ( ir_function& into, int32_t block, int32_t next, int32_t by_yes, int32_t by_no ) {

	const ir_instruction last = into.values [ into.blocks [ block ].code.back ( ) ];

	into.current = block;
	into.place = last.place;
	into.blocks [ block ].code.pop ( );

	for ( int32_t at : into.blocks [ next ].code ) {

		const ir_instruction phi = into.values [ at ];

		if ( phi.op != ir_op::PHI )
			continue;

		int32_t yes = ir_phi_value ( into, phi, by_yes );
		int32_t no = ir_phi_value ( into, phi, by_no );
		int32_t chosen = yes == no ? yes : ir_add ( into, ir_op::SELECT, phi.type, last.a, yes, no );
		int32_t kept = 0;

		for ( int32_t i = 0; i < phi.count; i++ ) {

			int32_t before = into.operands [ phi.first + i * 2 ];

			if ( before == by_no )
				continue;

			into.operands [ phi.first + kept * 2 + 1 ] = before == by_yes ? chosen : into.operands [ phi.first + i * 2 + 1 ];
			into.operands [ phi.first + kept * 2 ] = before == by_yes ? block : before;
			kept++;

		}

		into.values [ at ].count = kept;

	}

	ir_jump ( into, next );

	deciding_drop ( into, block, by_yes );
	deciding_drop ( into, block, by_no );

}

void code::deciding_drop ( ir_function& into, int32_t block, int32_t side ) {

	if ( side == block )
		return;

	into.blocks [ side ].alive = false;
	into.blocks [ side ].code.clear ( );

}

bool code::deciding_run ( ir_function& into ) {

	stock::list < stock::list < int32_t > > predecessors;
	bool changed = false;

	ir_predecessors ( into, predecessors );

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

		if ( !into.blocks [ b ].alive )
			continue;

		const ir_instruction& last = into.values [ into.blocks [ b ].code.back ( ) ];

		if ( last.op != ir_op::BRANCH || last.number == last.extra || into.values [ last.a ].op == ir_op::FEQ || into.values [ last.a ].op == ir_op::FNE )
			continue;

		int32_t yes = static_cast < int32_t > ( last.number );
		int32_t no = static_cast < int32_t > ( last.extra );
		int32_t next = deciding_end ( into, predecessors, yes );
		int32_t by_yes = next == yes ? b : yes;
		int32_t by_no = next == no ? b : no;

		if ( next == b || ( by_no == no && deciding_end ( into, predecessors, no ) != next ) || !deciding_fits ( into, next, by_yes, by_no ) )
			continue;

		deciding_join ( into, b, next, by_yes, by_no );
		changed = true;

	}

	return changed;

}