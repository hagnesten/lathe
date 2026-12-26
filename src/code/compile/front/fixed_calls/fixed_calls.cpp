#include "code/compile/front/fixed_calls/fixed_calls.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/atomics/atomics.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::fixed_calls_type ( translation& t, const char*& shape ) {

	char letter = *shape++;
	uint8_t qualifiers = letter == 'k' ? TYPES_CONST : letter == 'y' ? TYPES_VOLATILE : letter == 'x' ? TYPES_CONST | TYPES_VOLATILE : 0;

	if ( letter == 'p' || qualifiers != 0 )
		return types_pointer ( t.types, types_qualified ( t.types, fixed_calls_type ( t, shape ), qualifiers ) );

	if ( letter == 'C' )
		return complex_type ( t, fixed_calls_type ( t, shape ), t.at );

	if ( letter != 'a' )
		return types_builtin ( supplied_letter ( letter ) );

	int32_t list = t.symbols [ scopes_find ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, "__builtin_va_list" ) ) ].type;

	return types_kind ( t.types, list ) == type_kind::ARRAY ? types_pointer ( t.types, types_at ( t.types, list ).base ) : list;

}

code::operand code::fixed_calls ( translation& t, const supplied_function& called, int32_t place ) {

	const char* shape = called.shape;
	int32_t result = fixed_calls_type ( t, shape );
	stock::list < operand > given;
	stock::list < int32_t > values;

	while ( *shape != 0 && *shape != '.' ) {

		int32_t type = fixed_calls_type ( t, shape );

		if ( !given.empty ( ) && !read_expect ( t, "," ) )
			return expressions_bad ( );

		operand value = convert_to ( t, expressions_assignment ( t ), type, place, false );

		if ( expressions_is_bad ( value ) )
			return value;

		given.push ( value );

	}

	while ( *shape == '.' && read_take_mark ( t, "," ) ) {

		operand value = expressions_assignment ( t );

		if ( expressions_is_bad ( value ) )
			return value;

		given.push ( value );

	}

	if ( called.kind == supplied_kind::LIBRARY )
		return fixed_calls_library ( t, called, result, given, place );

	for ( const operand& value : given )
		values.push ( convert_materialize ( t, value ) );

	operand made;
	bool nothing = types_kind ( t.types, result ) == type_kind::VOID;

	made.kind = nothing ? operand_kind::NONE : operand_kind::VALUE;
	made.type = result;
	made.value = fixed_calls_lower ( t, called, nothing ? ir_type::NONE : lower_type ( t, result ), values, given.empty ( ) ? ir_type::NONE : lower_type ( t, given [ given.count ( ) - 1 ].type ) );

	return made;

}

code::operand code::fixed_calls_library ( translation& t, const supplied_function& called, int32_t result, stock::list < operand >& given, int32_t place ) {

	stock::list < int32_t > parameters;
	const char* shape = called.shape;

	fixed_calls_type ( t, shape );

	while ( *shape != 0 && *shape != '.' )
		parameters.push ( fixed_calls_type ( t, shape ) );

	int32_t found = fixed_calls_find ( t, called, types_function ( t.types, result, parameters.data ( ), parameters.count ( ), *shape == '.' ), place );
	operand made = calls_function ( t, found, -1, 0, given, place );

	if ( made.value >= 0 )
		lower_function ( t )->values [ made.value ].flags |= IR_SUPPLIED;

	return made;

}

void code::fixed_calls_name ( const translation& t, const supplied_function& called, stock::writer& out ) {

	bool wide = called.shape [ 0 ] == 'e';
	bool power = stock::equal ( called.library, FIXED_CALLS_POWER );

	for ( const char* letter = called.shape; *letter; letter++ )
		wide = *letter == 'C' ? false : wide || ( *letter == 'e' && called.shape [ 0 ] != 'd' && called.shape [ 0 ] != 'f' );

	if ( !wide || t.types.long_real_size == 8 || called.shape [ 0 ] == 'C' || called.shape [ 1 ] == 'C' ) {

		out.add ( called.library );

		return;

	}

	if ( power )
		out.add ( t.module.processor == os::processor_kind::ARM64 ? "__powitf2" : "__powixf2" );
	else
		out.add ( called.library ).letter ( 'l' );

}

