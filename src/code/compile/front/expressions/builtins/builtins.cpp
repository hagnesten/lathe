#include "code/compile/front/expressions/builtins/builtins.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/atomic_objects/atomic_objects.h"
#include "code/compile/front/expressions/atomics/atomics.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/checked/checked.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/places/places.h"
#include "code/compile/front/expressions/reals/reals.h"
#include "code/compile/front/expressions/rooms/rooms.h"
#include "code/compile/front/expressions/rest/rest.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/exceptions/guards/guards.h"
#include "code/compile/front/coroutines/running/running.h"
#include "code/compile/front/fixed_calls/fixed_calls.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/padding/padding.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/plain_c/counted/counted.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/back/arm64/arm_encode/arm_encode.h"
#include "code/compile/back/assemble/assemble.h"
#include "code/compile/back/machine/machine.h"
#include "code/compile/middle/optimize/optimize.h"
#include "code/compile/front/vectors/vectors.h"

code::operand code::expressions_sizeof ( translation& t ) {

	int32_t place = t.at;
	bool align = read_is ( t, KEYWORD_ALIGNOF );
	int32_t type = 0;

	t.at++;

	if ( !align && read_take_mark ( t, "..." ) ) {

		if ( !read_expect ( t, "(" ) )
			return expressions_bad ( );

		int32_t name_place = t.at;
		int32_t name = read_name ( t );
		int32_t found = name >= 0 ? scopes_find ( t, t.current, name ) : -1;

		read_expect ( t, ")" );

		if ( found < 0 || ( t.symbols [ found ].kind != symbol_kind::PACK && t.symbols [ found ].kind != symbol_kind::PARAMETER_PACK ) ) {

			if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TEMPLATE && t.templates [ t.symbols [ found ].entity ].variadic )
				return convert_constant ( types_size_type ( t.types ), 0 );

			if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::PARAM )
				return convert_constant ( types_size_type ( t.types ), 0 );

			read_problem ( t, name_place, "sizeof... needs a parameter pack" );

			return expressions_bad ( );

		}

		return convert_constant ( types_size_type ( t.types ), t.symbols [ found ].count );

	}

	if ( read_mark ( t, "(" ) ) {

		int32_t start = t.at;

		t.at++;
		t.alias_align = 0;
		type = declarations_try_type ( t );

		if ( type == 0 || !read_take_mark ( t, ")" ) ) {

			type = 0;
			t.at = start;

		}

	}

	int32_t aliased = type != 0 ? t.alias_align : 0;

	if ( type == 0 ) {

		bool discard = t.discard;
		bool asked = t.asks_throws;

		t.discard = true;
		t.asks_throws = false;

		operand value = expressions_unary ( t );

		t.discard = discard;
		t.asks_throws = asked;

		if ( expressions_is_bad ( value ) )
			return value;

		type = value.type;

	}

	if ( types_is_dependent ( t.types, type ) )
		return convert_constant ( types_size_type ( t.types ), 1 );

	type = types_referred ( t.types, type );

	if ( c_step ( t, type ) != 1 && !scopes_complete ( t, type, place ) )
		return expressions_bad ( );

	if ( !align && counted_is ( t, type ) ) {

		operand counted;

		counted.kind = operand_kind::VALUE;
		counted.type = types_size_type ( t.types );
		counted.value = counted_size ( t, type );

		return counted;

	}

	int64_t size = align ? scopes_align_as ( t, type, t.alias_type, aliased ) : c_step ( t, type );

	if ( size < 0 ) {

		read_problem ( t, place, "this type has no size" );

		return expressions_bad ( );

	}

	return convert_constant ( types_size_type ( t.types ), size );

}

