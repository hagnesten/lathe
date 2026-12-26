#include "code/compile/middle/inlining/inlining.h"
#include "code/compile/middle/early_reads/early_reads.h"
#include "code/compile/middle/optimize/optimize.h"
#include "code/compile/middle/repeats/repeats.h"
#include "code/compile/middle/splitting/splitting.h"
#include "code/compile/middle/ssa/ssa.h"
#include "code/compile/middle/long_split/long_split.h"

int32_t code::inlining_cost ( const ir_instruction& one ) {

	switch ( one.op ) {

		case ir_op::JUMP:
		case ir_op::PHI:
		case ir_op::RETURN: return 0;
		case ir_op::CALL: return INLINING_CALL_WEIGHT;
		case ir_op::COPY_MEMORY: return static_cast < int32_t > ( stock::min ( one.number / 16, static_cast < int64_t > ( INLINING_MOST_MOVES ) ) ) * 2 + 1;
		case ir_op::ZERO_MEMORY: return static_cast < int32_t > ( stock::min ( one.number / 16, static_cast < int64_t > ( INLINING_MOST_MOVES ) ) ) + 1;
		default: return 1;

	}

}

int32_t code::inlining_weigh ( const ir_function& from ) {

	stock::list < int32_t > uses;
	int32_t weight = 0;
	int64_t room = 0;

	if ( from.naked || from.apart || !from.pads.empty ( ) || from.handler >= 0 || from.exception_slot >= 0 )
		return INLINING_NEVER;

	ssa_uses ( from, uses );

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		const ir_instruction& one = from.values [ v ];

		if ( one.op == ir_op::REST_ADDRESS || one.op == ir_op::SET_STACK || one.op == ir_op::TAKE_STACK || ( one.op == ir_op::INCOMING && uses [ v ] > 0 ) )
			return INLINING_NEVER;

		if ( one.op == ir_op::SLOT && uses [ v ] > 0 )
			room += one.number;

	}

	for ( int32_t b = 0; b < from.blocks.count ( ); b++ ) {

		if ( !from.blocks [ b ].alive )
			continue;

		int32_t next [ 2 ];
		int32_t count = 0;

		ir_successors ( from, b, next, count );

		for ( int32_t i = 0; i < count; i++ )
			if ( next [ i ] == from.entry )
				return INLINING_NEVER;

		for ( int32_t at : from.blocks [ b ].code )
			weight += inlining_cost ( from.values [ at ] );

	}

	return room > INLINING_MOST_ROOM ? INLINING_NEVER : weight;

}

void code::inlining_save ( ir_function& from ) {

	stock::list < int32_t > source;

	auto source_of = [ & ] ( int32_t value ) { return value >= 0 ? source [ value ] : -1; };
	auto is_constant = [ & ] ( int32_t value ) { return value < 0 || from.values [ value ].op == ir_op::CONSTANT; };

	source.fill ( from.values.count ( ), -1 );
	from.savings.fill ( from.parameters.count ( ), 1 );

	for ( int32_t v = 0; v < from.values.count ( ); v++ )
		if ( from.values [ v ].op == ir_op::PARAMETER )
			source [ v ] = static_cast < int32_t > ( from.values [ v ].number );

	for ( const ir_block& block : from.blocks ) {

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];
			int32_t left = source_of ( one.a );
			int32_t right = source_of ( one.b );

			if ( one.op == ir_op::LOAD || one.op == ir_op::STORE || one.op == ir_op::BRANCH ) {

				if ( left >= 0 )
					from.savings [ left ]++;

			} else if ( one.op >= ir_op::ADD && one.op <= ir_op::FLOAT_NARROW && left != right ) {

				if ( left >= 0 ? is_constant ( one.b ) : is_constant ( one.a ) ) {

					source [ at ] = left >= 0 ? left : right;
					from.savings [ source [ at ] ]++;

				}

			}

		}

	}

}

int32_t code::inlining_saving ( const ir_function& from, const ir_function& into, const ir_instruction& call ) {

	int32_t saved = INLINING_CALL_WEIGHT;

	for ( int32_t i = 0; i < call.count; i++ ) {

		ir_op op = into.values [ into.operands [ call.first + i ] ].op;

		saved += op == ir_op::SLOT || op == ir_op::CONSTANT ? from.savings [ i ] : 1;

	}

	return saved;

}