int32_t code::fixed_calls_find ( translation& t, const supplied_function& called, int32_t type, int32_t place ) {

	stock::writer spelled;

	fixed_calls_name ( t, called, spelled );

	int32_t name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	int32_t hidden = names_intern ( t.names, called.name );

	for ( int32_t walk = scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, name ); walk >= 0; walk = t.symbols [ walk ].next )
		if ( t.symbols [ walk ].kind == symbol_kind::FUNCTION && ( t.c_year > 0 || t.functions [ t.symbols [ walk ].entity ].type == type ) )
			return t.symbols [ walk ].entity;

	int32_t made = scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, hidden );

	if ( made >= 0 )
		return t.symbols [ made ].entity;

	int32_t index = t.functions.count ( );
	function& added = t.functions.emplace ( );

	added.name = name;
	added.scope = ENTITIES_GLOBAL_SCOPE;
	added.type = type;
	added.flags = FUNCTION_EXTERN_C | FUNCTION_NOEXCEPT;
	added.place = place;
	t.symbols [ scopes_declare ( t, ENTITIES_GLOBAL_SCOPE, hidden, symbol_kind::FUNCTION ) ].entity = index;

	return index;

}

int32_t code::fixed_calls_lower ( translation& t, const supplied_function& called, ir_type result, const stock::list < int32_t >& values, ir_type last ) {

	switch ( called.kind ) {

		case supplied_kind::LOCKED_SWAP: return lower_add ( t, ir_op::ATOMIC_SWAP, result, values [ 0 ], values [ 1 ] );
		case supplied_kind::LOCKED_COMPARE: return lower_add ( t, ir_op::ATOMIC_CAS, result, values [ 0 ], values [ 2 ], values [ 1 ] );
		case supplied_kind::LOCKED_BEFORE: return expressions_atomic_change ( t, called.op, result, values [ 0 ], values [ 1 ] );
		case supplied_kind::PLAIN_LOAD: return expressions_atomic_load ( t, result, values [ 0 ] );
		case supplied_kind::FIND_BIT: return fixed_calls_find_bit ( t, called.op, values [ 0 ], values [ 1 ], last );
		case supplied_kind::COUNT_BITS: return fixed_calls_count_bits ( t, called.op, values [ 0 ], last );
		case supplied_kind::HIGH_HALF: return lower_add ( t, called.op, result, values [ 0 ], values [ 1 ] );
		case supplied_kind::DIVIDE_PAIR: return fixed_calls_divide_pair ( t, values [ 0 ], values [ 1 ], values [ 2 ], values [ 3 ] );
		case supplied_kind::SHIFT_PAIR: return fixed_calls_shift_pair ( t, called.op, values [ 0 ], values [ 1 ], values [ 2 ] );
		case supplied_kind::ROTATE: return fixed_calls_rotate ( t, called.op, values [ 0 ], values [ 1 ], result, last );
		case supplied_kind::CARRY: return fixed_calls_carry ( t, called.op, values [ 0 ], values [ 1 ], values [ 2 ], values [ 3 ], called.shape [ 2 ] == 'Q' ? ir_type::I64 : ir_type::I32 );

		case supplied_kind::TEST_BIT:
		case supplied_kind::CHANGE_BIT:
		case supplied_kind::LOCKED_BIT:
			return fixed_calls_test_bit ( t, values [ 0 ], values [ 1 ], last, called.kind, called.op );

		case supplied_kind::LOCKED_STEP: {

			int32_t one = lower_constant ( t, result, 1 );

			return lower_add ( t, called.op, result, expressions_atomic_change ( t, called.op, result, values [ 0 ], one ), one );

		}

		case supplied_kind::BREAK: {

			ir_listing stop;

			if ( !lower_live ( t ) )
				return -1;

			stop.bytes.push ( 0xCC );
			ir_list ( *lower_function ( t ), stock::move ( stop ), values );

			return -1;

		}

		case supplied_kind::RETURN_PLACE: {

			if ( !lower_live ( t ) )
				return -1;

			int32_t held = ir_incoming ( *lower_function ( t ), t.module.processor == os::processor_kind::ARM64 ? IR_RETURN_PLACE : -8 );

			return called.op == ir_op::LOAD ? lower_load ( t, result, held ) : held;

		}

		case supplied_kind::WHOLE_SIZE: {

			int32_t zero = lower_constant ( t, result, 0 );
			int32_t minus = lower_add ( t, ir_op::NEG, result, values [ 0 ] );

			return lower_add ( t, ir_op::SELECT, result, lower_add ( t, ir_op::LT_S, ir_type::B, values [ 0 ], zero ), minus, values [ 0 ] );

		}

		case supplied_kind::FIRST_BIT: {

			int32_t none = lower_add ( t, ir_op::EQ, ir_type::B, values [ 0 ], lower_constant ( t, last, 0 ) );
			int32_t counted = lower_add ( t, called.op, last, values [ 0 ] );

			counted = last == ir_type::I64 ? lower_add ( t, ir_op::TRUNCATE, ir_type::I32, counted ) : counted;
			counted = lower_add ( t, ir_op::ADD, ir_type::I32, counted, lower_constant ( t, ir_type::I32, 1 ) );

			return lower_add ( t, ir_op::SELECT, ir_type::I32, none, lower_constant ( t, ir_type::I32, 0 ), counted );

		}

		case supplied_kind::SIGN_BITS: {

			int32_t sign = lower_add ( t, ir_op::SHR_S, last, values [ 0 ], lower_constant ( t, last, last == ir_type::I64 ? 63 : 31 ) );
			int32_t changed = lower_add ( t, ir_op::SHL, last, lower_add ( t, ir_op::XOR, last, values [ 0 ], sign ), lower_constant ( t, last, 1 ) );
			int32_t counted = lower_add ( t, called.op, last, lower_add ( t, ir_op::OR, last, changed, lower_constant ( t, last, 1 ) ) );

			return last == ir_type::I64 ? lower_add ( t, ir_op::TRUNCATE, ir_type::I32, counted ) : counted;

		}

		case supplied_kind::ODD_BITS: {

			int32_t counted = lower_add ( t, called.op, last, values [ 0 ] );

			counted = last == ir_type::I64 ? lower_add ( t, ir_op::TRUNCATE, ir_type::I32, counted ) : counted;

			return lower_add ( t, ir_op::AND, ir_type::I32, counted, lower_constant ( t, ir_type::I32, 1 ) );

		}

		case supplied_kind::PLAIN_STORE:

			lower_store ( t, values [ 0 ], values [ 1 ] );

			return -1;

		case supplied_kind::BOTH_HALVES:

			lower_store ( t, values [ 2 ], lower_add ( t, called.op, result, values [ 0 ], values [ 1 ] ) );

			return lower_add ( t, ir_op::MUL, result, values [ 0 ], values [ 1 ] );

		case supplied_kind::SIGN_BIT: {

			ir_type width = last == ir_type::F32 ? ir_type::I32 : ir_type::I64;
			int32_t bits = lower_add ( t, ir_op::BITS, width, values [ 0 ] );

			return fixed_calls_fit ( t, lower_add ( t, ir_op::SHR_U, width, bits, lower_constant ( t, width, ir_size ( width ) * 8 - 1 ) ), width, result );

		}

		default:

			return called.op == ir_op::FENCE ? lower_add ( t, ir_op::FENCE, ir_type::NONE ) : -1;

	}

}

