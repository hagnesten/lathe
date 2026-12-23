#include "code/compile/middle/splitting/splitting.h"
#include "code/compile/middle/ssa/ssa.h"
#include "stock/essentials/basics/basics.h"

void code::splitting_trace ( splitting_state& s ) {

	ir_function& into = *s.into;
	bool changed = true;

	s.root.fill ( into.values.count ( ), -1 );
	s.offset.fill ( into.values.count ( ), 0 );
	s.slot_of.fill ( into.values.count ( ), -1 );

	for ( int32_t v = 0; v < into.values.count ( ); v++ ) {

		const ir_instruction& one = into.values [ v ];

		if ( one.op != ir_op::SLOT || one.number > SPLITTING_MOST_SIZE || ( one.flags & IR_VOLATILE ) || v == into.exception_slot )
			continue;

		s.root [ v ] = v;
		s.slot_of [ v ] = s.slots.count ( );
		s.slots.emplace ( ).fine = true;

	}

	while ( changed ) {

		changed = false;

		for ( const ir_block& block : into.blocks ) {

			for ( int32_t at : block.code ) {

				const ir_instruction& one = into.values [ at ];

				if ( s.root [ at ] >= 0 || one.op != ir_op::ADD || s.root [ one.a ] < 0 || into.values [ one.b ].op != ir_op::CONSTANT )
					continue;

				s.root [ at ] = s.root [ one.a ];
				s.offset [ at ] = s.offset [ one.a ] + into.values [ one.b ].number;
				changed = true;

			}

		}

	}

}

void code::splitting_refuse ( splitting_state& s, int32_t value ) {

	if ( value >= 0 && s.root [ value ] >= 0 )
		s.slots [ s.slot_of [ s.root [ value ] ] ].fine = false;

}

int32_t code::splitting_find ( const splitting_state& s, int32_t value ) {

	int32_t slot = s.root [ value ] >= 0 ? s.slot_of [ s.root [ value ] ] : -1;

	return slot >= 0 && s.slots [ slot ].fine ? slot : -1;

}

void code::splitting_check ( splitting_state& s ) {

	ir_function& into = *s.into;
	stock::list < int32_t* > operands;

	for ( const ir_block& block : into.blocks ) {

		for ( int32_t at : block.code ) {

			const ir_instruction& one = into.values [ at ];
			bool copies = one.op == ir_op::COPY_MEMORY;
			bool reaches = copies || one.op == ir_op::ZERO_MEMORY || one.op == ir_op::LOAD || one.op == ir_op::STORE;
			int64_t size = one.op == ir_op::LOAD ? ir_size ( one.type ) : one.op == ir_op::STORE ? ir_size ( into.values [ one.b ].type ) : one.number;

			if ( s.root [ at ] >= 0 )
				continue;

			ssa_operands ( into, at, operands );

			for ( int32_t* operand : operands ) {

				int32_t value = *operand;
				bool address = reaches && ( operand == &one.a || ( copies && operand == &one.b ) );

				if ( s.root [ value ] >= 0 && ( !address || ( one.flags & IR_VOLATILE ) || s.offset [ value ] < 0 || s.offset [ value ] + size > into.values [ s.root [ value ] ].number ) )
					splitting_refuse ( s, value );

			}

			if ( copies && s.root [ one.a ] >= 0 && s.root [ one.a ] == s.root [ one.b ] )
				splitting_refuse ( s, one.a );

		}

	}

}