bool code::inlining_may_fit ( const ir_function& from ) {

	int32_t saved = INLINING_CALL_WEIGHT;

	for ( int32_t one : from.savings )
		saved += one;

	return from.weight != INLINING_NEVER && from.weight - saved <= INLINING_MOST_WEIGHT;

}

bool code::inlining_fits ( const ir_module& module, const ir_function& into, int32_t call ) {

	const ir_instruction& one = into.values [ call ];
	const ir_function& from = module.functions [ module.symbols [ static_cast < int32_t > ( one.number ) ].function ];

	if ( from.stage != ir_stage::READY || from.weight == INLINING_NEVER || into.values.count ( ) > INLINING_MOST_VALUES )
		return false;

	if ( one.count != from.parameters.count ( ) || ( one.type != ir_type::NONE && one.type != from.result ) || ( one.flags & ( IR_WIDE | IR_PIECES ) ) != ( from.returning & ( IR_WIDE | IR_PIECES ) ) )
		return false;

	for ( int32_t i = 0; i < one.count; i++ )
		if ( into.values [ into.operands [ one.first + i ] ].type != from.parameters [ i ] )
			return false;

	return from.weight - inlining_saving ( from, into, one ) <= INLINING_MOST_WEIGHT;

}

void code::inlining_come_from ( ir_function& into, int32_t block, int32_t before, int32_t after ) {

	for ( int32_t at : into.blocks [ block ].code ) {

		const ir_instruction& one = into.values [ at ];

		if ( one.op != ir_op::PHI )
			return;

		for ( int32_t i = 0; i < one.count; i++ )
			if ( into.operands [ one.first + i * 2 ] == before )
				into.operands [ one.first + i * 2 ] = after;

	}

}

int32_t code::inlining_place ( inlining_copy& c, const ir_instruction& one, int32_t block ) {

	int32_t at = c.into->values.count ( );

	c.into->values.push ( one );
	c.into->values [ at ].block = block;

	if ( block >= 0 )
		c.into->blocks [ block ].code.push ( at );

	return at;

}

void code::inlining_values ( inlining_copy& c ) {

	stock::list < int32_t > uses;

	ssa_uses ( *c.from, uses );
	c.value_of.fill ( c.from->values.count ( ), -1 );

	for ( int32_t v = 0; v < c.from->values.count ( ); v++ ) {

		const ir_instruction& one = c.from->values [ v ];

		if ( uses [ v ] == 0 || one.block >= 0 )
			continue;

		c.value_of [ v ] = one.op == ir_op::PARAMETER ? c.into->operands [ c.call.first + static_cast < int32_t > ( one.number ) ] : inlining_place ( c, one, -1 );

	}

}

void code::inlining_blocks ( inlining_copy& c ) {

	c.first_of.fill ( c.from->blocks.count ( ), -1 );
	c.last_of.fill ( c.from->blocks.count ( ), -1 );

	for ( int32_t b : c.from->layout ) {

		if ( !c.from->blocks [ b ].alive )
			continue;

		int32_t block = ir_block_add ( *c.into );

		c.first_of [ b ] = block;
		c.blocks.push ( block );

		for ( int32_t at : c.from->blocks [ b ].code ) {

			int32_t made = inlining_place ( c, c.from->values [ at ], block );

			c.value_of [ at ] = made;
			c.made.push ( made );

			if ( c.from->values [ at ].op != ir_op::CALL || ( c.call.flags & IR_INVOKE ) == 0 )
				continue;

			ir_instruction jump;
			int32_t next = ir_block_add ( *c.into );

			c.into->values [ made ].flags |= IR_INVOKE;
			c.into->values [ made ].extra = c.call.extra;
			jump.op = ir_op::JUMP;
			jump.number = next;
			inlining_place ( c, jump, block );
			c.thrown_from.push ( block );
			c.blocks.push ( next );
			block = next;

		}

		c.last_of [ b ] = block;

	}

}

