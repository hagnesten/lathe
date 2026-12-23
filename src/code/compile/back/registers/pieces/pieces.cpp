#include "code/compile/back/registers/pieces/pieces.h"

void code::pieces_run ( register_state& s, bool by_use ) {

	register_split p;

	pieces_loops ( s, p );
	pieces_plan ( s, p, by_use );
	pieces_study ( s, p );
	pieces_slots ( s, p );

	for ( int32_t b = 0; b < s.into->blocks.count ( ); b++ ) {

		pieces_count ( s, p, b );
		pieces_block ( s, p, b );

	}

	for ( const register_plan& plan : p.plans ) {

		pieces_enter ( s, plan );
		pieces_leave ( s, p, plan );
		s.crossing [ plan.value ] = -1;

	}

}

void code::pieces_loops ( const register_state& s, register_split& p ) {

	p.closed.fill ( s.loops.loops.count ( ), 0 );
	p.exits.resize ( s.loops.loops.count ( ) );

	for ( int32_t i = 0; i < s.loops.loops.count ( ); i++ )
		if ( s.loops.loops [ i ].header == 0 )
			p.closed [ i ] = 1;

	for ( int32_t b = 0; b < s.into->blocks.count ( ); b++ ) {

		for ( const machine_instruction& one : s.into->blocks [ b ].code )
			if ( one.unwind >= 0 )
				for ( int32_t i = s.loops.of [ one.unwind ]; i >= 0; i = s.loops.loops [ i ].parent )
					if ( s.loops.loops [ i ].header == one.unwind )
						p.closed [ i ] = 1;

		for ( int32_t next : s.graph.successors [ b ] )
			for ( int32_t i = s.loops.of [ b ]; i >= 0 && !graph_holds ( s.loops, i, next ); i = s.loops.loops [ i ].parent )
				p.exits [ i ].push ( next );

	}

}

void code::pieces_plan ( const register_state& s, register_split& p, bool by_use ) {

	p.plan_of.fill ( s.into->classes.count ( ), -1 );

	for ( int32_t value : s.failed ) {

		register_plan& plan = p.plans.emplace ( );

		p.plan_of [ value ] = p.plans.count ( ) - 1;
		plan.value = value;
		plan.traits = s.traits [ value ];
		plan.by_use = by_use || plan.traits.part == register_part::BLOCK || s.crossing [ value ] < 0;

	}

}

int32_t code::pieces_plans_of ( const register_split& p, const machine_instruction& one, int32_t* out ) {

	const int32_t regs [ 4 ] = { one.a.reg, one.a.index, one.b.reg, one.b.index };
	int32_t count = 0;

	for ( int32_t reg : regs ) {

		int32_t plan = machine_is_virtual ( reg ) && reg - MACHINE_FIRST_VIRTUAL < p.plan_of.count ( ) ? p.plan_of [ reg - MACHINE_FIRST_VIRTUAL ] : -1;

		if ( plan >= 0 && !accesses_has ( out, count, plan ) )
			out [ count++ ] = plan;

	}

	return count;

}

int32_t code::pieces_around ( const register_state& s, int32_t loop, int32_t block ) {

	if ( loop == PIECES_UNKNOWN )
		return s.loops.of [ block ];

	while ( loop >= 0 && !graph_holds ( s.loops, loop, block ) )
		loop = s.loops.loops [ loop ].parent;

	return loop;

}

void code::pieces_study ( const register_state& s, register_split& p ) {

	int32_t touched [ 4 ];

	for ( int32_t b = 0; b < s.into->blocks.count ( ); b++ ) {

		for ( const machine_instruction& one : s.into->blocks [ b ].code ) {

			int32_t count = pieces_plans_of ( p, one, touched );

			for ( int32_t i = 0; i < count; i++ ) {

				register_plan& plan = p.plans [ touched [ i ] ];

				plan.around = pieces_around ( s, plan.around, b );

				if ( pieces_writes ( one, plan.value + MACHINE_FIRST_VIRTUAL ) )
					pieces_study_write ( plan, one );

			}

		}

	}

	for ( register_plan& plan : p.plans ) {

		plan.remade = !plan.makers_differ && plan.maker.op != machine_op::NOP;

		if ( plan.traits.part == register_part::LOOP )
			plan.around = plan.traits.loop;
		else
			while ( plan.around >= 0 && ranges_live ( s, s.entering, s.loops.loops [ plan.around ].header, plan.value ) )
				plan.around = s.loops.loops [ plan.around ].parent;

	}

}

