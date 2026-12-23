#include "code/compile/middle/pairing/pairing.h"
#include "stock/essentials/basics/basics.h"

void code::pairing_study ( pairing_state& s ) {

	ir_function& into = *s.into;
	stock::list < int32_t* > operands;

	s.memory.into = s.into;
	repeats_open ( s.memory );
	s.pair_of.fill ( into.values.count ( ), -1 );
	s.place.fill ( into.values.count ( ), -1 );
	s.users.resize ( into.values.count ( ) );

	for ( const ir_block& block : into.blocks ) {

		for ( int32_t i = 0; i < block.code.count ( ); i++ ) {

			s.place [ block.code [ i ] ] = i;
			ssa_operands ( into, block.code [ i ], operands );

			for ( int32_t* operand : operands )
				s.users [ *operand ].push ( block.code [ i ] );

		}

	}

}

int32_t code::pairing_late ( const pairing_state& s, const pairing_pair& pair ) {

	return stock::max ( s.place [ pair.first ], s.place [ pair.second ] );

}

int32_t code::pairing_apart ( const pairing_state& s, const pairing_pair& pair, int32_t value ) {

	return s.users [ value ].count ( ) - pair.taken;

}

bool code::pairing_folds ( const pairing_state& s, int32_t value ) {

	const stock::list < int32_t >& users = s.users [ value ];

	if ( users.count ( ) != 1 )
		return false;

	const ir_instruction& user = s.into->values [ users [ 0 ] ];

	return user.op >= ir_op::FADD && user.op <= ir_op::FMOST && user.b == value;

}

bool code::pairing_waits ( const pairing_state& s, int32_t early, int32_t late ) {

	for ( int32_t user : s.users [ early ] ) {

		const ir_instruction& one = s.into->values [ user ];

		if ( one.op == ir_op::PHI || one.block != s.into->values [ early ].block )
			continue;

		int32_t at = s.pair_of [ user ] >= 0 ? pairing_late ( s, s.pairs [ s.pair_of [ user ] ] ) : s.place [ user ];

		if ( at <= s.place [ late ] )
			return false;

	}

	return true;

}

bool code::pairing_passes ( const pairing_state& s, int32_t early, int32_t late ) {

	const ir_function& from = *s.into;
	const stock::list < int32_t >& code = from.blocks [ from.values [ early ].block ].code;
	repeats_place moved = repeats_place_of ( from, from.values [ early ].a, 4 );
	bool writes = from.values [ early ].op == ir_op::STORE;

	for ( int32_t i = s.place [ early ] + 1; i < s.place [ late ]; i++ ) {

		const ir_instruction& one = from.values [ code [ i ] ];
		bool stores = one.op == ir_op::STORE;

		if ( !ir_has_effect ( one.op ) && !( writes && one.op == ir_op::LOAD ) )
			continue;

		if ( ( !stores && one.op != ir_op::LOAD ) || ( one.flags & IR_VOLATILE ) )
			return false;

		if ( repeats_meet ( s.memory, moved, repeats_place_of ( from, one.a, ir_size ( stores ? from.values [ one.b ].type : one.type ) ) ) )
			return false;

	}

	return true;

}

bool code::pairing_next_to ( const pairing_state& s, int32_t first, int32_t second ) {

	repeats_place low = repeats_place_of ( *s.into, s.into->values [ first ].a, 4 );
	repeats_place high = repeats_place_of ( *s.into, s.into->values [ second ].a, 4 );
	bool ordered = s.place [ first ] < s.place [ second ];

	return low.base == high.base && low.offset + 4 == high.offset && pairing_passes ( s, ordered ? first : second, ordered ? second : first );

}