void code::inlining_connect ( inlining_copy& c, int32_t at ) {

	ir_instruction& one = c.into->values [ at ];
	int32_t first = c.into->operands.count ( );

	one.a = one.a >= 0 ? c.value_of [ one.a ] : -1;
	one.b = one.b >= 0 ? c.value_of [ one.b ] : -1;
	one.c = one.c >= 0 ? c.value_of [ one.c ] : -1;

	if ( one.op == ir_op::PHI ) {

		for ( int32_t i = 0; i < one.count; i++ ) {

			c.into->operands.push ( c.last_of [ c.from->operands [ one.first + i * 2 ] ] );
			c.into->operands.push ( c.value_of [ c.from->operands [ one.first + i * 2 + 1 ] ] );

		}

		one.first = first;

	} else if ( ir_takes_list ( one.op ) ) {

		for ( int32_t i = 0; i < one.count; i++ )
			c.into->operands.push ( c.value_of [ c.from->operands [ one.first + i ] ] );

		one.first = first;

	} else if ( one.op == ir_op::JUMP || one.op == ir_op::BRANCH ) {

		one.number = c.first_of [ static_cast < int32_t > ( one.number ) ];

		if ( one.op == ir_op::BRANCH )
			one.extra = c.first_of [ static_cast < int32_t > ( one.extra ) ];

	}

	if ( one.op == ir_op::LISTING ) {

		ir_listing listing = c.from->listings [ static_cast < int32_t > ( one.number ) ];

		one.number = c.into->listings.count ( );
		c.into->listings.push ( stock::move ( listing ) );

	}

}

void code::inlining_leave ( inlining_copy& c, int32_t call, int32_t after ) {

	ir_function& into = *c.into;
	stock::list < int32_t > given;

	for ( int32_t at : c.made ) {

		if ( into.values [ at ].op != ir_op::RETURN )
			continue;

		ir_instruction jump;
		int32_t value = into.values [ at ].a;
		int32_t block = into.values [ at ].block;

		jump.op = ir_op::JUMP;
		jump.number = after;

		if ( c.call.type != ir_type::NONE ) {

			given.push ( block );
			given.push ( value >= 0 ? value : ir_constant ( into, c.call.type, 0 ) );

		}

		if ( ( c.call.flags & IR_WIDE ) && value >= 0 ) {

			ir_instruction copy;

			copy.op = ir_op::COPY_MEMORY;
			copy.a = c.call.c;
			copy.b = value;
			copy.number = ir_returned_count ( c.call.flags ) * ir_returned_size ( c.call.flags );
			copy.block = block;
			copy.place = into.values [ at ].place;
			into.values [ at ] = copy;
			inlining_place ( c, jump, block );

		} else {

			jump.block = block;
			into.values [ at ] = jump;

		}

	}

	ir_instruction result;

	if ( c.call.type != ir_type::NONE ) {

		result.op = ir_op::PHI;
		result.type = c.call.type;
		result.block = after;
		result.place = c.call.place;
		result.first = into.operands.count ( );
		result.count = given.count ( ) / 2;
		into.operands.add ( given.data ( ), given.count ( ) );
		into.blocks [ after ].code.insert ( 0, call );

	}

	into.values [ call ] = result;

}

void code::inlining_land ( inlining_copy& c, int32_t before ) {

	stock::list < int32_t > code = c.into->blocks [ static_cast < int32_t > ( c.call.extra ) ].code;

	for ( int32_t at : code ) {

		if ( c.into->values [ at ].op != ir_op::PHI )
			return;

		ir_instruction& one = c.into->values [ at ];
		int32_t held = -1;
		int32_t kept = 0;

		for ( int32_t i = 0; i < one.count; i++ ) {

			int32_t block = c.into->operands [ one.first + i * 2 ];
			int32_t value = c.into->operands [ one.first + i * 2 + 1 ];

			if ( block == before ) {

				held = value;

				continue;

			}

			c.into->operands [ one.first + kept * 2 ] = block;
			c.into->operands [ one.first + kept * 2 + 1 ] = value;
			kept++;

		}

		one.count = kept;

		for ( int32_t block : c.thrown_from )
			ir_phi_add ( *c.into, at, block, held );

	}

}

void code::inlining_splice ( ir_function& into, const ir_function& from, int32_t call ) {

	inlining_copy c;
	int32_t before = into.values [ call ].block;
	int32_t at = into.blocks [ before ].code.find ( call );
	int32_t after = ir_block_add ( into );
	int32_t next [ 2 ];
	int32_t count = 0;

	c.into = &into;
	c.from = &from;
	c.call = into.values [ call ];

	for ( int32_t i = at + 1; i < into.blocks [ before ].code.count ( ); i++ ) {

		int32_t moved = into.blocks [ before ].code [ i ];

		into.values [ moved ].block = after;
		into.blocks [ after ].code.push ( moved );

	}

	into.blocks [ before ].code.cut ( at );
	ir_successors ( into, after, next, count );

	for ( int32_t i = 0; i < count; i++ )
		inlining_come_from ( into, next [ i ], before, after );

	inlining_values ( c );
	inlining_blocks ( c );

	for ( int32_t made : c.made )
		inlining_connect ( c, made );

	inlining_leave ( c, call, after );

	if ( c.call.flags & IR_INVOKE )
		inlining_land ( c, before );

	ir_instruction jump;

	jump.op = ir_op::JUMP;
	jump.number = c.first_of [ from.entry ];
	jump.place = c.call.place;
	inlining_place ( c, jump, before );
	c.blocks.push ( after );
	inlining_lay_out ( into, before, c.blocks );
	into.guarded = into.guarded || from.guarded;

}