void code::pieces_study_write ( register_plan& plan, const machine_instruction& one ) {

	bool first = plan.maker.op == machine_op::NOP;

	plan.makers_differ = plan.makers_differ || !pieces_can_remake ( one ) || !( first || pieces_same_maker ( plan.maker, one ) );

	if ( first )
		plan.maker = one;

}

bool code::pieces_can_remake ( const machine_instruction& one ) {

	switch ( one.op ) {

		case machine_op::MOV: return one.b.kind == machine_kind::IMMEDIATE;
		case machine_op::XOR:
		case machine_op::XORPS: return one.b.kind == machine_kind::REGISTER && one.a.reg == one.b.reg;
		case machine_op::LEA: return ( one.b.reg < 0 || one.b.reg == MACHINE_RSP ) && one.b.index < 0;
		case machine_op::MOVSS:
		case machine_op::MOVSD: return one.steady;
		default: return false;

	}

}

bool code::pieces_same_maker ( const machine_instruction& a, const machine_instruction& b ) {

	return a.op == b.op && a.size == b.size && a.b.kind == b.b.kind && a.b.value == b.b.value && a.b.symbol == b.b.symbol && a.b.slot == b.b.slot && a.b.incoming == b.b.incoming && a.b.reg == b.b.reg;

}

void code::pieces_slots ( register_state& s, register_split& p ) {

	machine_function& f = *s.into;
	stock::list < uint64_t > held;
	int32_t first = f.slots.count ( );

	for ( register_plan& plan : p.plans ) {

		if ( plan.remade || plan.traits.slot >= 0 )
			continue;

		int32_t size = pieces_size ( s, plan );
		int32_t chosen = 0;
		int32_t made = f.slots.count ( ) - first;

		for ( ; chosen < made; chosen++ ) {

			bool clear = f.slots [ first + chosen ].size == size;

			for ( int32_t at = s.first_span [ plan.value ]; at >= 0 && clear; at = s.spans [ at ].next )
				clear = !ranges_marked ( &held [ chosen * s.stretch ], s.spans [ at ].start, s.spans [ at ].end );

			if ( clear )
				break;

		}

		if ( chosen == made ) {

			f.slots.emplace ( ).size = size;
			f.slots.back ( ).align = size;
			held.resize ( held.count ( ) + s.stretch );

		}

		for ( int32_t at = s.first_span [ plan.value ]; at >= 0; at = s.spans [ at ].next )
			ranges_mark ( &held [ chosen * s.stretch ], s.spans [ at ].start, s.spans [ at ].end );

		plan.traits.slot = first + chosen;

	}

}

bool code::pieces_is_own ( const register_plan& plan, const machine_instruction& one ) {

	int32_t reg = plan.value + MACHINE_FIRST_VIRTUAL;

	if ( plan.remade )
		return pieces_writes ( one, reg );

	if ( plan.traits.part == register_part::WHOLE || ( one.op != machine_op::MOV && one.op != machine_op::MOVSD && one.op != machine_op::MOVUPS ) )
		return false;

	bool loads = one.a.kind == machine_kind::REGISTER;
	const machine_operand& kept = loads ? one.a : one.b;
	const machine_operand& slot = loads ? one.b : one.a;

	return kept.kind == machine_kind::REGISTER && kept.reg == reg && slot.kind == machine_kind::MEMORY && slot.slot == plan.traits.slot;

}

int32_t code::pieces_inner ( const register_state& s, const register_split& p, const register_plan& plan, int32_t block ) {

	int32_t inner = -1;

	if ( plan.by_use )
		return -1;

	for ( int32_t walk = s.loops.of [ block ]; walk >= 0 && walk != plan.around; walk = s.loops.loops [ walk ].parent )
		inner = walk;

	if ( inner < 0 || p.closed [ inner ] || s.loops.loops [ inner ].parent != plan.around )
		return -1;

	return inner;

}

void code::pieces_count ( const register_state& s, register_split& p, int32_t b ) {

	int32_t touched [ 4 ];

	for ( const machine_instruction& one : s.into->blocks [ b ].code ) {

		int32_t count = pieces_plans_of ( p, one, touched );

		for ( int32_t i = 0; i < count; i++ ) {

			register_plan& plan = p.plans [ touched [ i ] ];

			if ( plan.block != b ) {

				plan.block = b;
				plan.inner = pieces_inner ( s, p, plan, b );
				plan.touches = 0;
				plan.writes_left = 0;
				plan.piece = -1;
				plan.touched_at = PIECES_UNKNOWN;

			}

			if ( pieces_is_own ( plan, one ) )
				continue;

			plan.touches++;
			plan.touches_left = plan.touches;
			plan.writes_left += pieces_writes ( one, plan.value + MACHINE_FIRST_VIRTUAL ) ? 1 : 0;

		}

	}

}

