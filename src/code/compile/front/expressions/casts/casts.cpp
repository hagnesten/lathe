#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

code::operand code::expressions_cast ( translation& t, int32_t type, const operand& value, int32_t place, int32_t how ) {

	if ( expressions_is_bad ( value ) )
		return value;

	const type_entry& target = types_at ( t.types, type );

	if ( target.kind == type_kind::REFERENCE || target.kind == type_kind::RVALUE ) {

		if ( value.kind != operand_kind::ADDRESS ) {

			read_problem ( t, place, "a cast to a reference needs a value with an address" );

			return expressions_bad ( );

		}

		operand made = value;

		if ( how == EXPRESSIONS_STATIC && !convert_same_unqualified ( t, value.type, target.base ) ) {

			read_problem ( t, place, "static_cast to a reference needs the same type" );

			return expressions_bad ( );

		}

		made.type = target.base;
		made.lvalue = true;

		return made;

	}

	if ( target.kind == type_kind::RECORD ) {

		if ( !convert_same_unqualified ( t, value.type, type ) ) {

			read_problem ( t, place, "a class can only be cast from its own type" );

			return expressions_bad ( );

		}

		operand made = value;

		made.lvalue = false;

		return made;

	}

	if ( how == EXPRESSIONS_CONST || ( how == EXPRESSIONS_REINTERPRET && target.kind == type_kind::POINTER && types_is_pointer ( t.types, types_unqualified ( t.types, value.type ) ) ) ) {

		operand made = convert_value ( t, value );

		made.type = type;

		return made;

	}

	return convert_to ( t, value, type, place, true );

}

code::operand code::expressions_named_cast ( translation& t, int32_t how ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "<" ) )
		return expressions_bad ( );

	bool angle = t.in_angle;

	t.in_angle = true;

	int32_t type = declarations_type_id ( t );

	t.in_angle = angle;

	if ( type == 0 || !templates_close ( t ) || !read_expect ( t, "(" ) )
		return expressions_bad ( );

	t.in_angle = false;

	operand value = expressions_parse ( t );

	t.in_angle = angle;

	if ( !read_expect ( t, ")" ) )
		return expressions_bad ( );

	return expressions_cast ( t, type, value, place, how );

}

code::operand code::expressions_temporary ( translation& t, int32_t type, int32_t place ) {

	operand made;
	int64_t size = scopes_size ( t, type );

	if ( size < 0 ) {

		scopes_complete ( t, type, place );

		return expressions_bad ( );

	}

	made.kind = operand_kind::ADDRESS;
	made.type = types_unqualified ( t.types, type );
	made.value = lower_slot ( t, size, scopes_align ( t, type ) );
	made.place = place;
	cleanup_temporary ( t, made.value, made.type );

	return made;

}

code::operand code::expressions_functional_cast ( translation& t, int32_t type, int32_t place ) {

	if ( read_mark ( t, "{" ) ) {

		if ( types_is_scalar ( t.types, type ) ) {

			t.at++;

			if ( read_take_mark ( t, "}" ) )
				return convert_to ( t, convert_constant ( types_builtin ( type_kind::INT ), 0 ), type, place, true );

			operand value = expressions_assignment ( t );

			read_take_mark ( t, "," );
			read_expect ( t, "}" );

			return convert_to ( t, value, type, place, false );

		}

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) )
			return made;

		init_place at;

		at.address = made.value;
		initialize_braced ( t, at, made.type, place );

		return made;

	}

	stock::list < operand > arguments;

	if ( !expressions_arguments ( t, arguments ) )
		return expressions_bad ( );

	if ( arguments.empty ( ) ) {

		if ( types_is_scalar ( t.types, type ) ) {

			if ( types_is_floating ( t.types, type ) )
				return convert_real ( types_unqualified ( t.types, type ), 0.0 );

			return convert_to ( t, convert_constant ( types_builtin ( type_kind::INT ), 0 ), type, place, true );

		}

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) )
			return made;

		init_place at;

		at.address = made.value;
		initialize_value ( t, at, made.type, place );

		return made;

	}

	if ( initialize_constructors ( t, type ) >= 0 ) {

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) || !initialize_construct ( t, made.value, made.type, arguments, false, place ) )
			return expressions_bad ( );

		return made;

	}

	if ( arguments.count ( ) != 1 ) {

		read_problem ( t, place, "a type that is not a class with constructors takes one value or none here" );

		return expressions_bad ( );

	}

	if ( arguments [ 0 ].kind == operand_kind::BRACED ) {

		operand made = calls_braced ( t, arguments [ 0 ], type, place );

		return types_is_scalar ( t.types, made.type ) && !expressions_is_bad ( made ) ? convert_value ( t, made ) : made;

	}

	return expressions_cast ( t, type, arguments [ 0 ], place, EXPRESSIONS_STYLE_C );

}