void code::inlining_lay_out ( ir_function& into, int32_t before, const stock::list < int32_t >& blocks ) {

	stock::list < int32_t > made;

	for ( int32_t b : into.layout ) {

		made.push ( b );

		if ( b == before )
			made.add ( blocks.data ( ), blocks.count ( ) );

	}

	into.layout = stock::move ( made );

}

void code::inlining_join ( ir_function& into ) {

	stock::list < stock::list < int32_t > > predecessors;

	ir_predecessors ( into, predecessors );

	for ( int32_t b : into.layout ) {

		while ( into.blocks [ b ].alive && ir_invoke_pad ( into, b ) < 0 ) {

			int32_t jump = into.blocks [ b ].code.back ( );
			int32_t next = into.values [ jump ].op == ir_op::JUMP ? static_cast < int32_t > ( into.values [ jump ].number ) : b;

			if ( next == b || next == into.entry || predecessors [ next ].count ( ) != 1 || into.values [ into.blocks [ next ].code [ 0 ] ].op == ir_op::PHI )
				break;

			int32_t after [ 2 ];
			int32_t count = 0;

			ir_successors ( into, next, after, count );

			for ( int32_t i = 0; i < count; i++ )
				inlining_come_from ( into, after [ i ], next, b );

			into.values [ jump ].op = ir_op::NOP;
			into.blocks [ b ].code.pop ( );

			for ( int32_t at : into.blocks [ next ].code ) {

				into.values [ at ].block = b;
				into.blocks [ b ].code.push ( at );

			}

			into.blocks [ next ].code.clear ( );
			into.blocks [ next ].alive = false;

		}

	}

}

void code::inlining_prepare ( ir_module& module, int32_t index, int32_t depth ) {

	stock::list < int32_t > calls;
	bool changed = false;

	if ( module.functions [ index ].stage != ir_stage::WRITTEN || module.functions [ index ].pinned )
		return;

	module.functions [ index ].stage = ir_stage::WORKING;
	long_split ( module, index );
	ssa_promote ( module.functions [ index ] );
	optimize_function ( module.functions [ index ] );

	for ( int32_t b = 0; b < module.functions [ index ].blocks.count ( ); b++ )
		module.functions [ index ].layout.push ( b );

	for ( const ir_block& block : module.functions [ index ].blocks )
		for ( int32_t at : block.code )
			if ( module.functions [ index ].values [ at ].op == ir_op::CALL && ( module.functions [ index ].values [ at ].flags & IR_DIRECT ) )
				calls.push ( at );

	for ( int32_t call : calls ) {

		int32_t callee = module.symbols [ static_cast < int32_t > ( module.functions [ index ].values [ call ].number ) ].function;

		if ( callee < 0 || callee == index )
			continue;

		if ( depth < INLINING_MOST_DEPTH )
			inlining_prepare ( module, callee, depth + 1 );

		if ( !inlining_fits ( module, module.functions [ index ], call ) )
			continue;

		inlining_splice ( module.functions [ index ], module.functions [ callee ], call );
		changed = true;

	}

	ir_function& made = module.functions [ index ];

	if ( changed ) {

		ssa_promote ( made );
		optimize_function ( made );

	}

	inlining_join ( made );

	for ( int32_t round = 0; round < EARLY_READS_MOST_ROUNDS && early_reads_run ( made ); round++ ) {

		optimize_function ( made );
		ssa_promote ( made );
		optimize_function ( made );

		if ( repeats_remove ( made ) )
			optimize_function ( made );

	}

	if ( splitting_run ( made ) ) {

		ssa_promote ( made );
		optimize_function ( made );

	}

	if ( repeats_remove ( made ) )
		optimize_function ( made );

	inlining_join ( made );

	made.weight = inlining_weigh ( made );
	inlining_save ( made );
	made.stage = ir_stage::READY;

}