bool code::pairing_fits ( const pairing_state& s, int32_t first, int32_t second ) {

	const ir_instruction& a = s.into->values [ first ];
	const ir_instruction& b = s.into->values [ second ];
	bool ordered = s.place [ first ] < s.place [ second ];

	if ( first == second || a.op != b.op || a.type != ir_type::F32 || b.type != ir_type::F32 || a.block < 0 || a.block != b.block )
		return false;

	if ( s.pair_of [ first ] >= 0 || s.pair_of [ second ] >= 0 || ( ( a.flags | b.flags ) & IR_VOLATILE ) )
		return false;

	if ( a.op == ir_op::PHI ) {

		for ( int32_t i = 0; i < a.count; i++ )
			if ( ir_invoke_pad ( *s.into, s.into->operands [ a.first + i * 2 ] ) >= 0 )
				return false;

		return true;

	}

	if ( a.op == ir_op::LOAD ? !pairing_next_to ( s, first, second ) : a.op < ir_op::FADD || a.op > ir_op::FSQRT )
		return false;

	return pairing_waits ( s, ordered ? first : second, ordered ? second : first );

}

int32_t code::pairing_add ( pairing_state& s, pairing_kind kind, int32_t first, int32_t second, int32_t block ) {

	int32_t made = s.pairs.count ( );
	pairing_pair& pair = s.pairs.emplace ( );

	pair.kind = kind;
	pair.first = first;
	pair.second = second;
	pair.block = block;

	return made;

}

void code::pairing_take ( pairing_state& s, int32_t pair, int32_t first, int32_t second ) {

	if ( s.pairs [ pair ].first == first && s.pairs [ pair ].second == second )
		s.pairs [ pair ].taken++;

}

void code::pairing_merge ( pairing_state& s, int32_t pair ) {

	const ir_instruction first = s.into->values [ s.pairs [ pair ].first ];
	const ir_instruction second = s.into->values [ s.pairs [ pair ].second ];

	for ( int32_t i = 0; i < first.count; i++ ) {

		int32_t before = s.into->operands [ first.first + i * 2 ];
		int32_t a = s.into->operands [ first.first + i * 2 + 1 ];
		int32_t b = ir_phi_value ( *s.into, second, before );
		int32_t made = pairing_make ( s, a, b, before );

		pairing_take ( s, made, a, b );
		s.pairs [ pair ].incoming.push ( made );

	}

}

int32_t code::pairing_make ( pairing_state& s, int32_t first, int32_t second, int32_t block ) {

	const ir_instruction a = s.into->values [ first ];
	const ir_instruction b = s.into->values [ second ];
	int32_t held = s.pair_of [ first ];

	if ( held >= 0 && s.pairs [ held ].first == first && s.pairs [ held ].second == second )
		return held;

	if ( a.op == ir_op::CONSTANT && b.op == ir_op::CONSTANT )
		return pairing_add ( s, pairing_kind::CONSTANT, first, second, block );

	if ( !pairing_fits ( s, first, second ) ) {

		for ( int32_t i = 0; i < s.pairs.count ( ); i++ )
			if ( s.pairs [ i ].kind == pairing_kind::JOINED && s.pairs [ i ].first == first && s.pairs [ i ].second == second && s.pairs [ i ].block == block )
				return i;

		s.worth -= PAIRING_JOINS;

		return pairing_add ( s, pairing_kind::JOINED, first, second, block );

	}

	int32_t made = pairing_add ( s, a.op == ir_op::LOAD ? pairing_kind::READ : a.op == ir_op::PHI ? pairing_kind::MERGED : pairing_kind::WORKED, first, second, a.block );

	s.pair_of [ first ] = made;
	s.pair_of [ second ] = made;
	s.worth += a.op == ir_op::LOAD && pairing_folds ( s, first ) && pairing_folds ( s, second ) ? 0 : PAIRING_SAVES;

	if ( a.op == ir_op::PHI )
		pairing_merge ( s, made );

	if ( a.op == ir_op::PHI || a.op == ir_op::LOAD )
		return made;

	int32_t left = pairing_make ( s, a.a, b.a, a.block );

	pairing_take ( s, left, a.a, b.a );
	s.pairs [ made ].left = left;

	if ( a.b >= 0 ) {

		int32_t right = pairing_make ( s, a.b, b.b, a.block );

		pairing_take ( s, right, a.b, b.b );
		s.pairs [ made ].right = right;

	}

	return made;

}

