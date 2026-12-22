#include "code/compile/middle/repeats/repeats.h"

bool code::repeats_is_pure ( const ir_instruction& one ) {

	bool plain = one.op >= ir_op::ADD && one.op <= ir_op::FSQRT;
	bool changes = one.op >= ir_op::EXTEND_S && one.op <= ir_op::SELECT;
	bool counts = one.op >= ir_op::MUL_HIGH_S && one.op <= ir_op::REVERSE_BITS;

	return one.type != ir_type::B && ( plain || changes || counts );

}

int32_t code::repeats_slot ( const repeats_state& s, const ir_instruction& one ) {

	uint64_t key = static_cast < uint64_t > ( one.op ) * 31 + static_cast < uint64_t > ( one.type );

	key = key * 0x9E3779B97F4A7C15ull + static_cast < uint32_t > ( one.a );
	key = key * 0x9E3779B97F4A7C15ull + static_cast < uint32_t > ( one.b );
	key = key * 0x9E3779B97F4A7C15ull + static_cast < uint32_t > ( one.c );
	key = key * 0x9E3779B97F4A7C15ull + static_cast < uint64_t > ( one.number );

	return static_cast < int32_t > ( ( key ^ ( key >> 32 ) ) & static_cast < uint64_t > ( s.heads.count ( ) - 1 ) );

}

int32_t code::repeats_enter ( repeats_state& s, int32_t value ) {

	const ir_instruction& one = s.into->values [ value ];
	int32_t slot = repeats_slot ( s, one );

	for ( int32_t walk = s.heads [ slot ]; walk >= 0; walk = s.next [ walk ] ) {

		const ir_instruction& other = s.into->values [ walk ];

		if ( other.op == one.op && other.type == one.type && other.a == one.a && other.b == one.b && other.c == one.c && other.number == one.number )
			return walk;

	}

	s.next [ value ] = s.heads [ slot ];
	s.heads [ slot ] = value;
	s.entered.push ( slot );

	return value;

}

void code::repeats_replace ( repeats_state& s, int32_t value, int32_t by ) {

	s.forward [ value ] = by;
	s.removed [ value ] = 1;
	s.changed = true;

}

void code::repeats_constants ( repeats_state& s ) {

	for ( int32_t v = 0; v < s.into->values.count ( ); v++ ) {

		ir_op op = s.into->values [ v ].op;

		if ( op != ir_op::CONSTANT && op != ir_op::SYMBOL && op != ir_op::PARAMETER )
			continue;

		int32_t first = repeats_enter ( s, v );

		if ( first != v )
			s.forward [ v ] = first;

	}

	ssa_forward ( *s.into, s.forward );

}

code::repeats_place code::repeats_place_of ( const ir_function& from, int32_t address, int64_t size ) {

	repeats_place made { address, 0, size };

	while ( from.values [ made.base ].op == ir_op::ADD && from.values [ from.values [ made.base ].b ].op == ir_op::CONSTANT ) {

		made.offset += from.values [ from.values [ made.base ].b ].number;
		made.base = from.values [ made.base ].a;

	}

	return made;

}

void code::repeats_open ( repeats_state& s ) {

	ir_function& into = *s.into;
	stock::list < int32_t* > operands;
	int32_t* first = nullptr;
	int32_t count = 0;

	s.open.fill ( into.values.count ( ), 1 );

	for ( int32_t v = 0; v < into.values.count ( ); v++ )
		s.open [ v ] = into.values [ v ].op == ir_op::SLOT && v != into.exception_slot ? 0 : 1;

	for ( const ir_block& block : into.blocks ) {

		for ( int32_t at : block.code ) {

			const ir_instruction& one = into.values [ at ];
			bool reaches = !( one.flags & IR_VOLATILE ) && ( one.op == ir_op::LOAD || one.op == ir_op::STORE || one.op == ir_op::COPY_MEMORY || one.op == ir_op::ZERO_MEMORY );
			bool steps = one.op == ir_op::ADD && into.values [ one.b ].op == ir_op::CONSTANT;

			ssa_operands ( into, at, first, count, operands );

			for ( int32_t* operand : operands )
				if ( !( steps || ( reaches && ( operand == &one.a || ( one.op == ir_op::COPY_MEMORY && operand == &one.b ) ) ) ) )
					s.open [ repeats_place_of ( into, *operand, 0 ).base ] = 1;

		}

	}

}

void code::repeats_addresses ( ir_function& into ) {

	for ( const ir_block& block : into.blocks ) {

		for ( int32_t at : block.code ) {

			if ( into.values [ at ].op != ir_op::ADD || into.values [ at ].type != ir_type::I64 )
				continue;

			repeats_place place = repeats_place_of ( into, at, 0 );

			if ( place.base == at || place.base == into.values [ at ].a )
				continue;

			int32_t offset = ir_constant ( into, ir_type::I64, place.offset );

			into.values [ at ].a = place.base;
			into.values [ at ].b = offset;

		}

	}

}