void code::pieces_block ( register_state& s, register_split& p, int32_t b ) {

	stock::list < machine_instruction > code = stock::move ( s.into->blocks [ b ].code );
	int32_t touched [ 4 ];

	p.code.clear ( );

	for ( int32_t i = 0; i < code.count ( ); i++ ) {

		machine_instruction one = code [ i ];
		int32_t count = pieces_plans_of ( p, one, touched );
		bool own = false;

		for ( int32_t k = 0; k < count; k++ )
			own = own || pieces_is_own ( p.plans [ touched [ k ] ], code [ i ] );

		if ( own )
			continue;

		p.after.clear ( );

		for ( int32_t k = count - 1; k >= 0; k-- )
			pieces_touch ( s, p, p.plans [ touched [ k ] ], one, i + 1 < code.count ( ) ? &code [ i + 1 ] : nullptr, i );

		p.code.push ( one );
		p.code.add ( p.after.data ( ), p.after.count ( ) );

	}

	s.into->blocks [ b ].code = p.code;

}

bool code::pieces_touches ( const machine_instruction& one, int32_t reg ) {

	return one.a.reg == reg || one.a.index == reg || one.b.reg == reg || one.b.index == reg;

}

bool code::pieces_writes ( const machine_instruction& one, int32_t reg ) {

	register_accesses access;

	if ( one.a.kind != machine_kind::REGISTER || one.a.reg != reg )
		return false;

	accesses_of ( one, access );

	return accesses_has ( access.writes, access.write_count, reg );

}

void code::pieces_touch ( register_state& s, register_split& p, register_plan& plan, machine_instruction& one, const machine_instruction* next, int32_t at ) {

	int32_t reg = plan.value + MACHINE_FIRST_VIRTUAL;
	bool writes = pieces_writes ( one, reg );
	bool overwritten = next && pieces_writes ( *next, reg ) && !pieces_is_own ( plan, *next );
	register_accesses access;

	accesses_of ( one, access );

	bool reads = accesses_has ( access.reads, access.read_count, reg );

	plan.touches_left--;
	plan.writes_left -= writes ? 1 : 0;

	if ( plan.inner >= 0 )
		return pieces_touch_loop ( s, p, plan, one, writes, overwritten );

	if ( plan.by_use || plan.touches == 1 )
		return pieces_touch_use ( s, p, plan, one, next, at, reads, writes );

	bool outside = plan.traits.kept || ranges_live ( s, s.leaving, plan.block, plan.value );

	if ( plan.piece < 0 ) {

		plan.piece = pieces_new ( s, plan, register_part::BLOCK, -1, outside );

		if ( reads )
			p.code.push ( pieces_load ( s, plan, plan.piece, one.place ) );

	}

	accesses_rename ( one, reg, plan.piece );

	if ( writes && plan.writes_left == 0 && outside )
		p.after.push ( pieces_store ( s, plan, plan.piece, one.place ) );

}

void code::pieces_touch_loop ( register_state& s, register_split& p, register_plan& plan, machine_instruction& one, bool writes, bool overwritten ) {

	int32_t found = 0;

	while ( found < plan.loops.count ( ) && plan.loops [ found ].loop != plan.inner )
		found++;

	if ( found == plan.loops.count ( ) ) {

		register_piece made;

		made.loop = plan.inner;
		made.stores = plan.traits.kept;

		for ( int32_t next : p.exits [ plan.inner ] )
			made.stores = made.stores || ranges_live ( s, s.entering, next, plan.value );

		made.leaves = made.stores && pieces_can_leave ( s, p, plan.inner );
		made.value = pieces_new ( s, plan, register_part::LOOP, plan.inner, made.stores );
		plan.loops.push ( made );

	}

	accesses_rename ( one, plan.value + MACHINE_FIRST_VIRTUAL, plan.loops [ found ].value );

	plan.loops [ found ].writes = plan.loops [ found ].writes || writes;

	if ( writes && plan.loops [ found ].stores && !plan.loops [ found ].leaves && !overwritten )
		p.after.push ( pieces_store ( s, plan, plan.loops [ found ].value, one.place ) );

}