bool code::splitting_cover ( splitting_slot& slot, int64_t start, int64_t end, ir_type type ) {

	splitting_piece made { start, end, type };
	bool same = false;
	int32_t kept = 0;

	for ( int32_t i = 0; i < slot.pieces.count ( ); i++ ) {

		const splitting_piece one = slot.pieces [ i ];

		if ( one.end <= made.start || one.start >= made.end ) {

			slot.pieces [ kept++ ] = one;

			continue;

		}

		slot.mixed = slot.mixed || one.type != type;

		if ( one.start <= start && one.end >= end && ( one.type == ir_type::NONE || ( one.start == start && one.end == end && type != ir_type::NONE && ( one.type == type || end - start <= 8 ) ) ) )
			return false;

		same = one.start == start && one.end == end;
		made.start = stock::min ( made.start, one.start );
		made.end = stock::max ( made.end, one.end );
		made.type = same && end - start <= 8 ? made.type : ir_type::NONE;

	}

	slot.pieces.cut ( kept );
	slot.pieces.push ( made );

	return true;

}

bool code::splitting_edge ( splitting_slot& slot, int64_t at ) {

	for ( int64_t edge : slot.edges )
		if ( edge == at )
			return false;

	slot.edges.push ( at );

	return true;

}

void code::splitting_reach ( splitting_state& s, int32_t address, int64_t size ) {

	int32_t slot = splitting_find ( s, address );

	if ( slot < 0 )
		return;

	s.slots [ slot ].copied = true;
	splitting_edge ( s.slots [ slot ], s.offset [ address ] );
	splitting_edge ( s.slots [ slot ], s.offset [ address ] + size );

}

bool code::splitting_loosen ( splitting_state& s, int32_t address, int64_t size ) {

	int32_t slot = splitting_find ( s, address );
	bool changed = false;

	if ( slot < 0 )
		return false;

	int64_t start = s.offset [ address ];
	int64_t end = start + size;

	for ( int32_t i = 0; i < s.slots [ slot ].pieces.count ( ); i++ ) {

		const splitting_piece one = s.slots [ slot ].pieces [ i ];

		if ( ( one.start < start && one.end > start ) || ( one.start < end && one.end > end ) )
			changed = splitting_cover ( s.slots [ slot ], one.start, one.end, ir_type::NONE ) || changed;

	}

	return changed;

}

bool code::splitting_mirror ( splitting_state& s, int32_t from, int64_t from_offset, int32_t to, int64_t to_offset, int64_t size ) {

	bool changed = false;

	for ( int32_t i = 0; i < s.slots [ from ].edges.count ( ); i++ ) {

		int64_t edge = s.slots [ from ].edges [ i ];

		if ( edge > from_offset && edge < from_offset + size )
			changed = splitting_edge ( s.slots [ to ], edge - from_offset + to_offset ) || changed;

	}

	for ( int32_t i = 0; i < s.slots [ from ].pieces.count ( ); i++ ) {

		const splitting_piece one = s.slots [ from ].pieces [ i ];
		int64_t start = stock::max ( one.start, from_offset );
		int64_t end = stock::min ( one.end, from_offset + size );

		if ( start >= end )
			continue;

		bool whole = start == one.start && end == one.end;

		if ( !whole )
			changed = splitting_cover ( s.slots [ from ], one.start, one.end, ir_type::NONE ) || changed;

		changed = splitting_cover ( s.slots [ to ], start - from_offset + to_offset, end - from_offset + to_offset, whole ? one.type : ir_type::NONE ) || changed;

	}

	return changed;

}

void code::splitting_spread ( splitting_state& s ) {

	bool changed = true;

	while ( changed ) {

		changed = false;

		for ( int32_t at : s.blocks ) {

			const ir_instruction& one = s.into->values [ at ];

			changed = splitting_loosen ( s, one.a, one.number ) || changed;

			if ( one.op != ir_op::COPY_MEMORY )
				continue;

			int32_t to = splitting_find ( s, one.a );
			int32_t from = splitting_find ( s, one.b );

			changed = splitting_loosen ( s, one.b, one.number ) || changed;

			if ( to < 0 || from < 0 )
				continue;

			changed = splitting_mirror ( s, from, s.offset [ one.b ], to, s.offset [ one.a ], one.number ) || changed;
			changed = splitting_mirror ( s, to, s.offset [ one.a ], from, s.offset [ one.b ], one.number ) || changed;

		}

	}

}