code::operand code::expressions_fast_fail ( translation& t, int32_t place ) {

	operand given = convert_to ( t, expressions_assignment ( t ), types_builtin ( type_kind::UINT ), place, false );
	operand made;

	if ( expressions_is_bad ( given ) )
		return given;

	made.type = types_builtin ( type_kind::VOID );

	if ( !lower_live ( t ) )
		return made;

	if ( given.kind != operand_kind::CONSTANT ) {

		ir_listing stop;
		stock::list < int32_t > values;

		if ( t.module.processor == os::processor_kind::ARM64 ) {

			assemble_push32 ( stop.bytes, ARM_FAST_FAIL );
			stop.inputs.push ( ARM_X0 );

		} else {

			stop.bytes.push ( 0xCD );
			stop.bytes.push ( 0x29 );
			stop.inputs.push ( MACHINE_RCX );

		}

		values.push ( convert_materialize ( t, given ) );
		ir_list ( *lower_function ( t ), stock::move ( stop ), values );

	}

	int32_t trap = lower_add ( t, ir_op::TRAP, ir_type::NONE );

	if ( trap >= 0 && given.kind == operand_kind::CONSTANT )
		lower_function ( t )->values [ trap ].number = static_cast < int64_t > ( static_cast < uint32_t > ( given.number ) ) + 1;

	return made;

}

code::operand code::expressions_supplied ( translation& t, const supplied_function& called ) {

	int32_t place = t.at;
	bool angle = t.in_angle;

	t.at += 2;
	t.in_angle = false;

	operand made = expressions_supplied_body ( t, called, place );

	t.in_angle = angle;

	if ( expressions_is_bad ( made ) )
		read_skip_to ( t, ")" );

	if ( !read_expect ( t, ")" ) )
		return expressions_bad ( );

	made.place = place;

	return made;

}