void code::pieces_touch_use ( register_state& s, register_split& p, register_plan& plan, machine_instruction& one, const machine_instruction* next, int32_t at, bool reads, bool writes ) {

	int32_t reg = plan.value + MACHINE_FIRST_VIRTUAL;
	bool ends = one.op == machine_op::CALL || one.clobbers != 0 || !next || !pieces_touches ( *next, reg ) || pieces_is_own ( plan, *next );
	bool begun = plan.piece >= 0 && plan.touched_at == at - 1;

	if ( !begun && ends && pieces_fold ( s, plan, one, reads, writes ) )
		return;

	if ( !begun ) {

		plan.piece = pieces_new ( s, plan, register_part::USE, -1, false );

		if ( reads )
			p.code.push ( pieces_load ( s, plan, plan.piece, one.place ) );

	}

	accesses_rename ( one, reg, plan.piece );
	plan.touched_at = ends ? PIECES_UNKNOWN : at;

	if ( writes && ( ends || !pieces_writes ( *next, reg ) ) && ( plan.touches_left > 0 || plan.traits.kept || ranges_live ( s, s.leaving, plan.block, plan.value ) ) )
		p.after.push ( pieces_store ( s, plan, plan.piece, one.place ) );

}

int32_t code::pieces_new ( register_state& s, const register_plan& plan, register_part part, int32_t loop, bool kept ) {

	register_traits made = plan.traits;

	made.part = part;
	made.loop = loop;
	made.kept = kept;
	s.traits.push ( made );
	s.crossing.push ( -1 );

	return machine_new_register ( *s.into, s.into->classes [ plan.value ] );

}

bool code::pieces_reads_memory ( machine_op op ) {

	switch ( op ) {

		case machine_op::MOVZX:
		case machine_op::MOVSX:
		case machine_op::IMUL:
		case machine_op::IMUL3:
		case machine_op::CMOV:
		case machine_op::BSR:
		case machine_op::BSF:
		case machine_op::CMP:
		case machine_op::ADDSS:
		case machine_op::SUBSS:
		case machine_op::MULSS:
		case machine_op::DIVSS:
		case machine_op::SQRTSS:
		case machine_op::ADDSD:
		case machine_op::SUBSD:
		case machine_op::MULSD:
		case machine_op::DIVSD:
		case machine_op::SQRTSD:
		case machine_op::MINSS:
		case machine_op::MAXSS:
		case machine_op::MINSD:
		case machine_op::MAXSD:
		case machine_op::UCOMISS:
		case machine_op::UCOMISD:
		case machine_op::CVTSI2SS:
		case machine_op::CVTSI2SD:
		case machine_op::CVTTSS2SI:
		case machine_op::CVTTSD2SI:
		case machine_op::CVTSS2SD:
		case machine_op::CVTSD2SS: return true;
		default: return pieces_is_sum ( op );

	}

}

bool code::pieces_is_sum ( machine_op op ) {

	return op == machine_op::ADD || op == machine_op::SUB || op == machine_op::AND || op == machine_op::OR || op == machine_op::XOR;

}

bool code::pieces_fold ( const register_state& s, const register_plan& plan, machine_instruction& one, bool reads, bool writes ) {

	int32_t reg = plan.value + MACHINE_FIRST_VIRTUAL;
	bool first = one.a.kind == machine_kind::REGISTER && one.a.reg == reg;
	bool second = one.b.kind == machine_kind::REGISTER && one.b.reg == reg;

	if ( accesses_is_copy ( one ) ) {

		one = second ? pieces_load ( s, plan, one.a.reg, one.place ) : pieces_store ( s, plan, one.b.reg, one.place );

		return true;

	}

	if ( plan.remade )
		return second && !first && one.a.kind == machine_kind::REGISTER && pieces_fold_maker ( plan, one );

	if ( first && second && one.op == machine_op::TEST ) {

		one.op = machine_op::CMP;
		one.a = machine_slot_memory ( plan.traits.slot, 0, one.size );
		one.b = machine_immediate ( 0, one.size );

		return true;

	}

	if ( first == second )
		return false;

	if ( second && one.a.kind == machine_kind::REGISTER && pieces_reads_memory ( one.op ) ) {

		one.b = machine_slot_memory ( plan.traits.slot, 0, one.b.size );

		return true;

	}

	if ( second && one.op == machine_op::LANES && one.target == PAIRING_SECOND && one.condition == PAIRING_SECOND_LANES && one.size == 4 ) {

		one.op = machine_op::MOVSS;
		one.b = machine_slot_memory ( plan.traits.slot, 4, 4 );

		return true;

	}

	if ( first && one.b.kind != machine_kind::MEMORY && ( ( one.op == machine_op::CMP && reads ) || ( pieces_is_sum ( one.op ) && writes ) ) ) {

		one.a = machine_slot_memory ( plan.traits.slot, 0, one.size );

		return true;

	}

	return false;

}