void code::pairing_undo ( pairing_state& s, int32_t kept ) {

	auto give_back = [ & ] ( int32_t pair ) {

		if ( pair >= 0 && pair < kept )
			s.pairs [ pair ].taken--;

	};

	for ( int32_t i = kept; i < s.pairs.count ( ); i++ ) {

		const pairing_pair& one = s.pairs [ i ];

		give_back ( one.left );
		give_back ( one.right );

		for ( int32_t from : one.incoming )
			give_back ( from );

		if ( one.kind == pairing_kind::CONSTANT || one.kind == pairing_kind::JOINED )
			continue;

		s.pair_of [ one.first ] = -1;
		s.pair_of [ one.second ] = -1;

	}

	s.pairs.cut ( kept );

}

bool code::pairing_try ( pairing_state& s, int32_t first, int32_t second ) {

	const ir_function& from = *s.into;

	if ( from.values [ from.values [ first ].b ].op == ir_op::CONSTANT && from.values [ from.values [ second ].b ].op == ir_op::CONSTANT )
		return false;

	int32_t kept = s.pairs.count ( );
	int32_t a = from.values [ first ].b;
	int32_t b = from.values [ second ].b;
	int32_t made = pairing_add ( s, pairing_kind::WRITTEN, first, second, from.values [ first ].block );

	s.worth = PAIRING_SAVES;
	s.pair_of [ first ] = made;
	s.pair_of [ second ] = made;

	int32_t value = pairing_make ( s, a, b, from.values [ first ].block );

	pairing_take ( s, value, a, b );
	s.pairs [ made ].left = value;

	for ( int32_t i = kept; i < s.pairs.count ( ); i++ ) {

		const pairing_pair& one = s.pairs [ i ];

		if ( one.kind == pairing_kind::WRITTEN || one.kind == pairing_kind::CONSTANT || one.kind == pairing_kind::JOINED )
			continue;

		s.worth -= pairing_apart ( s, one, one.first ) > 0 ? 1 : 0;
		s.worth -= pairing_apart ( s, one, one.second ) > 0 ? PAIRING_JOINS : 0;

	}

	if ( s.worth > 0 )
		return true;

	pairing_undo ( s, kept );

	return false;

}

void code::pairing_seeds ( pairing_state& s, int32_t block ) {

	const ir_function& from = *s.into;
	stock::list < int32_t > writes;

	for ( int32_t at : from.blocks [ block ].code )
		if ( from.values [ at ].op == ir_op::STORE && from.values [ from.values [ at ].b ].type == ir_type::F32 && ( from.values [ at ].flags & IR_VOLATILE ) == 0 )
			writes.push ( at );

	for ( int32_t i = 0; i < writes.count ( ); i++ )
		for ( int32_t k = stock::max ( i - PAIRING_MOST_APART, 0 ); k < stock::min ( i + PAIRING_MOST_APART, writes.count ( ) ); k++ )
			if ( s.pair_of [ writes [ i ] ] < 0 && s.pair_of [ writes [ k ] ] < 0 && pairing_next_to ( s, writes [ i ], writes [ k ] ) )
				pairing_try ( s, writes [ i ], writes [ k ] );

}

void code::pairing_ready ( pairing_state& s, int32_t pair ) {

	ir_function& into = *s.into;
	const pairing_pair& one = s.pairs [ pair ];

	if ( one.ready || ( one.kind != pairing_kind::CONSTANT && one.kind != pairing_kind::JOINED ) )
		return;

	ir_instruction& made = into.values [ one.value ];

	if ( one.kind == pairing_kind::CONSTANT ) {

		made.op = ir_op::CONSTANT;
		made.number = static_cast < int64_t > ( static_cast < uint64_t > ( static_cast < uint32_t > ( into.values [ one.first ].number ) ) | static_cast < uint64_t > ( into.values [ one.second ].number ) << 32 );
		made.block = -1;

	} else {

		made.op = ir_op::LANES;
		made.number = PAIRING_JOIN;
		made.a = one.first;
		made.b = one.second;
		into.blocks [ one.block ].code.push ( one.value );

	}

	s.pairs [ pair ].ready = true;

}

