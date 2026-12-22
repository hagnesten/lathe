#include "code/compile/middle/sequence/sequence.h"

void code::sequence_begin ( ir_function& into, sequence_mark& mark ) {

	if ( !ir_block_open ( into ) )
		ir_block_enter ( into, ir_block_add ( into ) );

	const stock::list < int32_t >& code = into.blocks [ into.current ].code;

	mark.block = into.current;
	mark.anchor = code.empty ( ) ? -1 : code.back ( );
	mark.first = into.values.count ( );

}

void code::sequence_split ( ir_function& into, sequence_mark& mark ) {

	mark.split = into.values.count ( );

	if ( into.current == mark.block )
		return;

	mark.left_end = into.current;
	mark.right = ir_block_add ( into );
	ir_block_enter ( into, mark.right );

}

int32_t code::sequence_start ( const ir_function& from, const sequence_mark& mark ) {

	const stock::list < int32_t >& code = from.blocks [ mark.block ].code;
	int32_t at = mark.anchor >= 0 ? code.find ( mark.anchor ) + 1 : 0;

	while ( mark.anchor < 0 && at < code.count ( ) && from.values [ code [ at ] ].op == ir_op::STORE && from.values [ from.values [ code [ at ] ].a ].op == ir_op::SLOT )
		at++;

	return at;

}

bool code::sequence_matters ( const ir_function& from, const stock::list < int32_t >& code, int32_t first, int32_t end, bool reads ) {

	for ( int32_t i = first; i < end; i++ ) {

		ir_op op = from.values [ code [ i ] ].op;

		if ( ir_has_effect ( op ) || ( reads && op == ir_op::LOAD ) )
			return true;

	}

	return false;

}

void code::sequence_move ( ir_function& into, int32_t from, int32_t first, int32_t end, int32_t to ) {

	stock::list < int32_t > moved;
	stock::list < int32_t > kept;
	const stock::list < int32_t >& code = into.blocks [ from ].code;

	for ( int32_t i = 0; i < code.count ( ); i++ ) {

		if ( i >= first && i < end )
			moved.push ( code [ i ] );
		else
			kept.push ( code [ i ] );

	}

	into.blocks [ from ].code = stock::move ( kept );

	for ( int32_t value : moved ) {

		into.values [ value ].block = to;
		into.blocks [ to ].code.push ( value );

	}

}

void code::sequence_swap ( ir_function& into, const sequence_mark& mark ) {

	int32_t start = sequence_start ( into, mark );

	if ( !ir_block_open ( into ) )
		ir_block_enter ( into, ir_block_add ( into ) );

	if ( mark.left_end < 0 ) {

		const stock::list < int32_t >& code = into.blocks [ mark.block ].code;
		int32_t end = start;

		while ( end < code.count ( ) && code [ end ] < mark.split )
			end++;

		if ( sequence_matters ( into, code, start, end, true ) && ( into.current != mark.block || sequence_matters ( into, code, end, code.count ( ), false ) ) )
			sequence_move ( into, mark.block, start, end, into.current );

		return;

	}

	int32_t left = ir_block_add ( into );
	int32_t last = into.current;

	sequence_move ( into, mark.block, start, into.blocks [ mark.block ].code.count ( ), left );

	for ( int32_t i = mark.first; i < mark.split; i++ )
		if ( into.values [ i ].op == ir_op::PHI )
			for ( int32_t k = 0; k < into.values [ i ].count; k++ )
				if ( into.operands [ into.values [ i ].first + k * 2 ] == mark.block )
					into.operands [ into.values [ i ].first + k * 2 ] = left;

	ir_block_enter ( into, last );
	ir_jump ( into, left );
	ir_block_enter ( into, mark.block );
	ir_jump ( into, mark.right );
	ir_block_enter ( into, mark.left_end );

}