int32_t code::fixed_calls_fit ( translation& t, int32_t value, ir_type from, ir_type to ) {

	if ( ir_size ( from ) == ir_size ( to ) && from != ir_type::B )
		return value;

	return lower_add ( t, from != ir_type::B && ir_size ( from ) > ir_size ( to ) ? ir_op::TRUNCATE : ir_op::EXTEND_U, to, value );

}

int32_t code::fixed_calls_find_bit ( translation& t, ir_op op, int32_t index, int32_t value, ir_type width ) {

	int32_t found = lower_add ( t, op, width, value );

	if ( op == ir_op::COUNT_LEADING )
		found = lower_add ( t, ir_op::XOR, width, found, lower_constant ( t, width, ir_size ( width ) * 8 - 1 ) );

	lower_store ( t, index, fixed_calls_fit ( t, found, width, ir_type::I32 ) );

	return fixed_calls_fit ( t, lower_add ( t, ir_op::NE, ir_type::B, value, lower_constant ( t, width, 0 ) ), ir_type::B, ir_type::I8 );

}

int32_t code::fixed_calls_test_bit ( translation& t, int32_t words, int32_t index, ir_type width, supplied_kind kind, ir_op op ) {

	int32_t bits = ir_size ( width ) * 8;
	int32_t word = lower_add ( t, ir_op::SHR_S, width, index, lower_constant ( t, width, bits == 64 ? 6 : 5 ) );

	if ( bits == 32 )
		word = lower_add ( t, ir_op::EXTEND_S, ir_type::I64, word );

	int32_t address = lower_add ( t, ir_op::ADD, ir_type::I64, words, lower_add ( t, ir_op::MUL, ir_type::I64, word, lower_constant ( t, ir_type::I64, bits / 8 ) ) );
	int32_t place = lower_add ( t, ir_op::AND, width, index, lower_constant ( t, width, bits - 1 ) );
	int32_t chosen = lower_add ( t, ir_op::SHL, width, lower_constant ( t, width, 1 ), place );
	int32_t mask = op == ir_op::AND ? lower_add ( t, ir_op::NOT, width, chosen ) : chosen;
	int32_t held = kind == supplied_kind::LOCKED_BIT ? expressions_atomic_change ( t, op, width, address, mask ) : lower_load ( t, width, address );
	int32_t moved = lower_add ( t, ir_op::SHR_U, width, held, place );

	if ( kind == supplied_kind::CHANGE_BIT )
		lower_store ( t, address, lower_add ( t, op, width, held, mask ) );

	return fixed_calls_fit ( t, lower_add ( t, ir_op::AND, width, moved, lower_constant ( t, width, 1 ) ), width, ir_type::I8 );

}

