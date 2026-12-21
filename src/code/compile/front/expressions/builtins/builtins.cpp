#include "code/compile/front/expressions/builtins/builtins.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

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

			if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::PARAM )
				return convert_constant ( types_builtin ( type_kind::ULLONG ), 0 );

			read_problem ( t, name_place, "sizeof... needs a parameter pack" );

			return expressions_bad ( );

		}

		return convert_constant ( types_builtin ( type_kind::ULLONG ), t.symbols [ found ].count );

	}

	if ( read_mark ( t, "(" ) ) {

		int32_t start = t.at;

		t.at++;

		if ( qualify_starts_type ( t ) ) {

			type = declarations_type_id ( t );

			if ( !read_take_mark ( t, ")" ) ) {

				type = 0;
				t.at = start;

			}

		} else {

			t.at = start;

		}

	}

	if ( type == 0 ) {

		bool discard = t.discard;

		t.discard = true;

		operand value = expressions_unary ( t );

		t.discard = discard;

		if ( expressions_is_bad ( value ) )
			return value;

		type = value.type;

	}

	if ( types_is_dependent ( t.types, type ) )
		return convert_constant ( types_builtin ( type_kind::ULLONG ), 1 );

	type = types_referred ( t.types, type );

	if ( !scopes_complete ( t, type, place ) )
		return expressions_bad ( );

	int64_t size = align ? scopes_align ( t, type ) : scopes_size ( t, type );

	if ( size < 0 ) {

		read_problem ( t, place, "this type has no size" );

		return expressions_bad ( );

	}

	return convert_constant ( types_builtin ( type_kind::ULLONG ), size );

}

code::operand code::expressions_builtin ( translation& t ) {

	int32_t place = t.at;
	int32_t word = read_peek ( t ).name;

	t.at++;

	if ( !read_expect ( t, "(" ) )
		return expressions_bad ( );

	bool angle = t.in_angle;

	t.in_angle = false;

	operand made;

	switch ( word ) {

		case KEYWORD_OFFSETOF: {

			int32_t type = declarations_type_id ( t );

			if ( type == 0 || !read_expect ( t, "," ) )
				break;

			int64_t offset = 0;
			int32_t walk = type;

			for ( ;; ) {

				if ( !types_is_record ( t.types, walk ) || !scopes_complete ( t, walk, place ) ) {

					read_problem ( t, place, "__builtin_offsetof needs a class and its field" );

					break;

				}

				int32_t name_place = t.at;
				int32_t name = read_name ( t );
				int32_t found = name >= 0 ? scopes_field ( t, types_at ( t.types, types_unqualified ( t.types, walk ) ).entity, name ) : -1;

				if ( found < 0 ) {

					read_problem ( t, name_place, "this class has no such field" );

					break;

				}

				offset += t.fields [ found ].offset;
				walk = t.fields [ found ].type;

				while ( read_take_mark ( t, "[" ) ) {

					operand index;

					if ( !expressions_constant ( t, index ) || types_kind ( t.types, walk ) != type_kind::ARRAY )
						break;

					walk = types_at ( t.types, walk ).base;
					offset += index.number * scopes_size ( t, walk );
					read_expect ( t, "]" );

				}

				if ( !read_take_mark ( t, "." ) )
					break;

			}

			made = convert_constant ( types_builtin ( type_kind::ULLONG ), offset );

			break;

		}

		case KEYWORD_SQRTF:
		case KEYWORD_SQRT: {

			int32_t type = types_builtin ( word == KEYWORD_SQRTF ? type_kind::FLOAT : type_kind::DOUBLE );
			operand value = convert_to ( t, expressions_assignment ( t ), type, place, false );

			if ( expressions_is_bad ( value ) )
				break;

			if ( value.kind == operand_kind::CONSTANT ) {

				made = convert_real ( type, word == KEYWORD_SQRTF ? static_cast < double > ( __builtin_sqrtf ( static_cast < float > ( value.real ) ) ) : __builtin_sqrt ( value.real ) );

				break;

			}

			made.kind = operand_kind::VALUE;
			made.type = type;
			made.value = lower_add ( t, ir_op::FSQRT, lower_type ( t, type ), convert_materialize ( t, value ) );

			break;

		}

		case KEYWORD_EXPECT: {

			made = expressions_assignment ( t );
			read_expect ( t, "," );
			expressions_assignment ( t );

			break;

		}

		case KEYWORD_UNREACHABLE:
		case KEYWORD_TRAP: {

			lower_add ( t, ir_op::TRAP, ir_type::NONE );
			made.type = types_builtin ( type_kind::VOID );

			break;

		}

		case KEYWORD_FASTFAIL: {

			operand code;

			if ( !expressions_constant ( t, code ) )
				break;

			int32_t trap = lower_add ( t, ir_op::TRAP, ir_type::NONE );
			ir_function* into = lower_function ( t );

			if ( into && trap >= 0 )
				into->values [ trap ].number = static_cast < int64_t > ( static_cast < uint32_t > ( code.number ) ) + 1;

			made.type = types_builtin ( type_kind::VOID );

			break;

		}

		case KEYWORD_TRIVIALLY_COPYABLE:
		case KEYWORD_TRIVIALLY_DESTRUCTIBLE: {

			int32_t type = declarations_type_id ( t );
			bool trivial = true;

			if ( types_is_record ( t.types, type ) ) {

				const record& one = t.records [ types_at ( t.types, types_unqualified ( t.types, type ) ).entity ];

				trivial = !one.user_destructor && ( word == KEYWORD_TRIVIALLY_DESTRUCTIBLE || !one.user_copy );

			}

			made = convert_bool ( trivial );

			break;

		}

		default:

			read_problem ( t, place, "this built-in function is not supported yet" );
			read_skip_to ( t, ")" );

			break;

	}

	t.in_angle = angle;

	if ( !read_expect ( t, ")" ) )
		return expressions_bad ( );

	return made;

}