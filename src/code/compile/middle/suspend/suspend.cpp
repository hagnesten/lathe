#include "code/compile/middle/suspend/suspend.h"

int64_t code::suspend_place ( suspend_state& state, int64_t size, int32_t align ) {

	int64_t at = SUSPEND_ORIGIN + ( state.size - SUSPEND_ORIGIN + align - 1 ) / align * align;

	state.size = at + size;
	state.align = state.align < align ? align : state.align;

	return at;

}

int32_t code::suspend_dispatch ( ir_function& into, int32_t index, const stock::list < int32_t >& starts, int32_t first, int32_t count ) {

	if ( count == 1 )
		return starts [ first ];

	int32_t half = count / 2;
	int32_t low = suspend_dispatch ( into, index, starts, first, half );
	int32_t high = suspend_dispatch ( into, index, starts, first + half, count - half );
	int32_t made = ir_block_add ( into );

	ir_block_enter ( into, made );
	ir_branch ( into, ir_add ( into, ir_op::LT_U, ir_type::B, index, ir_constant ( into, ir_type::I32, first + half ) ), low, high );

	return made;

}

void code::suspend_waiting ( const ir_function& from, const stock::list < int32_t >& resumes, stock::list < uint8_t >& out ) {

	stock::list < int32_t > slots;
	stock::list < suspend_access > accesses;
	stock::list < stock::list < int32_t > > before;
	stock::list < int32_t > seen;
	stock::list < uint8_t > resumed;

	ssa_escapes ( from, out );
	ir_predecessors ( from, before );
	slots.fill ( from.values.count ( ), -1 );
	seen.fill ( from.blocks.count ( ), -1 );
	resumed.fill ( from.blocks.count ( ), 0 );

	for ( int32_t one : resumes )
		resumed [ one ] = 1;

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		if ( from.values [ v ].op != ir_op::SLOT || out [ v ] )
			continue;

		slots [ v ] = accesses.count ( );
		accesses.emplace ( );

	}

	for ( int32_t b = 0; b < from.blocks.count ( ); b++ ) {

		for ( int32_t at : from.blocks [ b ].code ) {

			const ir_instruction& one = from.values [ at ];
			int32_t slot = one.op == ir_op::LOAD || one.op == ir_op::STORE ? slots [ one.a ] : -1;

			if ( slot < 0 )
				continue;

			suspend_access& access = accesses [ slot ];

			if ( !access.written.empty ( ) && access.written.back ( ) == b )
				continue;

			if ( one.op == ir_op::LOAD )
				access.read.push ( b );
			else if ( ir_size ( from.values [ one.b ].type ) == from.values [ one.a ].number )
				access.written.push ( b );

		}

	}

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		if ( slots [ v ] < 0 )
			continue;

		suspend_access& access = accesses [ slots [ v ] ];
		stock::list < int32_t > work = access.read;

		while ( !work.empty ( ) && !out [ v ] ) {

			int32_t block = work.back ( );

			work.pop ( );

			if ( seen [ block ] == v )
				continue;

			seen [ block ] = v;
			out [ v ] = resumed [ block ];

			for ( int32_t one : before [ block ] )
				if ( !access.written.has ( one ) )
					work.push ( one );

		}

	}

}

void code::suspend_slots ( ir_function& into, const stock::list < int32_t >& resumes, suspend_state& state ) {

	stock::list < uint8_t > waiting;
	stock::list < int32_t > uses;
	stock::list < int32_t > code;

	suspend_waiting ( into, resumes, waiting );
	ssa_uses ( into, uses );

	for ( int32_t v = 0; v < uses.count ( ); v++ ) {

		const ir_instruction slot = into.values [ v ];

		if ( slot.op != ir_op::SLOT || !waiting [ v ] || uses [ v ] == 0 || v == into.exception_slot || ( slot.flags & IR_STACK_ONLY ) )
			continue;

		ir_instruction made;

		made.op = ir_op::ADD;
		made.type = ir_type::I64;
		made.a = state.frame;
		made.b = ir_constant ( into, ir_type::I64, suspend_place ( state, slot.number, static_cast < int32_t > ( slot.extra ) ) );
		made.block = into.entry;
		into.values [ v ] = made;
		code.push ( v );

	}

	suspend_homes ( into, code );
	code.add ( into.blocks [ into.entry ].code.data ( ), into.blocks [ into.entry ].code.count ( ) );
	into.blocks [ into.entry ].code = stock::move ( code );

}