bool code::repeats_meet ( const repeats_state& s, const repeats_place& a, const repeats_place& b ) {

	if ( a.base == b.base )
		return a.offset < b.offset + b.size && b.offset < a.offset + a.size;

	ir_op left = s.into->values [ a.base ].op;
	ir_op right = s.into->values [ b.base ].op;
	bool named = ( left == ir_op::SLOT && ( right == ir_op::SLOT || right == ir_op::SYMBOL ) ) || ( left == ir_op::SYMBOL && right == ir_op::SLOT );

	return s.open [ a.base ] && s.open [ b.base ] && !named;

}

void code::repeats_forget ( const repeats_state& s, stock::list < repeats_held >& held, const repeats_place& written ) {

	int32_t kept = 0;

	for ( int32_t i = 0; i < held.count ( ); i++ )
		if ( written.base < 0 ? s.open [ held [ i ].place.base ] == 0 : !repeats_meet ( s, held [ i ].place, written ) )
			held [ kept++ ] = held [ i ];

	held.cut ( kept );

}

void code::repeats_memory ( repeats_state& s, stock::list < repeats_held >& held, int32_t value ) {

	const ir_instruction& one = s.into->values [ value ];
	bool loads = one.op == ir_op::LOAD;
	ir_type type = loads ? one.type : one.op == ir_op::STORE ? s.into->values [ one.b ].type : ir_type::NONE;
	repeats_place place;

	if ( one.flags & IR_VOLATILE )
		return repeats_forget ( s, held, place );

	place = repeats_place_of ( *s.into, one.a, type != ir_type::NONE ? ir_size ( type ) : one.number );

	if ( loads ) {

		for ( const repeats_held& kept : held )
			if ( kept.place.base == place.base && kept.place.offset == place.offset && kept.type == type )
				return repeats_replace ( s, value, kept.value );

	} else {

		repeats_forget ( s, held, place );

	}

	if ( type != ir_type::NONE && type != ir_type::B && held.count ( ) < REPEATS_MOST_HELD )
		held.push ( { place, type, loads ? value : one.b } );

}

void code::repeats_block ( repeats_state& s, int32_t block ) {

	ir_function& into = *s.into;
	stock::list < repeats_held > held;
	stock::list < int32_t* > operands;
	int32_t* first = nullptr;
	int32_t count = 0;

	if ( s.graph.predecessors [ block ].count ( ) == 1 )
		held = s.held [ s.graph.predecessors [ block ] [ 0 ] ];

	for ( int32_t at : into.blocks [ block ].code ) {

		ssa_operands ( into, at, first, count, operands );

		for ( int32_t* operand : operands )
			*operand = ssa_resolve ( s.forward, *operand );

		const ir_instruction& one = into.values [ at ];

		if ( one.op == ir_op::LOAD || one.op == ir_op::STORE || one.op == ir_op::COPY_MEMORY || one.op == ir_op::ZERO_MEMORY ) {

			repeats_memory ( s, held, at );

		} else if ( repeats_is_pure ( one ) ) {

			int32_t same = repeats_enter ( s, at );

			if ( same != at )
				repeats_replace ( s, at, same );

		} else if ( ir_has_effect ( one.op ) && !ir_is_terminator ( one.op ) ) {

			repeats_forget ( s, held, { } );

		}

	}

	s.held [ block ] = stock::move ( held );

}

bool code::repeats_remove ( ir_function& into ) {

	repeats_state s;
	stock::list < int32_t > frames;
	stock::list < int32_t > marks;
	int32_t slots = 64;

	repeats_addresses ( into );
	s.into = &into;

	while ( slots < into.values.count ( ) )
		slots *= 2;

	s.heads.fill ( slots, -1 );
	s.next.fill ( into.values.count ( ), -1 );
	s.forward.fill ( into.values.count ( ), -1 );
	s.removed.fill ( into.values.count ( ), 0 );
	s.held.resize ( into.blocks.count ( ) );
	repeats_constants ( s );
	repeats_open ( s );
	ssa_build_graph ( into, s.graph );
	frames.push ( into.entry );

	while ( !frames.empty ( ) ) {

		int32_t block = frames.back ( );

		frames.pop ( );

		if ( block < 0 ) {

			for ( ; s.entered.count ( ) > marks.back ( ); s.entered.pop ( ) )
				s.heads [ s.entered.back ( ) ] = s.next [ s.heads [ s.entered.back ( ) ] ];

			marks.pop ( );

			continue;

		}

		marks.push ( s.entered.count ( ) );
		frames.push ( -1 );
		repeats_block ( s, block );

		for ( int32_t child : s.graph.children [ block ] )
			frames.push ( child );

	}

	if ( !s.changed )
		return false;

	ssa_remove_marked ( into, s.removed );
	ssa_forward ( into, s.forward );

	return true;

}