code::operand code::expressions_supplied_body ( translation& t, const supplied_function& called, int32_t place ) {

	operand made;

	if ( called.kind >= supplied_kind::LIBRARY )
		return fixed_calls ( t, called, place );

	switch ( called.kind ) {

		case supplied_kind::OFFSET: return expressions_offset_of ( t, place );
		case supplied_kind::NOT_A_NUMBER: return expressions_not_a_number ( t, called );
		case supplied_kind::INFINITE: return convert_real ( types_builtin ( supplied_letter ( called.shape [ 0 ] ) ), __builtin_inf ( ) );
		case supplied_kind::BITS: return expressions_bits ( t, called, place );
		case supplied_kind::LANES_SHUFFLED:
		case supplied_kind::LANES_CONVERTED:
		case supplied_kind::LANES_ROOT:
			return vectors_supplied ( t, called.kind, place );

		case supplied_kind::SAME_BITS: return expressions_same_bits ( t, place );
		case supplied_kind::CHECKED: return expressions_checked ( t, called, place );
		case supplied_kind::REST_START: return expressions_rest_start ( t, place );
		case supplied_kind::REST_NEXT: return expressions_rest_next ( t, place );
		case supplied_kind::REST_COPY: return expressions_rest_copy ( t, place );

		case supplied_kind::ADDRESS: return expressions_address_of ( t, expressions_assignment ( t ), place );
		case supplied_kind::COMPLEX_PAIR: return complex_pair ( t, place );
		case supplied_kind::PADDING: return padding_zero ( t, place );
		case supplied_kind::COROUTINE_RESUME:
		case supplied_kind::COROUTINE_DESTROY:
		case supplied_kind::COROUTINE_DONE:
		case supplied_kind::COROUTINE_PROMISE:
		case supplied_kind::COROUTINE_NOTHING:
			return running_supplied ( t, called.kind, place );
		case supplied_kind::EXCEPTION_CODE:
		case supplied_kind::EXCEPTION_PLACE:
		case supplied_kind::LEFT_EARLY:
			return guards_supplied ( t, called.kind, place );
		case supplied_kind::ALIGNED: return expressions_aligned ( t, place );
		case supplied_kind::SAME_POINTER: return expressions_same_pointer ( t, place );
		case supplied_kind::ASSUMED: return expressions_assumed ( t );
		case supplied_kind::IGNORED: return expressions_ignored ( t );
		case supplied_kind::PREFETCH: return expressions_prefetched ( t );
		case supplied_kind::TYPE_CLASS: return expressions_type_class ( t );

		case supplied_kind::EVALUATING:

			made = convert_bool ( true );
			made.kind = operand_kind::VALUE;
			made.value = lower_add ( t, ir_op::EVALUATING, ir_type::B );

			return made;

		case supplied_kind::ATOMIC_LOAD:
		case supplied_kind::ATOMIC_STORE:
		case supplied_kind::ATOMIC_SWAP:
		case supplied_kind::ATOMIC_COMPARE:
		case supplied_kind::ATOMIC_BEFORE:
		case supplied_kind::ATOMIC_AFTER:
		case supplied_kind::ATOMIC_RELEASE:

			return expressions_atomic ( t, called, place );

		case supplied_kind::REAL_SIZE:
		case supplied_kind::REAL_NOT_A_NUMBER:
		case supplied_kind::REAL_INFINITE:
		case supplied_kind::REAL_INFINITE_SIGN:
		case supplied_kind::REAL_FINITE:
		case supplied_kind::REAL_NORMAL:
		case supplied_kind::REAL_NEGATIVE:
		case supplied_kind::REAL_ORDER:
		case supplied_kind::REAL_CLASS:
			return reals ( t, called, place );
		case supplied_kind::KNOWN: return places_known ( t );
		case supplied_kind::OBJECT_ROOM: return places_room ( t );
		case supplied_kind::ROOM:
		case supplied_kind::ROOM_ALIGNED:
			return rooms ( t, called, place );

		case supplied_kind::CALL_LINE:
		case supplied_kind::CALL_COLUMN:
		case supplied_kind::CALL_FILE:
		case supplied_kind::CALL_FUNCTION:
		case supplied_kind::CALL_SIGNATURE:
			return places ( t, called.kind, place );

		case supplied_kind::CALL_PLACE: return places_whole ( t, place );

		case supplied_kind::ATOMIC_OBJECT: return atomic_objects ( t, called, place );
		case supplied_kind::ATOMIC_FLAG: return atomic_objects_flag ( t, called, place );
		case supplied_kind::ATOMIC_FREE: return atomic_objects_free ( t, called, place );
		case supplied_kind::ATOMIC_PAIR: return atomic_objects_pair ( t, called, place );

		case supplied_kind::ATOMIC_BARRIER:

			lower_add ( t, ir_op::FENCE, ir_type::NONE );
			made.type = types_builtin ( type_kind::VOID );

			return made;

		case supplied_kind::ATOMIC_FENCE:

			if ( expressions_is_bad ( expressions_assignment ( t ) ) )
				return expressions_bad ( );

			if ( called.op == ir_op::FENCE )
				lower_add ( t, ir_op::FENCE, ir_type::NONE );

			made.type = types_builtin ( type_kind::VOID );

			return made;

		case supplied_kind::SQUARE_ROOT: {

			int32_t type = types_builtin ( supplied_letter ( called.shape [ 0 ] ) );
			operand value = convert_to ( t, expressions_assignment ( t ), type, place, false );

			if ( expressions_is_bad ( value ) )
				return value;

			if ( value.kind == operand_kind::CONSTANT )
				return longs_is ( t, type ) ? longs_constant ( t, type, long_reals_root ( longs_of ( t, value ) ) ) : convert_real ( type, __builtin_sqrt ( value.real ) );

			if ( lower_type ( t, type ) == ir_type::F128 ) {

				stock::list < operand > given;

				given.push ( value );

				return fixed_calls_library ( t, called, type, given, place );

			}

			made.kind = operand_kind::VALUE;
			made.type = type;
			made.value = lower_add ( t, ir_op::FSQRT, lower_type ( t, type ), convert_materialize ( t, value ) );

			return made;

		}

		case supplied_kind::REST_END:

			if ( expressions_is_bad ( expressions_assignment ( t ) ) )
				return expressions_bad ( );

			made.type = types_builtin ( type_kind::VOID );

			return made;

		case supplied_kind::EXPECT:

			made = expressions_assignment ( t );

			if ( expressions_is_bad ( made ) || !read_expect ( t, "," ) || expressions_is_bad ( expressions_assignment ( t ) ) )
				return expressions_bad ( );

			return made;

		case supplied_kind::STOP:

			lower_add ( t, ir_op::TRAP, ir_type::NONE );
			made.type = types_builtin ( type_kind::VOID );

			return made;

		case supplied_kind::FAST_FAIL: return expressions_fast_fail ( t, place );

		case supplied_kind::THREAD_BLOCK: {

			operand given;

			if ( !expressions_constant ( t, given ) )
				return expressions_bad ( );

			made.type = types_builtin ( supplied_letter ( called.shape [ 0 ] ) );
			made.kind = operand_kind::VALUE;
			made.value = lower_add ( t, ir_op::SEGMENT_LOAD, lower_type ( t, made.type ) );

			if ( made.value >= 0 )
				lower_function ( t )->values [ made.value ].number = static_cast < uint32_t > ( given.number );

			return made;

		}

		case supplied_kind::FRAME: {

			operand level;

			if ( !expressions_constant ( t, level ) )
				return expressions_bad ( );

			if ( level.number != 0 ) {

				read_problem ( t, place, "only the frame of this function, 0, can be asked for" );

				return expressions_bad ( );

			}

			made.kind = operand_kind::VALUE;
			made.type = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );
			made.value = lower_slot ( t, 8, 8 );

			return made;

		}

		case supplied_kind::PAUSE:

			lower_add ( t, ir_op::PAUSE, ir_type::NONE );
			made.type = types_builtin ( type_kind::VOID );

			return made;

		default:

			return expressions_bad ( );

	}

}

