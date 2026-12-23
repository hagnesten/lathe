#include "code/compile/middle/deciding/deciding.h"

int32_t code::deciding_end ( const ir_function& from, const stock::list < stock::list < int32_t > >& predecessors, int32_t side ) {

	const ir_instruction& first = from.values [ from.blocks [ side ].code [ 0 ] ];

	return first.op == ir_op::JUMP && predecessors [ side ].count ( ) == 1 ? static_cast < int32_t > ( first.number ) : side;

}

bool code::deciding_same ( const ir_function& from, int32_t a, int32_t b ) {

	const ir_instruction& one = from.values [ a ];
	const ir_instruction& other = from.values [ b ];

	return a == b || ( one.op == ir_op::CONSTANT && other.op == ir_op::CONSTANT && one.type == other.type && one.number == other.number );

}

code::ir_op code::deciding_op ( const ir_function& from, int32_t condition, ir_type type, int32_t yes, int32_t no ) {

	const ir_instruction& asked = from.values [ condition ];

	if ( type == ir_type::I32 || type == ir_type::I64 )
		return ir_op::SELECT;

	if ( ( type != ir_type::F32 && type != ir_type::F64 ) || ( asked.op != ir_op::FLT && asked.op != ir_op::FGT ) )
		return ir_op::NOP;

	if ( deciding_same ( from, yes, asked.a ) && deciding_same ( from, no, asked.b ) )
		return asked.op == ir_op::FLT ? ir_op::FLEAST : ir_op::FMOST;

	if ( deciding_same ( from, yes, asked.b ) && deciding_same ( from, no, asked.a ) )
		return asked.op == ir_op::FLT ? ir_op::FMOST : ir_op::FLEAST;

	return ir_op::NOP;

}

bool code::deciding_fits ( const ir_function& from, int32_t condition, int32_t next, int32_t by_yes, int32_t by_no ) {

	int32_t chosen = 0;

	for ( int32_t at : from.blocks [ next ].code ) {

		const ir_instruction& phi = from.values [ at ];

		if ( phi.op != ir_op::PHI )
			continue;

		int32_t yes = ir_phi_value ( from, phi, by_yes );
		int32_t no = ir_phi_value ( from, phi, by_no );

		if ( yes == no )
			continue;

		if ( deciding_op ( from, condition, phi.type, yes, no ) == ir_op::NOP || ++chosen > DECIDING_MOST )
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
		int32_t chosen = yes;

		if ( yes != no ) {

			ir_op op = deciding_op ( into, last.a, phi.type, yes, no );

			chosen = op == ir_op::SELECT ? ir_add ( into, op, phi.type, last.a, yes, no ) : ir_add ( into, op, phi.type, yes, no );

		}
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

		if ( next == b || ( by_no == no && deciding_end ( into, predecessors, no ) != next ) || !deciding_fits ( into, last.a, next, by_yes, by_no ) )
			continue;

		deciding_join ( into, b, next, by_yes, by_no );
		changed = true;

	}

	return changed;

}

int32_t code::deciding_held ( const ir_function& from, const stock::list < int32_t >& reads, int32_t address, ir_type type ) {

	for ( int32_t read : reads )
		if ( from.values [ read ].a == address && from.values [ read ].type == type )
			return read;

	return -1;

}

bool code::deciding_reads ( ir_function& into ) {

	stock::list < int32_t > reads;
	bool changed = false;

	for ( const ir_block& block : into.blocks ) {

		reads.clear ( );

		for ( int32_t at : block.code ) {

			ir_instruction& one = into.values [ at ];

			if ( ir_has_effect ( one.op ) )
				reads.clear ( );

			if ( one.op != ir_op::LOAD || ( one.flags & IR_VOLATILE ) )
				continue;

			const ir_instruction& address = into.values [ one.a ];
			int32_t yes = address.op == ir_op::SELECT ? deciding_held ( into, reads, address.b, one.type ) : -1;
			int32_t no = yes >= 0 ? deciding_held ( into, reads, address.c, one.type ) : -1;
			ir_op op = no >= 0 ? deciding_op ( into, address.a, one.type, yes, no ) : ir_op::NOP;

			if ( op == ir_op::NOP ) {

				reads.push ( at );

				continue;

			}

			one.op = op;
			one.number = 0;
			one.a = op == ir_op::SELECT ? address.a : yes;
			one.b = op == ir_op::SELECT ? yes : no;
			one.c = op == ir_op::SELECT ? no : -1;
			changed = true;

		}

	}

	return changed;

}