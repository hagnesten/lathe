#include "code/compile/middle/gathering/gathering.h"

bool code::gathering_writes_constant ( const ir_function& from, const ir_instruction& one ) {

	return one.op == ir_op::STORE && ( one.flags & IR_VOLATILE ) == 0 && from.values [ one.b ].op == ir_op::CONSTANT && ir_size ( from.values [ one.b ].type ) <= 8;

}

bool code::gathering_meets ( const gathering_state& s, const ir_instruction& one ) {

	const ir_function& from = *s.into;
	bool loads = one.op == ir_op::LOAD;

	if ( !loads && !ir_has_effect ( one.op ) )
		return false;

	if ( ( !loads && one.op != ir_op::STORE ) || ( one.flags & IR_VOLATILE ) )
		return true;

	repeats_place place = repeats_place_of ( from, one.a, ir_size ( loads ? one.type : from.values [ one.b ].type ) );

	if ( gathering_writes_constant ( from, one ) && place.base != s.base )
		return true;

	for ( const gathering_write& write : s.writes )
		if ( repeats_meet ( s.memory, place, { s.base, write.offset, write.size } ) )
			return true;

	return false;

}

void code::gathering_add ( gathering_state& s, int32_t store ) {

	const ir_instruction& one = s.into->values [ store ];
	const ir_instruction& value = s.into->values [ one.b ];
	repeats_place place = repeats_place_of ( *s.into, one.a, ir_size ( value.type ) );
	gathering_write made { place.offset, place.size, static_cast < uint64_t > ( value.number ), store };
	int32_t at = s.writes.count ( );

	if ( place.size < 8 )
		made.bits &= ( 1ull << ( place.size * 8 ) ) - 1;

	while ( at > 0 && s.writes [ at - 1 ].offset > made.offset )
		at--;

	s.base = place.base;
	s.writes.insert ( at, made );

}

int32_t code::gathering_zeros ( const gathering_state& s, int32_t first ) {

	int64_t start = s.writes [ first ].offset;
	int64_t end = start;
	int32_t next = first;

	while ( next < s.writes.count ( ) && s.writes [ next ].offset == end && s.writes [ next ].bits == 0 )
		end += s.writes [ next++ ].size;

	if ( next - first < 2 || end - start < GATHERING_LEAST_CLEARED )
		return 0;

	ir_zero_memory ( *s.into, s.into->values [ s.writes [ first ].store ].a, end - start );

	return next - first;

}

int32_t code::gathering_join ( gathering_state& s, int32_t first, int64_t size ) {

	int64_t done = 0;
	uint64_t bits = 0;
	int32_t next = first;
	int32_t unused = static_cast < int32_t > ( 64 - size * 8 );

	while ( next < s.writes.count ( ) && s.writes [ next ].offset == s.writes [ first ].offset + done && done + s.writes [ next ].size <= size ) {

		bits |= s.writes [ next ].bits << ( done * 8 );
		done += s.writes [ next++ ].size;

	}

	int64_t number = static_cast < int64_t > ( bits << unused ) >> unused;

	if ( done != size || next - first < 2 || number != static_cast < int32_t > ( number ) )
		return 0;

	ir_type type = size == 8 ? ir_type::I64 : size == 4 ? ir_type::I32 : ir_type::I16;

	int32_t value = ir_constant ( *s.into, type, number );

	ir_store ( *s.into, s.into->values [ s.writes [ first ].store ].a, value );

	return next - first;

}

void code::gathering_flush ( gathering_state& s ) {

	ir_function& into = *s.into;
	int32_t first = 0;

	while ( first < s.writes.count ( ) ) {

		into.place = into.values [ s.writes [ first ].store ].place;

		int32_t count = gathering_zeros ( s, first );

		for ( int64_t size = 8; size > 1 && count == 0; size /= 2 )
			count = gathering_join ( s, first, size );

		if ( count == 0 ) {

			into.blocks [ into.current ].code.push ( s.writes [ first ].store );
			count = 1;

		}

		first += count;

	}

	s.writes.clear ( );

}

void code::gathering_block ( gathering_state& s, int32_t block ) {

	ir_function& into = *s.into;
	const stock::list < int32_t > code = stock::move ( into.blocks [ block ].code );

	into.current = block;
	into.blocks [ block ].code.clear ( );

	for ( int32_t at : code ) {

		if ( gathering_meets ( s, into.values [ at ] ) )
			gathering_flush ( s );

		if ( gathering_writes_constant ( into, into.values [ at ] ) )
			gathering_add ( s, at );
		else
			into.blocks [ block ].code.push ( at );

	}

}

void code::gathering_run ( ir_function& into ) {

	gathering_state s;

	s.into = &into;
	s.memory.into = &into;
	repeats_open ( s.memory );

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ )
		if ( into.blocks [ b ].alive )
			gathering_block ( s, b );

}