void code::splitting_fill ( splitting_slot& slot, int64_t size ) {

	int64_t at = 0;

	while ( at < size ) {

		int64_t next = size;
		int64_t past = -1;

		for ( const splitting_piece& one : slot.pieces ) {

			if ( one.start <= at && one.end > at )
				past = one.end;
			else if ( one.start > at )
				next = stock::min ( next, one.start );

		}

		for ( int64_t edge : slot.edges )
			if ( edge > at )
				next = stock::min ( next, edge );

		if ( past >= 0 ) {

			at = past;

			continue;

		}

		int64_t room = 8;

		while ( at % room != 0 || at + room > next )
			room /= 2;

		slot.pieces.push ( { at, at + room, room == 8 ? ir_type::I64 : room == 4 ? ir_type::I32 : room == 2 ? ir_type::I16 : ir_type::I8 } );
		at += room;

	}

}

const code::splitting_piece& code::splitting_piece_at ( const splitting_slot& slot, int64_t offset ) {

	int32_t found = 0;

	while ( offset < slot.pieces [ found ].start || offset >= slot.pieces [ found ].end )
		found++;

	return slot.pieces [ found ];

}

void code::splitting_access ( splitting_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	const splitting_piece piece = splitting_piece_at ( s.slots [ splitting_find ( s, one.a ) ], s.offset [ one.a ] );
	bool loads = one.op == ir_op::LOAD;
	ir_type type = loads ? one.type : into.values [ one.b ].type;
	int32_t address = ir_offset ( into, piece.slot, s.offset [ one.a ] - piece.start );

	if ( piece.type == ir_type::NONE || piece.type == type ) {

		into.values [ value ].a = address;
		into.blocks [ into.current ].code.push ( value );

	} else if ( loads ) {

		int32_t loaded = ir_load ( into, piece.type, address );

		into.values [ value ].op = ir_op::BITS;
		into.values [ value ].a = loaded;
		into.blocks [ into.current ].code.push ( value );

	} else {

		into.values [ value ].a = address;
		into.values [ value ].b = ir_add ( into, ir_op::BITS, piece.type, one.b );
		into.blocks [ into.current ].code.push ( value );

	}

}

void code::splitting_block ( splitting_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	bool copies = one.op == ir_op::COPY_MEMORY;
	int32_t to = splitting_find ( s, one.a );
	int32_t from = copies ? splitting_find ( s, one.b ) : -1;
	int32_t led = to >= 0 ? to : from;
	int64_t first = s.offset [ to >= 0 ? one.a : one.b ];

	auto side = [ & ] ( int32_t slot, int32_t address, int64_t at ) {

		if ( slot < 0 )
			return ir_offset ( into, address, at );

		const splitting_piece& piece = splitting_piece_at ( s.slots [ slot ], s.offset [ address ] + at );

		return ir_offset ( into, piece.slot, s.offset [ address ] + at - piece.start );

	};

	for ( const splitting_piece& piece : s.slots [ led ].pieces ) {

		int64_t start = stock::max ( piece.start, first ) - first;
		int64_t end = stock::min ( piece.end, first + one.number ) - first;

		if ( start >= end )
			continue;

		int32_t target = side ( to, one.a, start );

		if ( copies && piece.type != ir_type::NONE ) {

			ir_type held = from >= 0 ? splitting_piece_at ( s.slots [ from ], s.offset [ one.b ] + start ).type : piece.type;
			int32_t loaded = ir_load ( into, held, side ( from, one.b, start ) );

			ir_store ( into, target, held == piece.type ? loaded : ir_add ( into, ir_op::BITS, piece.type, loaded ) );

		} else if ( copies )
			ir_copy_memory ( into, target, side ( from, one.b, start ), end - start );
		else if ( piece.type != ir_type::NONE )
			ir_store ( into, target, ir_constant ( into, piece.type, 0 ) );
		else
			ir_zero_memory ( into, target, end - start );

	}

	into.values [ value ].op = ir_op::NOP;

}