void code::pairing_emit ( pairing_state& s, int32_t pair ) {

	ir_function& into = *s.into;
	const pairing_pair one = s.pairs [ pair ];
	const ir_instruction first = into.values [ one.first ];
	int32_t flip = first.op == ir_op::FNEG ? ir_constant ( into, ir_type::F64, static_cast < int64_t > ( 0x8000000080000000ull ) ) : -1;

	if ( one.left >= 0 )
		pairing_ready ( s, one.left );

	if ( one.right >= 0 )
		pairing_ready ( s, one.right );

	ir_instruction& made = into.values [ one.value ];

	made.op = ir_op::LANES;
	made.a = one.left >= 0 ? s.pairs [ one.left ].value : first.a;
	made.b = one.right >= 0 ? s.pairs [ one.right ].value : flip;

	switch ( first.op ) {

		case ir_op::FADD: made.number = IR_LANES_BOTH | 0x58; break;
		case ir_op::FSUB: made.number = IR_LANES_BOTH | 0x5C; break;
		case ir_op::FMUL: made.number = IR_LANES_BOTH | 0x59; break;
		case ir_op::FDIV: made.number = IR_LANES_BOTH | 0x5E; break;
		case ir_op::FLEAST: made.number = IR_LANES_BOTH | 0x5D; break;
		case ir_op::FMOST: made.number = IR_LANES_BOTH | 0x5F; break;
		case ir_op::FSQRT: made.number = 0x51; break;
		case ir_op::FNEG: made.number = PAIRING_FLIP; break;
		case ir_op::LOAD: made.op = ir_op::LOAD; break;

		case ir_op::STORE:

			made.op = ir_op::STORE;
			made.type = ir_type::NONE;
			made.a = first.a;
			made.b = s.pairs [ one.left ].value;

			break;

		default:

			made.op = ir_op::PHI;
			made.a = -1;
			made.first = into.operands.count ( );
			made.count = first.count;

			for ( int32_t i = 0; i < first.count; i++ ) {

				int32_t before = into.operands [ first.first + i * 2 ];

				into.operands.push ( before );
				into.operands.push ( s.pairs [ one.incoming [ i ] ].value );

			}

			break;

	}

	into.blocks [ one.block ].code.push ( one.value );

}

void code::pairing_split ( pairing_state& s, const pairing_pair& pair ) {

	ir_function& into = *s.into;
	const int32_t values [ 2 ] = { pair.first, pair.second };

	for ( int32_t i = 0; i < 2; i++ ) {

		ir_instruction& one = into.values [ values [ i ] ];
		bool wanted = pair.kind != pairing_kind::WRITTEN && pairing_apart ( s, pair, values [ i ] ) > 0;
		ir_instruction made;

		made.op = !wanted ? ir_op::NOP : i == 0 ? ir_op::BITS : ir_op::LANES;
		made.type = one.type;
		made.place = one.place;
		made.block = wanted ? pair.block : -1;
		made.a = wanted ? pair.value : -1;

		if ( wanted && i == 1 )
			made.number = PAIRING_SECOND | static_cast < int64_t > ( PAIRING_SECOND_LANES ) << IR_LANES_BYTE_AT;

		one = made;

		if ( !wanted )
			continue;

		into.blocks [ pair.block ].code.push ( values [ i ] );
		s.halves.emplace ( ).value = values [ i ];

	}

}

void code::pairing_block ( pairing_state& s, int32_t block ) {

	ir_function& into = *s.into;
	const stock::list < int32_t > code = into.blocks [ block ].code;
	stock::list < int32_t > merged;

	into.blocks [ block ].code.clear ( );

	for ( int32_t i = 0; i < code.count ( ); i++ ) {

		int32_t at = code [ i ];
		int32_t pair = s.pair_of [ at ];

		if ( into.values [ at ].op != ir_op::PHI ) {

			for ( int32_t one : merged )
				pairing_split ( s, s.pairs [ one ] );

			merged.clear ( );

		}

		if ( i == code.count ( ) - 1 )
			for ( const pairing_pair& one : s.pairs )
				if ( one.kind == pairing_kind::MERGED )
					for ( int32_t from : one.incoming )
						if ( s.pairs [ from ].block == block || s.pairs [ from ].kind == pairing_kind::CONSTANT )
							pairing_ready ( s, from );

		if ( pair < 0 ) {

			into.blocks [ block ].code.push ( at );

			continue;

		}

		if ( i != pairing_late ( s, s.pairs [ pair ] ) )
			continue;

		pairing_emit ( s, pair );

		if ( s.pairs [ pair ].kind == pairing_kind::MERGED )
			merged.push ( pair );
		else
			pairing_split ( s, s.pairs [ pair ] );

	}

}