code::operand code::expressions_offset_of ( translation& t, int32_t place ) {

	int32_t walk = declarations_type_id ( t );
	int64_t offset = 0;

	if ( walk == 0 || !read_expect ( t, "," ) )
		return expressions_bad ( );

	do {

		if ( !types_is_record ( t.types, walk ) || !scopes_complete ( t, walk, place ) ) {

			read_problem ( t, place, "__builtin_offsetof needs a class and its field" );

			return expressions_bad ( );

		}

		int32_t name_place = t.at;
		int32_t name = read_name ( t );
		int32_t found = name >= 0 ? scopes_field ( t, types_at ( t.types, types_unqualified ( t.types, walk ) ).entity, name ) : -1;

		if ( found < 0 ) {

			read_problem ( t, name_place, "this class has no such field" );

			return expressions_bad ( );

		}

		if ( t.fields [ found ].is_bits )
			read_problem ( t, name_place, "a bit-field has no offset in bytes" );

		offset += t.fields [ found ].offset;
		walk = t.fields [ found ].type;

		while ( read_take_mark ( t, "[" ) ) {

			operand index;

			if ( !expressions_constant ( t, index ) || types_kind ( t.types, walk ) != type_kind::ARRAY || !read_expect ( t, "]" ) )
				return expressions_bad ( );

			walk = types_at ( t.types, walk ).base;
			offset += index.number * scopes_size ( t, walk );

		}

	} while ( read_take_mark ( t, "." ) );

	return convert_constant ( types_size_type ( t.types ), offset );

}

code::operand code::expressions_bits ( translation& t, const supplied_function& called, int32_t place ) {

	int32_t type = types_builtin ( supplied_letter ( called.shape [ 1 ] ) );
	int32_t result = types_builtin ( supplied_letter ( called.shape [ 0 ] ) );
	operand value = convert_to ( t, expressions_assignment ( t ), type, place, false );

	if ( expressions_is_bad ( value ) )
		return value;

	int32_t unused = 32 - types_builtin_size ( t.types, type ) * 8;
	ir_type width = unused < 0 ? ir_type::I64 : ir_type::I32;
	int64_t number = 0;

	if ( value.kind == operand_kind::CONSTANT && optimize_count ( called.op, width, value.number, number ) )
		return convert_constant ( result, convert_wrap ( t, unused > 0 ? static_cast < int64_t > ( static_cast < uint32_t > ( number ) >> unused ) : number, result ) );

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = unused < 0 ? types_builtin ( type_kind::ULLONG ) : types_builtin ( type_kind::UINT );
	made.value = lower_add ( t, called.op, width, convert_materialize ( t, convert_arithmetic ( t, value, made.type ) ) );

	if ( unused > 0 )
		made.value = lower_add ( t, ir_op::SHR_U, width, made.value, lower_constant ( t, width, unused ) );

	return convert_arithmetic ( t, made, result );

}