void code::suspend_homes ( ir_function& into, stock::list < int32_t >& code ) {

	for ( ir_home& home : into.homes ) {

		if ( into.values [ home.value ].op != ir_op::ADD )
			continue;

		ir_instruction slot;
		ir_instruction store;

		slot.op = ir_op::SLOT;
		slot.type = ir_type::I64;
		slot.number = 8;
		slot.extra = 8;
		into.values.push ( slot );
		store.op = ir_op::STORE;
		store.a = into.values.count ( ) - 1;
		store.b = home.value;
		store.block = into.entry;
		home.value = store.a;
		home.indirect = true;
		into.values.push ( store );
		code.push ( into.values.count ( ) - 1 );

	}

}

bool code::suspend_near ( const ir_function& from, int32_t value ) {

	const ir_instruction& one = from.values [ value ];

	if ( one.op != ir_op::ADD )
		return false;

	int32_t left = from.values [ one.a ].block;
	int32_t right = from.values [ one.b ].block;

	return ( left < 0 || left == from.entry ) && ( right < 0 || right == from.entry );

}

bool code::suspend_lost ( const ir_function& from, const suspend_state& state, int32_t value, int32_t block ) {

	int32_t home = from.values [ value ].block;

	return home >= 0 && home != block && !ssa_dominates ( state.graph, home, block );

}

void code::suspend_note ( const ir_function& from, suspend_state& state, int32_t value, int32_t block ) {

	if ( state.kept [ value ] >= 0 || !suspend_lost ( from, state, value, block ) || suspend_near ( from, value ) )
		return;

	int32_t size = from.values [ value ].type == ir_type::B ? 1 : ir_size ( from.values [ value ].type );

	state.kept [ value ] = suspend_place ( state, size, size );

}

void code::suspend_find ( ir_function& into, suspend_state& state ) {

	stock::list < int32_t* > operands;
	int32_t* slots = nullptr;
	int32_t count = 0;

	state.kept.fill ( into.values.count ( ), -1 );
	state.fetched.fill ( into.values.count ( ), -1 );

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

		for ( int32_t at : into.blocks [ b ].code ) {

			ssa_operands ( into, at, slots, count, operands );

			for ( int32_t i = 0; i < count; i++ )
				suspend_note ( into, state, *operands [ i ], into.values [ at ].op == ir_op::PHI ? into.operands [ into.values [ at ].first + i * 2 ] : b );

		}

	}

}

int32_t code::suspend_push ( ir_function& into, suspend_state& state, int32_t block, ir_op op, ir_type type, int32_t a, int32_t b ) {

	ir_instruction made;

	made.op = op;
	made.type = type;
	made.block = block;
	made.a = a;
	made.b = b;
	into.values.push ( made );
	state.code.push ( into.values.count ( ) - 1 );

	return into.values.count ( ) - 1;

}

int32_t code::suspend_address ( ir_function& into, suspend_state& state, int32_t block, int64_t offset ) {

	return suspend_push ( into, state, block, ir_op::ADD, ir_type::I64, state.frame, ir_constant ( into, ir_type::I64, offset ) );

}

int32_t code::suspend_fetch ( ir_function& into, suspend_state& state, int32_t value, int32_t block ) {

	if ( state.fetched [ value ] >= 0 )
		return state.fetched [ value ];

	const ir_instruction from = into.values [ value ];
	int32_t made = -1;

	if ( state.kept [ value ] < 0 ) {

		made = suspend_push ( into, state, block, from.op, from.type, from.a, from.b );

	} else {

		bool truth = from.type == ir_type::B;

		made = suspend_push ( into, state, block, ir_op::LOAD, truth ? ir_type::I8 : from.type, suspend_address ( into, state, block, state.kept [ value ] ), -1 );

		if ( truth )
			made = suspend_push ( into, state, block, ir_op::NE, ir_type::B, made, ir_constant ( into, ir_type::I8, 0 ) );

	}

	state.fetched [ value ] = made;
	state.touched.push ( value );

	return made;

}