void code::pairing_uses ( pairing_state& s ) {

	const ir_function& from = *s.into;
	stock::list < int32_t > half_of;
	stock::list < int32_t* > operands;

	half_of.fill ( from.values.count ( ), -1 );

	for ( int32_t i = 0; i < s.halves.count ( ); i++ )
		half_of [ s.halves [ i ].value ] = i;

	auto note = [ & ] ( int32_t value, int32_t block, int32_t place ) {

		if ( half_of [ value ] < 0 )
			return;

		pairing_half& half = s.halves [ half_of [ value ] ];

		if ( half.block >= 0 && half.block != block )
			half.place = -1;
		else
			half.place = half.block < 0 ? place : stock::min ( half.place, place );

		half.block = block;

	};

	for ( int32_t b = 0; b < from.blocks.count ( ); b++ ) {

		for ( int32_t i = 0; i < from.blocks [ b ].code.count ( ); i++ ) {

			const ir_instruction& one = from.values [ from.blocks [ b ].code [ i ] ];

			if ( one.op != ir_op::PHI ) {

				ssa_operands ( *s.into, from.blocks [ b ].code [ i ], operands );

				for ( const int32_t* operand : operands )
					note ( *operand, b, i );

				continue;

			}

			for ( int32_t k = 0; k < one.count; k++ ) {

				int32_t before = from.operands [ one.first + k * 2 ];

				note ( from.operands [ one.first + k * 2 + 1 ], before, from.blocks [ before ].code.count ( ) - 1 );

			}

		}

	}

}

void code::pairing_sink ( pairing_state& s ) {

	ir_function& into = *s.into;
	ssa_graph graph;
	flow_loops loops;
	stock::list < int32_t > waiting;
	stock::list < uint8_t > moved;

	ssa_build_graph ( into, graph );
	graph_loops ( graph, loops );
	pairing_uses ( s );
	waiting.fill ( into.values.count ( ), -1 );
	moved.fill ( into.values.count ( ), 0 );

	for ( int32_t i = 0; i < s.halves.count ( ); i++ ) {

		pairing_half& half = s.halves [ i ];
		ir_instruction& one = into.values [ half.value ];

		if ( half.place < 0 || loops.of [ half.block ] != loops.of [ one.block ] )
			continue;

		int32_t& first = waiting [ into.blocks [ half.block ].code [ half.place ] ];

		half.next = first;
		first = i;
		moved [ half.value ] = 1;
		one.block = half.block;

	}

	for ( ir_block& block : into.blocks ) {

		const stock::list < int32_t > code = stock::move ( block.code );

		block.code.clear ( );

		for ( int32_t at : code ) {

			for ( int32_t i = waiting [ at ]; i >= 0; i = s.halves [ i ].next )
				block.code.push ( s.halves [ i ].value );

			if ( !moved [ at ] )
				block.code.push ( at );

		}

	}

}

void code::pairing_run ( ir_function& into ) {

	pairing_state s;

	s.into = &into;
	pairing_study ( s );

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ )
		if ( into.blocks [ b ].alive )
			pairing_seeds ( s, b );

	if ( s.pairs.empty ( ) )
		return;

	for ( pairing_pair& pair : s.pairs ) {

		ir_instruction made;

		made.type = ir_type::F64;
		made.block = pair.block;
		made.place = into.values [ pair.first ].place;
		pair.value = into.values.count ( );
		into.values.push ( made );

	}

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ )
		if ( into.blocks [ b ].alive )
			pairing_block ( s, b );

	pairing_sink ( s );

}