code::operand code::expressions_same_bits ( translation& t, int32_t place ) {

	int32_t type = types_unqualified ( t.types, declarations_type_id ( t ) );

	if ( type == 0 || !scopes_complete ( t, type, place ) || !read_expect ( t, "," ) )
		return expressions_bad ( );

	operand value = expressions_assignment ( t );

	if ( types_kind ( t.types, value.type ) != type_kind::ARRAY )
		value = convert_value ( t, value );

	if ( expressions_is_bad ( value ) )
		return value;

	int64_t size = scopes_size ( t, type );

	if ( size != scopes_size ( t, value.type ) ) {

		read_problem ( t, place, "__builtin_bit_cast needs two types of the same size" );

		return expressions_bad ( );

	}

	bool scalar = types_is_scalar ( t.types, type ) && !longs_is ( t, type ) && !longs_is ( t, value.type );

	if ( scalar && types_is_scalar ( t.types, value.type ) ) {

		ir_type to = lower_type ( t, type );
		ir_type from = lower_type ( t, value.type );

		if ( value.kind == operand_kind::CONSTANT && value.global < 0 ) {

			int64_t bits = ir_is_float ( from ) ? optimize_bits ( from, value.real ) : value.number;

			return ir_is_float ( to ) ? convert_real ( type, optimize_real ( to, bits ) ) : convert_constant ( type, convert_wrap ( t, bits, type ) );

		}

		operand made = value;

		made.type = type;
		made.kind = operand_kind::VALUE;
		made.global = -1;
		made.condition = false;
		made.value = convert_materialize ( t, value );

		if ( to != from )
			made.value = lower_add ( t, ir_op::BITS, to, made.value );

		return made;

	}

	operand made = expressions_temporary ( t, type, place );

	if ( !expressions_is_bad ( made ) )
		lower_copy ( t, made.value, convert_address ( t, value ).value, size );

	return scalar ? convert_value ( t, made ) : made;

}

code::operand code::expressions_not_a_number ( translation& t, const supplied_function& called ) {

	const piece& given = read_peek ( t );
	stock::text digits;
	uint64_t payload = 0;
	bool fine = given.kind == token_kind::STRING && string_value ( given.letters, given.size, digits );

	bool leads = fine && digits.size ( ) > 1 && digits [ 0 ] == '0';
	bool sixteen = leads && ( digits [ 1 ] | 32 ) == 'x';
	uint64_t base = sixteen ? 16 : leads ? 8 : 10;

	for ( int32_t i = sixteen ? 2 : 0; fine && i < digits.size ( ); i++ ) {

		int32_t letter = digits [ i ] | 32;
		uint64_t digit = letter >= 'a' && letter <= 'f' ? static_cast < uint64_t > ( letter - 'a' + 10 ) : digits [ i ] >= '0' && digits [ i ] <= '9' ? static_cast < uint64_t > ( digits [ i ] - '0' ) : base;

		fine = digit < base;
		payload = payload * base + digit;

	}

	if ( !fine ) {

		read_problem ( t, t.at, "this built-in function takes a whole number in a string, or an empty string" );

		return expressions_bad ( );

	}

	t.at++;

	bool quiet = called.op != ir_op::BITS;
	int32_t type = types_builtin ( supplied_letter ( called.shape [ 0 ] ) );

	if ( longs_is ( t, type ) )
		return longs_missing ( t, type, payload, quiet );

	if ( quiet && payload == 0 )
		return convert_real ( type, __builtin_nan ( "" ) );

	bool single = supplied_letter ( called.shape [ 0 ] ) == type_kind::FLOAT;
	int32_t top = single ? 22 : 51;
	uint64_t bits = ( single ? 0x7F800000ull : 0x7FF0000000000000ull ) | ( payload & ( ( 1ull << top ) - 1 ) );
	operand made;

	if ( quiet || payload == 0 )
		bits |= 1ull << ( quiet ? top : top - 1 );

	made.kind = operand_kind::VALUE;
	made.type = type;
	made.value = lower_add ( t, ir_op::BITS, single ? ir_type::F32 : ir_type::F64, lower_constant ( t, single ? ir_type::I32 : ir_type::I64, static_cast < int64_t > ( bits ) ) );

	return made;

}