bool code::pieces_fold_maker ( const register_plan& plan, machine_instruction& one ) {

	const machine_instruction& maker = plan.maker;

	if ( maker.steady && pieces_reads_memory ( one.op ) ) {

		one.b = maker.b;

		return true;

	}

	if ( maker.op != machine_op::MOV || !( pieces_is_sum ( one.op ) || one.op == machine_op::CMP ) )
		return false;

	int64_t number = one.size == 8 ? maker.b.value : static_cast < int32_t > ( maker.b.value );

	if ( one.size < 4 || !machine_fits_32 ( number ) )
		return false;

	one.b = machine_immediate ( number, one.size );

	return true;

}

uint8_t code::pieces_size ( const register_state& s, const register_plan& plan ) {

	return s.into->classes [ plan.value ] == MACHINE_LANES ? 16 : 8;

}

code::machine_op code::pieces_move ( const register_state& s, const register_plan& plan ) {

	uint8_t kind = s.into->classes [ plan.value ];

	return kind == MACHINE_LANES ? machine_op::MOVUPS : kind == MACHINE_SCALAR ? machine_op::MOVSD : machine_op::MOV;

}

code::machine_instruction code::pieces_load ( const register_state& s, const register_plan& plan, int32_t to, int32_t place ) {

	machine_instruction made;

	if ( plan.remade ) {

		made = plan.maker;

		if ( made.op == machine_op::XOR ) {

			made.op = machine_op::MOV;
			made.b = machine_immediate ( 0, 4 );

		} else if ( made.op == machine_op::XORPS ) {

			made.b.reg = to;

		}

		made.a.reg = to;

	} else {

		made.op = pieces_move ( s, plan );
		made.a = machine_register ( to, pieces_size ( s, plan ) );
		made.b = machine_slot_memory ( plan.traits.slot, 0, made.a.size );

	}

	made.place = place;

	return made;

}

code::machine_instruction code::pieces_store ( const register_state& s, const register_plan& plan, int32_t from, int32_t place ) {

	machine_instruction made;

	made.op = pieces_move ( s, plan );
	made.a = machine_slot_memory ( plan.traits.slot, 0, pieces_size ( s, plan ) );
	made.b = machine_register ( from, made.a.size );
	made.place = place;

	return made;

}

void code::pieces_enter ( register_state& s, const register_plan& plan ) {

	for ( const register_piece& piece : plan.loops ) {

		int32_t header = s.loops.loops [ piece.loop ].header;

		if ( !plan.remade && !ranges_live ( s, s.entering, header, plan.value ) )
			continue;

		for ( int32_t before : s.graph.predecessors [ header ] ) {

			if ( graph_holds ( s.loops, piece.loop, before ) )
				continue;

			stock::list < machine_instruction >& code = s.into->blocks [ before ].code;
			int32_t at = 0;

			while ( at < code.count ( ) && code [ at ].op != machine_op::JCC && code [ at ].op != machine_op::JMP )
				at++;

			code.insert ( at, pieces_load ( s, plan, piece.value, at > 0 ? code [ at - 1 ].place : -1 ) );

		}

	}

}

bool code::pieces_can_leave ( const register_state& s, const register_split& p, int32_t loop ) {

	for ( int32_t next : p.exits [ loop ] )
		for ( int32_t before : s.graph.predecessors [ next ] )
			if ( !graph_holds ( s.loops, loop, before ) )
				return false;

	return true;

}

void code::pieces_leave ( register_state& s, const register_split& p, const register_plan& plan ) {

	for ( const register_piece& piece : plan.loops ) {

		const stock::list < int32_t >& exits = p.exits [ piece.loop ];

		if ( !piece.leaves || !piece.writes )
			continue;

		for ( int32_t i = 0; i < exits.count ( ); i++ ) {

			stock::list < machine_instruction >& code = s.into->blocks [ exits [ i ] ].code;

			if ( exits.find ( exits [ i ] ) == i && ( plan.traits.kept || ranges_live ( s, s.entering, exits [ i ], plan.value ) ) )
				code.insert ( 0, pieces_store ( s, plan, piece.value, code [ 0 ].place ) );

		}

	}

}