int32_t code::fixed_calls_count_bits ( translation& t, ir_op op, int32_t value, ir_type width ) {

	ir_type wide = width == ir_type::I64 ? ir_type::I64 : ir_type::I32;
	int32_t bits = ir_size ( width ) * 8;
	int32_t extra = ir_size ( wide ) * 8 - bits;
	int32_t from = fixed_calls_fit ( t, value, width, wide );
	int32_t counted = lower_add ( t, op, wide, from );

	if ( op == ir_op::COUNT_LEADING && extra > 0 )
		counted = lower_add ( t, ir_op::SUB, wide, counted, lower_constant ( t, wide, extra ) );

	if ( op != ir_op::COUNT_ONES )
		counted = lower_add ( t, ir_op::SELECT, wide, lower_add ( t, ir_op::EQ, ir_type::B, from, lower_constant ( t, wide, 0 ) ), lower_constant ( t, wide, bits ), counted );

	return fixed_calls_fit ( t, counted, wide, width );

}

int32_t code::fixed_calls_divide_pair ( translation& t, int32_t high, int32_t low, int32_t divisor, int32_t rest ) {

	int32_t upper = lower_add ( t, ir_op::SHL, ir_type::I128, lower_add ( t, ir_op::EXTEND_U, ir_type::I128, high ), lower_constant ( t, ir_type::I128, 64 ) );
	int32_t whole = lower_add ( t, ir_op::OR, ir_type::I128, upper, lower_add ( t, ir_op::EXTEND_U, ir_type::I128, low ) );
	int32_t by = lower_add ( t, ir_op::EXTEND_U, ir_type::I128, divisor );

	lower_store ( t, rest, lower_add ( t, ir_op::TRUNCATE, ir_type::I64, lower_add ( t, ir_op::REM_U, ir_type::I128, whole, by ) ) );

	return lower_add ( t, ir_op::TRUNCATE, ir_type::I64, lower_add ( t, ir_op::DIV_U, ir_type::I128, whole, by ) );

}

int32_t code::fixed_calls_shift_pair ( translation& t, ir_op op, int32_t low, int32_t high, int32_t by ) {

	ir_op back = op == ir_op::SHL ? ir_op::SHR_U : ir_op::SHL;
	int32_t last = lower_constant ( t, ir_type::I64, 63 );
	int32_t count = lower_add ( t, ir_op::AND, ir_type::I64, fixed_calls_fit ( t, by, ir_type::I8, ir_type::I64 ), last );
	int32_t one = lower_constant ( t, ir_type::I64, 1 );
	int32_t moved = lower_add ( t, op, ir_type::I64, op == ir_op::SHL ? high : low, count );
	int32_t entering = lower_add ( t, back, ir_type::I64, op == ir_op::SHL ? low : high, one );

	return lower_add ( t, ir_op::OR, ir_type::I64, moved, lower_add ( t, back, ir_type::I64, entering, lower_add ( t, ir_op::XOR, ir_type::I64, count, last ) ) );

}

int32_t code::fixed_calls_rotate ( translation& t, ir_op op, int32_t value, int32_t by, ir_type width, ir_type count ) {

	ir_type wide = width == ir_type::I64 ? ir_type::I64 : ir_type::I32;
	int32_t from = fixed_calls_fit ( t, value, width, wide );
	int32_t given = fixed_calls_fit ( t, by, count, wide );
	int32_t last = lower_constant ( t, wide, ir_size ( width ) * 8 - 1 );
	int32_t moved = lower_add ( t, op, wide, from, lower_add ( t, ir_op::AND, wide, given, last ) );
	int32_t rest = lower_add ( t, ir_op::AND, wide, lower_add ( t, ir_op::NEG, wide, given ), last );

	return fixed_calls_fit ( t, lower_add ( t, ir_op::OR, wide, moved, lower_add ( t, op == ir_op::SHL ? ir_op::SHR_U : ir_op::SHL, wide, from, rest ) ), wide, width );

}

int32_t code::fixed_calls_carry ( translation& t, ir_op op, int32_t carried, int32_t left, int32_t right, int32_t out, ir_type width ) {

	int32_t before = fixed_calls_fit ( t, lower_add ( t, ir_op::NE, ir_type::B, carried, lower_constant ( t, ir_type::I8, 0 ) ), ir_type::B, width );
	int32_t first = lower_add ( t, op, width, left, right );
	int32_t whole = lower_add ( t, op, width, first, before );
	ir_op past = op == ir_op::ADD ? ir_op::LT_U : ir_op::GT_U;
	int32_t early = lower_add ( t, past, ir_type::B, first, left );
	int32_t over = lower_add ( t, ir_op::OR, ir_type::B, early, lower_add ( t, past, ir_type::B, whole, first ) );

	lower_store ( t, out, whole );

	return fixed_calls_fit ( t, over, ir_type::B, ir_type::I8 );

}