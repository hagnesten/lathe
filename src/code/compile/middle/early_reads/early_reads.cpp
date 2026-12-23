#include "code/compile/middle/early_reads/early_reads.h"
#include "code/compile/middle/ssa/ssa.h"

bool code::early_reads_run ( ir_function& into ) {

	stock::list < stock::list < int32_t > > predecessors;
	stock::list < int32_t > uses;
	bool moved = false;

	ssa_uses ( into, uses );
	ir_predecessors ( into, predecessors );

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ )
		moved = ( into.blocks [ b ].alive && early_reads_block ( into, uses, predecessors, b ) ) || moved;

	return moved;

}

bool code::early_reads_block ( ir_function& into, const stock::list < int32_t >& uses, const stock::list < stock::list < int32_t > >& predecessors, int32_t block ) {

	stock::list < int32_t > reads;
	stock::list < int32_t > ready;

	for ( int32_t at : into.blocks [ block ].code ) {

		const ir_instruction& one = into.values [ at ];

		if ( ir_has_effect ( one.op ) || ( one.flags & IR_VOLATILE ) )
			break;

		if ( one.op == ir_op::LOAD && into.values [ one.a ].op == ir_op::PHI && early_reads_follows ( into, predecessors, into.values [ one.a ].block, block ) )
			reads.push ( at );

	}

	for ( int32_t read : reads ) {

		int32_t address = into.values [ read ].a;
		int32_t count = 0;

		for ( int32_t other : reads )
			count += into.values [ other ].a == address ? 1 : 0;

		if ( count == uses [ address ] && early_reads_fits ( into, address ) )
			ready.push ( read );

	}

	for ( int32_t read : ready )
		early_reads_move ( into, read );

	return !ready.empty ( );

}

bool code::early_reads_follows ( const ir_function& from, const stock::list < stock::list < int32_t > >& predecessors, int32_t first, int32_t last ) {

	stock::list < int32_t > between;

	if ( first == last )
		return true;

	between.push ( last );

	for ( int32_t i = 0; i < between.count ( ); i++ ) {

		if ( between [ i ] == first )
			continue;

		for ( int32_t before : predecessors [ between [ i ] ] ) {

			if ( before == last || between.count ( ) > EARLY_READS_MOST_BETWEEN )
				return false;

			if ( !between.has ( before ) )
				between.push ( before );

		}

	}

	for ( int32_t i = 1; i < between.count ( ); i++ ) {

		int32_t next [ 2 ];
		int32_t count = 0;

		ir_successors ( from, between [ i ], next, count );

		for ( int32_t k = 0; k < count; k++ )
			if ( !between.has ( next [ k ] ) )
				return false;

		for ( int32_t at : from.blocks [ between [ i ] ].code )
			if ( ( ir_has_effect ( from.values [ at ].op ) && !ir_is_terminator ( from.values [ at ].op ) ) || ( from.values [ at ].flags & IR_VOLATILE ) )
				return false;

	}

	return true;

}

bool code::early_reads_fits ( const ir_function& from, int32_t address ) {

	const ir_instruction& one = from.values [ address ];
	int32_t locals = 0;

	for ( int32_t i = 0; i < one.count; i++ ) {

		int32_t before = from.operands [ one.first + i * 2 ];

		if ( from.values [ from.blocks [ before ].code.back ( ) ].op != ir_op::JUMP || ir_invoke_pad ( from, before ) >= 0 )
			return false;

		locals += early_reads_is_local ( from, from.operands [ one.first + i * 2 + 1 ] ) ? 1 : 0;

	}

	return locals > 0;

}

bool code::early_reads_is_local ( const ir_function& from, int32_t address ) {

	while ( from.values [ address ].op == ir_op::ADD && from.values [ from.values [ address ].b ].op == ir_op::CONSTANT )
		address = from.values [ address ].a;

	return from.values [ address ].op == ir_op::SLOT;

}

void code::early_reads_move ( ir_function& into, int32_t read ) {

	const ir_instruction whole = into.values [ read ];
	const ir_instruction address = into.values [ whole.a ];
	stock::list < int32_t >& code = into.blocks [ whole.block ].code;
	stock::list < int32_t >& joining = into.blocks [ address.block ].code;
	ir_instruction joined;

	joined.op = ir_op::PHI;
	joined.type = whole.type;
	joined.block = address.block;
	joined.place = whole.place;
	joined.first = into.operands.count ( );
	joined.count = address.count;

	for ( int32_t i = 0; i < address.count; i++ ) {

		int32_t before = into.operands [ address.first + i * 2 ];
		int32_t made = into.values.count ( );
		ir_instruction early = whole;

		early.a = into.operands [ address.first + i * 2 + 1 ];
		early.block = before;
		into.values.push ( early );
		into.blocks [ before ].code.insert ( into.blocks [ before ].code.count ( ) - 1, made );
		into.operands.push ( before );
		into.operands.push ( made );

	}

	into.values [ read ] = joined;
	code.remove ( code.find ( read ) );
	joining.insert ( 0, read );

}