#include "code/compile/middle/pinning/pinning.h"
#include "code/compile/middle/ssa/ssa.h"

bool code::pinning_travels ( const ir_function& from, int32_t value, int32_t block ) {

	const ir_instruction& one = from.values [ value ];

	return one.op == ir_op::PARAMETER || ( one.block >= 0 && one.block != block );

}

void code::pinning_find ( pinning_state& s ) {

	ir_function& into = *s.into;
	stock::list < int32_t* > operands;
	stock::list < int32_t > traveling;

	s.homes.fill ( into.values.count ( ), -1 );

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

		if ( !into.blocks [ b ].alive )
			continue;

		for ( int32_t at : into.blocks [ b ].code ) {

			ssa_operands ( into, at, operands );

			for ( int32_t i = 0; i < operands.count ( ); i++ ) {

				int32_t used = *operands [ i ];
				int32_t block = into.values [ at ].op == ir_op::PHI ? into.operands [ into.values [ at ].first + i * 2 ] : b;

				if ( pinning_travels ( into, used, block ) && !traveling.has ( used ) )
					traveling.push ( used );

			}

		}

	}

	for ( int32_t value : traveling ) {

		int32_t size = ir_size ( into.values [ value ].type );

		s.homes [ value ] = ir_slot ( into, size, size );

	}

}

int32_t code::pinning_read ( pinning_state& s, int32_t value, int32_t block ) {

	if ( s.homes [ value ] < 0 || !pinning_travels ( *s.into, value, block ) )
		return value;

	return ir_load ( *s.into, s.into->values [ value ].type, s.homes [ value ] );

}

void code::pinning_leave ( pinning_state& s, int32_t block, const stock::list < int32_t >& next ) {

	ir_function& into = *s.into;

	for ( int32_t at : next ) {

		const ir_instruction phi = into.values [ at ];

		if ( phi.op != ir_op::PHI )
			return;

		for ( int32_t i = 0; i < phi.count; i++ )
			if ( into.operands [ phi.first + i * 2 ] == block )
				into.operands [ phi.first + i * 2 + 1 ] = pinning_read ( s, into.operands [ phi.first + i * 2 + 1 ], block );

	}

}

void code::pinning_block ( pinning_state& s, int32_t block ) {

	ir_function& into = *s.into;
	const stock::list < int32_t > code = into.blocks [ block ].code;
	int32_t tail = code.count ( ) - ( ir_invoke_pad ( into, block ) >= 0 ? 2 : 1 );
	int32_t next [ 2 ];
	int32_t count = 0;

	ir_successors ( into, block, next, count );
	into.current = block;
	into.blocks [ block ].code.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		pinning_leave ( s, block, next [ i ] == block ? code : into.blocks [ next [ i ] ].code );

	const stock::list < int32_t > reads = into.blocks [ block ].code;

	into.blocks [ block ].code.clear ( );

	for ( int32_t i = 0; block == into.entry && i < s.homes.count ( ); i++ )
		if ( s.homes [ i ] >= 0 && into.values [ i ].op == ir_op::PARAMETER )
			ir_store ( into, s.homes [ i ], i );

	for ( int32_t i = 0; i < code.count ( ); i++ ) {

		int32_t at = code [ i ];
		bool joins = into.values [ at ].op == ir_op::PHI;

		if ( i == tail )
			into.blocks [ block ].code.add ( reads.data ( ), reads.count ( ) );

		if ( !joins ) {

			stock::list < int32_t* > operands;
			stock::list < int32_t > given;

			ssa_operands ( into, at, operands );

			for ( int32_t* one : operands )
				given.push ( *one );

			for ( int32_t& one : given )
				one = pinning_read ( s, one, block );

			ssa_operands ( into, at, operands );

			for ( int32_t k = 0; k < given.count ( ); k++ )
				*operands [ k ] = given [ k ];

		}

		into.blocks [ block ].code.push ( at );

		if ( joins && into.values [ code [ i + 1 ] ].op == ir_op::PHI )
			continue;

		for ( int32_t k = joins ? 0 : i; k <= i; k++ )
			if ( s.homes [ code [ k ] ] >= 0 )
				ir_store ( into, s.homes [ code [ k ] ], code [ k ] );

	}

}

void code::pinning_run ( ir_function& into ) {

	pinning_state s;

	s.into = &into;
	pinning_find ( s );

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ )
		if ( into.blocks [ b ].alive && !into.blocks [ b ].code.empty ( ) )
			pinning_block ( s, b );

}