code::operand code::expressions_same_pointer ( translation& t, int32_t place ) {

	operand value = convert_value ( t, expressions_assignment ( t ) );

	if ( expressions_is_bad ( value ) )
		return value;

	if ( types_is_pointer ( t.types, value.type ) ) {

		type_kind aimed = types_kind ( t.types, types_at ( t.types, value.type ).base );

		if ( aimed != type_kind::VOID && aimed != type_kind::FUNCTION )
			return value;

	}

	read_problem ( t, place, "__builtin_launder needs a pointer to an object" );

	return expressions_bad ( );

}

code::operand code::expressions_assumed ( translation& t ) {

	int32_t place = t.at;
	int32_t value = -1;
	int32_t known = -1;
	bool discard = t.discard;
	operand made;

	t.discard = true;

	operand given = expressions_assignment ( t );
	bool fine = !expressions_is_bad ( given ) && convert_condition ( t, given, place, value, known );

	t.discard = discard;

	if ( !fine )
		return expressions_bad ( );

	made.type = types_builtin ( type_kind::VOID );

	return made;

}

code::operand code::expressions_ignored ( translation& t ) {

	bool discard = t.discard;
	bool fine = true;

	t.discard = true;

	while ( fine && !read_mark ( t, ")" ) ) {

		fine = !expressions_is_bad ( expressions_assignment ( t ) );

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	t.discard = discard;

	return fine ? convert_constant ( types_builtin ( type_kind::INT ), 0 ) : expressions_bad ( );

}

code::operand code::expressions_prefetched ( translation& t ) {

	operand made;

	made.type = types_builtin ( type_kind::VOID );

	do {

		if ( expressions_is_bad ( expressions_assignment ( t ) ) )
			return expressions_bad ( );

	} while ( read_take_mark ( t, "," ) );

	return made;

}

code::operand code::expressions_type_class ( translation& t ) {

	bool discard = t.discard;

	t.discard = true;

	operand given = expressions_assignment ( t );

	t.discard = discard;

	if ( expressions_is_bad ( given ) )
		return given;

	int32_t type = types_unqualified ( t.types, types_referred ( t.types, given.type ) );
	bool in_c = t.c_year > 0;
	int32_t made = 1;

	if ( given.kind == operand_kind::OVERLOADS )
		return convert_constant ( types_builtin ( type_kind::INT ), 5 );

	switch ( types_kind ( t.types, type ) ) {

		case type_kind::VOID: made = 0; break;
		case type_kind::ENUM: made = in_c ? 1 : 3; break;
		case type_kind::BOOL: made = in_c ? 1 : 4; break;
		case type_kind::POINTER:
		case type_kind::ARRAY:
		case type_kind::FUNCTION:
		case type_kind::NULLPTR: made = 5; break;
		case type_kind::MEMBER: made = types_kind ( t.types, types_at ( t.types, type ).base ) == type_kind::FUNCTION ? 12 : 7; break;
		case type_kind::FLOAT:
		case type_kind::DOUBLE:
		case type_kind::LDOUBLE:
		case type_kind::FLOAT128: made = 8; break;
		case type_kind::RECORD: made = complex_part ( t, type ) != 0 ? 9 : t.records [ types_at ( t.types, type ).entity ].is_union ? 13 : 12; break;
		default: break;

	}

	return convert_constant ( types_builtin ( type_kind::INT ), made );

}

code::operand code::expressions_aligned ( translation& t, int32_t place ) {

	operand made = convert_to ( t, expressions_assignment ( t ), types_pointer ( t.types, types_qualified ( t.types, types_builtin ( type_kind::VOID ), TYPES_CONST ) ), place, false );

	while ( read_take_mark ( t, "," ) )
		if ( expressions_is_bad ( convert_value ( t, expressions_assignment ( t ) ) ) )
			return expressions_bad ( );

	if ( !expressions_is_bad ( made ) )
		made.type = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );

	return made;

}