void code::suspend_keep ( ir_function& into, suspend_state& state, int32_t value, int32_t block ) {

	if ( value >= state.kept.count ( ) || state.kept [ value ] < 0 )
		return;

	int32_t held = into.values [ value ].type == ir_type::B ? suspend_push ( into, state, block, ir_op::EXTEND_U, ir_type::I8, value, -1 ) : value;
	int32_t address = suspend_address ( into, state, block, state.kept [ value ] );

	suspend_push ( into, state, block, ir_op::STORE, ir_type::NONE, address, held );

}

void code::suspend_leave ( ir_function& into, suspend_state& state, int32_t block ) {

	int32_t next [ 2 ];
	int32_t count = 0;

	ir_successors ( into, block, next, count );

	for ( int32_t i = 0; i < count; i++ ) {

		for ( int32_t at : into.blocks [ next [ i ] ].code ) {

			const ir_instruction phi = into.values [ at ];

			if ( phi.op != ir_op::PHI )
				break;

			for ( int32_t k = phi.first; k < phi.first + phi.count * 2; k += 2 )
				if ( into.operands [ k ] == block && suspend_lost ( into, state, into.operands [ k + 1 ], block ) )
					into.operands [ k + 1 ] = suspend_fetch ( into, state, into.operands [ k + 1 ], block );

		}

	}

}

void code::suspend_rewrite ( ir_function& into, suspend_state& state, int32_t block ) {

	const stock::list < int32_t > code = into.blocks [ block ].code;
	int32_t tail = code.count ( ) - ( ir_invoke_pad ( into, block ) >= 0 ? 2 : 1 );
	int32_t at = 0;
	stock::list < int32_t* > operands;
	int32_t* slots = nullptr;
	int32_t count = 0;

	state.code.clear ( );

	for ( ; at < code.count ( ) && into.values [ code [ at ] ].op == ir_op::PHI; at++ )
		state.code.push ( code [ at ] );

	for ( int32_t i = 0; i < at; i++ )
		suspend_keep ( into, state, code [ i ], block );

	for ( int32_t before : state.graph.predecessors [ block ] )
		if ( ir_invoke_pad ( into, before ) >= 0 && ir_invoke_pad ( into, before ) != block )
			suspend_keep ( into, state, into.blocks [ before ].code [ into.blocks [ before ].code.count ( ) - 2 ], block );

	for ( ; at < code.count ( ); at++ ) {

		if ( at == tail )
			suspend_leave ( into, state, block );

		ssa_operands ( into, code [ at ], slots, count, operands );

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t value = *operands [ i ];

			if ( !suspend_lost ( into, state, value, block ) )
				continue;

			int32_t fetched = suspend_fetch ( into, state, value, block );

			ssa_operands ( into, code [ at ], slots, count, operands );
			*operands [ i ] = fetched;

		}

		state.code.push ( code [ at ] );

		if ( at < tail )
			suspend_keep ( into, state, code [ at ], block );

	}

	for ( int32_t one : state.touched )
		state.fetched [ one ] = -1;

	state.touched.clear ( );
	into.blocks [ block ].code = state.code;

}

void code::suspend_split ( ir_function& into, const stock::list < int32_t >& resumes, suspend_state& state ) {

	stock::list < int32_t > starts;
	int32_t entry = ir_block_add ( into );

	starts.push ( into.entry );
	starts.add ( resumes.data ( ), resumes.count ( ) );
	into.entry = entry;
	ir_block_enter ( into, entry );

	int32_t index = ir_load ( into, ir_type::I32, state.index );
	int32_t chosen = suspend_dispatch ( into, index, starts, 0, starts.count ( ) );

	ir_block_enter ( into, entry );
	ir_jump ( into, chosen );
	ssa_prune ( into );
	ssa_copies ( into );
	suspend_slots ( into, resumes, state );
	ssa_build_graph ( into, state.graph );
	suspend_find ( into, state );

	int32_t blocks = into.blocks.count ( );

	for ( int32_t b = 0; b < blocks; b++ )
		if ( into.blocks [ b ].alive && !into.blocks [ b ].code.empty ( ) )
			suspend_rewrite ( into, state, b );

}