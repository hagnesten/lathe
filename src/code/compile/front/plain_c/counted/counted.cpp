#include "code/compile/front/plain_c/counted/counted.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/rooms/rooms.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

bool code::counted_reads ( translation& t, int64_t& length ) {

	int32_t close = read_close_of ( t, t.at - 1 );

	while ( read_take ( t, KEYWORD_STATIC ) || read_take ( t, KEYWORD_CONST ) || read_take ( t, KEYWORD_VOLATILE ) || read_take ( t, KEYWORD_RESTRICT ) )
		continue;

	if ( t.at == close || counted_is_fixed ( t ) )
		return false;

	int32_t index = t.counted_lengths.count ( );
	counted_length& made = t.counted_lengths.emplace ( );

	made.first = t.at;
	length = TYPES_LENGTH_COUNTED - index;

	if ( t.emit >= 0 && !( read_mark ( t, "*" ) && t.at + 1 == close ) )
		counted_store ( t, index );

	t.at = close;

	return true;

}

bool code::counted_is_fixed ( translation& t ) {

	int32_t start = t.at;
	int32_t failures = t.quiet_failures;
	operand value;

	t.quiet++;

	bool fixed = expressions_constant ( t, value ) && t.quiet_failures == failures && read_mark ( t, "]" );

	t.quiet--;
	t.quiet_failures = failures;
	t.at = start;

	return fixed;

}

bool code::counted_is ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	return one.kind == type_kind::ARRAY && ( one.length <= TYPES_LENGTH_COUNTED || counted_is ( t, one.base ) );

}

void code::counted_store ( translation& t, int32_t index ) {

	int32_t place = t.at;
	operand value = expressions_assignment ( t );

	if ( expressions_is_bad ( value ) )
		return;

	int32_t count = convert_materialize ( t, convert_to ( t, value, types_builtin ( type_kind::LLONG ), place, false ) );

	t.counted_lengths [ index ].slot = lower_slot ( t, 8, 8 );
	lower_store ( t, t.counted_lengths [ index ].slot, count );

}

void code::counted_settle ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );
	int32_t back = t.at;

	if ( one.kind != type_kind::ARRAY && one.kind != type_kind::POINTER )
		return;

	if ( one.kind == type_kind::ARRAY && one.length <= TYPES_LENGTH_COUNTED ) {

		int32_t index = static_cast < int32_t > ( TYPES_LENGTH_COUNTED - one.length );

		t.at = t.counted_lengths [ index ].first;
		counted_store ( t, index );
		t.at = back;

	}

	counted_settle ( t, one.base );

}

int32_t code::counted_size ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( !counted_is ( t, type ) )
		return lower_constant ( t, ir_type::I64, scopes_size ( t, type ) );

	int32_t element = counted_size ( t, one.base );
	int32_t count = one.length > TYPES_LENGTH_COUNTED ? lower_constant ( t, ir_type::I64, one.length ) : lower_load ( t, ir_type::I64, t.counted_lengths [ static_cast < int32_t > ( TYPES_LENGTH_COUNTED - one.length ) ].slot );

	return lower_add ( t, ir_op::MUL, ir_type::I64, element, count );

}

void code::counted_clear ( translation& t, int32_t room, int32_t size ) {

	int32_t left = lower_slot ( t, 8, 8 );
	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_store ( t, left, size );
	lower_jump ( t, head );
	lower_enter ( t, head );

	int32_t before = lower_load ( t, ir_type::I64, left );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, before, lower_constant ( t, ir_type::I64, 0 ) ), body, done );
	lower_enter ( t, body );

	int32_t after = lower_add ( t, ir_op::SUB, ir_type::I64, before, lower_constant ( t, ir_type::I64, 16 ) );

	lower_store ( t, left, after );
	lower_zero ( t, lower_add ( t, ir_op::ADD, ir_type::I64, room, after ), 16 );
	lower_jump ( t, head );
	lower_enter ( t, done );

}

bool code::counted_local ( translation& t, const declarator& named, int32_t type, int32_t& made ) {

	bool cleared = read_mark ( t, "=" ) && read_mark ( t, "{", 1 ) && read_mark ( t, "}", 2 );

	if ( read_mark ( t, "=" ) && !cleared ) {

		read_problem ( t, named.place, "an array whose size is counted while the program runs takes no initializer but { }" );

		return false;

	}

	int32_t held = lower_flag ( t, ir_type::I64 );
	int32_t address = lower_slot ( t, 8, 8 );
	int32_t grow = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t size = lower_add ( t, ir_op::ADD, ir_type::I64, counted_size ( t, type ), lower_constant ( t, ir_type::I64, 15 ) );
	int32_t rounded = lower_add ( t, ir_op::AND, ir_type::I64, size, lower_constant ( t, ir_type::I64, -16 ) );

	lower_branch ( t, lower_add ( t, ir_op::GT_U, ir_type::B, rounded, lower_load ( t, ir_type::I64, held ) ), grow, done );
	lower_enter ( t, grow );
	lower_store ( t, held, rounded );

	int32_t room = rooms_take ( t, rounded );

	lower_store ( t, address, room );
	lower_jump ( t, done );
	lower_enter ( t, done );

	if ( cleared ) {

		t.at += 3;
		counted_clear ( t, lower_load ( t, ir_type::I64, address ), rounded );

	}

	made = t.variables.count ( );

	variable& one = t.variables.emplace ( );

	one.name = named.name;
	one.type = type;
	one.storage = storage_kind::LOCAL;
	one.emission = t.emit;
	one.place = named.place;
	one.reference = true;
	one.address = address;

	int32_t declared = scopes_declare ( t, t.current, named.name, symbol_kind::VARIABLE );

	t.symbols [ declared ].entity = made;
	t.symbols [ declared ].type = type;

	return true;

}