void code::splitting_rewrite ( splitting_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction& one = into.values [ value ];
	bool blocks = one.op == ir_op::COPY_MEMORY || one.op == ir_op::ZERO_MEMORY;
	bool reached = ( blocks || one.op == ir_op::LOAD || one.op == ir_op::STORE ) && splitting_find ( s, one.a ) >= 0;

	into.place = one.place;

	if ( blocks && ( reached || ( one.op == ir_op::COPY_MEMORY && splitting_find ( s, one.b ) >= 0 ) ) )
		splitting_block ( s, value );
	else if ( reached )
		splitting_access ( s, value );
	else if ( value < s.root.count ( ) && s.root [ value ] >= 0 && splitting_find ( s, value ) >= 0 )
		into.values [ value ].op = ir_op::NOP;
	else
		into.blocks [ into.current ].code.push ( value );

}

bool code::splitting_run ( ir_function& into ) {

	splitting_state s;
	bool any = false;

	s.into = &into;
	splitting_trace ( s );
	splitting_check ( s );

	for ( const ir_block& block : into.blocks ) {

		for ( int32_t at : block.code ) {

			const ir_instruction& one = into.values [ at ];
			if ( one.op == ir_op::COPY_MEMORY || one.op == ir_op::ZERO_MEMORY ) {

				s.blocks.push ( at );
				splitting_reach ( s, one.a, one.number );

				if ( one.op == ir_op::COPY_MEMORY )
					splitting_reach ( s, one.b, one.number );

			} else if ( ( one.op == ir_op::LOAD || one.op == ir_op::STORE ) && splitting_find ( s, one.a ) >= 0 ) {

				ir_type type = one.op == ir_op::LOAD ? one.type : into.values [ one.b ].type;

				splitting_cover ( s.slots [ splitting_find ( s, one.a ) ], s.offset [ one.a ], s.offset [ one.a ] + ir_size ( type ), type == ir_type::B ? ir_type::NONE : type );

			}

		}

	}

	splitting_spread ( s );

	for ( int32_t v = 0; v < s.root.count ( ); v++ )
		if ( s.slot_of [ v ] >= 0 && s.slots [ s.slot_of [ v ] ].pieces.empty ( ) && into.values [ v ].number > SPLITTING_MOST_CARRIED )
			splitting_refuse ( s, v );

	for ( int32_t v = 0; v < s.root.count ( ); v++ )
		if ( s.slot_of [ v ] >= 0 && splitting_find ( s, v ) >= 0 && s.slots [ s.slot_of [ v ] ].copied )
			splitting_fill ( s.slots [ s.slot_of [ v ] ], into.values [ v ].number );

	splitting_spread ( s );

	for ( int32_t v = 0; v < s.root.count ( ); v++ ) {

		int32_t slot = s.slot_of [ v ] >= 0 ? splitting_find ( s, v ) : -1;

		if ( slot < 0 )
			continue;

		int32_t count = s.slots [ slot ].pieces.count ( );

		s.slots [ slot ].fine = count <= SPLITTING_MOST_PIECES && ( count > 1 || ( ( s.slots [ slot ].copied || s.slots [ slot ].mixed ) && s.slots [ slot ].pieces [ 0 ].type != ir_type::NONE ) );

		for ( int32_t i = 0; i < count && s.slots [ slot ].fine; i++ ) {

			splitting_piece& piece = s.slots [ slot ].pieces [ i ];
			int64_t align = into.values [ v ].extra;

			while ( piece.start % align != 0 )
				align /= 2;

			piece.slot = ir_slot ( into, piece.end - piece.start, static_cast < int32_t > ( align ) );
			any = true;

		}

	}

	if ( !any )
		return false;

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

		stock::list < int32_t > code = stock::move ( into.blocks [ b ].code );

		into.blocks [ b ].code.clear ( );
		into.current = b;

		for ( int32_t at : code )
			splitting_rewrite ( s, at );

	}

	return true;

}