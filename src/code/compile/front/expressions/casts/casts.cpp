#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/narrowing/narrowing.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

code::operand code::expressions_cast ( translation& t, int32_t type, const operand& value, int32_t place, int32_t how ) {

	if ( expressions_is_bad ( value ) )
		return value;

	const type_entry target = types_at ( t.types, type );

	if ( value.kind == operand_kind::OVERLOADS && how != EXPRESSIONS_STATIC && ( target.kind == type_kind::POINTER || target.kind == type_kind::MEMBER ) && calls_matching ( t, value, target.base ) < 0 ) {

		const operand only = calls_only ( t, value );

		if ( only.kind != operand_kind::OVERLOADS )
			return expressions_cast ( t, type, only, place, how );

	}

	if ( how == EXPRESSIONS_STATIC && !expressions_static_holds ( t, value, type ) ) {

		stock::writer message;

		message.add ( "static_cast cannot turn " );
		scopes_write_type ( t, value.type, message );
		message.add ( " into " );
		scopes_write_type ( t, type, message );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	if ( target.kind == type_kind::REFERENCE || target.kind == type_kind::RVALUE ) {

		if ( expressions_cast_binds ( t, value, type, how ) ) {

			operand bound;

			bound.kind = operand_kind::ADDRESS;
			bound.type = target.base;
			bound.lvalue = target.kind == type_kind::REFERENCE;
			bound.value = calls_pass ( t, value, type, place );
			bound.place = place;

			return bound.value < 0 && lower_live ( t ) ? expressions_bad ( ) : bound;

		}

		if ( value.kind != operand_kind::ADDRESS ) {

			read_problem ( t, place, "a cast to a reference needs a value with an address" );

			return expressions_bad ( );

		}

		int32_t referred = target.base;
		bool related = how == EXPRESSIONS_STATIC || how == EXPRESSIONS_STYLE_C;
		operand made = value;
		int64_t offset = 0;

		made.lvalue = target.kind == type_kind::REFERENCE;
		made.fresh = false;

		if ( !related || convert_same_unqualified ( t, value.type, referred ) ) {

			made.type = referred;

			return made;

		}

		if ( convert_base_offset ( t, value.type, referred, true, offset ) ) {

			if ( convert_virtual_path ( t, referred, value.type ) ) {

				read_problem ( t, place, "a cast cannot go down from a virtual base, whose place in the object is only known at run time" );

				return expressions_bad ( );

			}

			made.value = convert_base_offset ( t, value.type, referred, false, offset ) ? convert_base_address ( t, value.value, value.type, referred ) : lower_offset ( t, value.value, offset );
			made.global = -1;
			made.type = referred;

			return made;

		}

		if ( how == EXPRESSIONS_STYLE_C ) {

			made.type = referred;

			return made;

		}

		read_problem ( t, place, "static_cast to a reference needs the same type, a base or a derived class" );

		return expressions_bad ( );

	}

	if ( complex_part ( t, type ) != 0 || broad_vectors_match ( t, value.type, type, true ) )
		return convert_to ( t, value, type, place, true );

	if ( target.kind == type_kind::RECORD ) {

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) )
			return made;

		init_place at;

		at.address = made.value;

		if ( initialize_constructors ( t, type ) < 0 ) {

			stock::list < operand > alone;

			alone.push ( value );
			aggregates_values ( t, at, made.type, alone, place );
			cleanup_temporary ( t, made.value, made.type );

			return made;

		}

		stock::list < operand > arguments;

		arguments.push ( value );

		if ( !initialize_construct ( t, made.value, made.type, arguments, false, place ) )
			return expressions_bad ( );

		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	if ( types_is_member ( t.types, type ) && how == EXPRESSIONS_REINTERPRET && types_is_member ( t.types, value.type ) ) {

		if ( !member_pointers_known ( t, type, place ) || !member_pointers_known ( t, value.type, place ) )
			return expressions_bad ( );

		if ( member_pointers_ir ( t, type ) != member_pointers_ir ( t, value.type ) ) {

			read_problem ( t, place, "reinterpret_cast needs two pointers to members of the same size" );

			return expressions_bad ( );

		}

		operand made = convert_value ( t, value );

		made.type = types_unqualified ( t.types, type );

		return made;

	}

	if ( how == EXPRESSIONS_CONST || ( how == EXPRESSIONS_REINTERPRET && target.kind == type_kind::POINTER && !types_is_short_pointer ( t.types, type ) && types_is_pointer ( t.types, types_unqualified ( t.types, value.type ) ) ) ) {

		operand made = convert_value ( t, value );

		made.type = type;

		return made;

	}

	return convert_to ( t, value, type, place, true );

}

bool code::expressions_static_holds ( translation& t, const operand& value, int32_t type ) {

	const type_entry target = types_at ( t.types, types_unqualified ( t.types, type ) );
	const type_entry held = types_at ( t.types, types_unqualified ( t.types, value.type ) );
	int64_t offset = 0;

	if ( types_is_dependent ( t.types, type ) || types_is_dependent ( t.types, value.type ) )
		return true;

	if ( target.kind == type_kind::REFERENCE || target.kind == type_kind::RVALUE ) {

		bool related = convert_same_unqualified ( t, value.type, target.base ) || convert_base_offset ( t, value.type, target.base, true, offset );

		return !related || ( types_qualifiers ( t.types, value.type ) & ~types_qualifiers ( t.types, target.base ) ) == 0;

	}

	bool points = value.kind == operand_kind::OVERLOADS || held.kind == type_kind::POINTER || held.kind == type_kind::ARRAY || held.kind == type_kind::FUNCTION;

	if ( target.kind == type_kind::ENUM || ( types_is_arithmetic ( t.types, types_unqualified ( t.types, type ) ) && target.kind != type_kind::BOOL ) )
		return !points && held.kind != type_kind::NULLPTR && held.kind != type_kind::MEMBER;

	if ( value.kind == operand_kind::OVERLOADS || ( target.kind != type_kind::POINTER && target.kind != type_kind::MEMBER ) || held.kind == type_kind::RECORD || convert_standard_rank ( t, value, type ) != CONVERT_NONE )
		return true;

	if ( target.kind != held.kind || ( types_qualifiers ( t.types, held.base ) & ~types_qualifiers ( t.types, target.base ) ) )
		return false;

	if ( target.kind == type_kind::MEMBER )
		return convert_same_unqualified ( t, held.base, target.base ) && convert_base_offset ( t, held.entity, target.entity, false, offset );

	return ( types_kind ( t.types, types_unqualified ( t.types, held.base ) ) == type_kind::VOID && ( types_kind ( t.types, target.base ) != type_kind::FUNCTION || t.module.system == os::system_kind::WINDOWS ) ) || convert_base_offset ( t, held.base, target.base, true, offset ) || convert_virtual_path ( t, types_unqualified ( t.types, target.base ), types_unqualified ( t.types, held.base ) );

}

bool code::expressions_cast_binds ( translation& t, const operand& value, int32_t type, int32_t how ) {

	const type_entry target = types_at ( t.types, type );
	int64_t offset = 0;

	if ( ( how != EXPRESSIONS_STATIC && how != EXPRESSIONS_STYLE_C ) || value.kind == operand_kind::OVERLOADS || types_is_dependent ( t.types, value.type ) || types_is_dependent ( t.types, type ) )
		return false;

	if ( target.kind == type_kind::REFERENCE && types_qualifiers ( t.types, target.base ) != TYPES_CONST && !types_is_record ( t.types, value.type ) )
		return false;

	if ( value.kind == operand_kind::ADDRESS && ( convert_same_unqualified ( t, value.type, target.base ) || convert_base_offset ( t, value.type, target.base, true, offset ) ) )
		return false;

	return overloads_fit ( t, value, type ).rank != CONVERT_NONE;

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
	made.fresh = true;

	return made;

}

code::operand code::expressions_decay_copy ( translation& t, int32_t given, int32_t place ) {

	bool braced = read_mark ( t, "{" );
	bool angle = t.in_angle;

	t.at++;
	t.in_angle = false;

	operand value = expressions_assignment ( t );

	t.in_angle = angle;

	if ( expressions_is_bad ( value ) || !read_expect ( t, braced ? "}" : ")" ) )
		return expressions_bad ( );

	int32_t type = closures_deduce ( t, given, value );

	if ( type == 0 ) {

		read_problem ( t, place, "auto cannot be worked out from this value" );

		return expressions_bad ( );

	}

	return value.fresh ? value : expressions_cast ( t, type, value, place, EXPRESSIONS_STYLE_C );

}

code::operand code::expressions_functional_cast ( translation& t, int32_t given, int32_t place ) {

	int32_t type = given;

	if ( types_kind ( t.types, given ) == type_kind::AUTO && guides_class ( t, given ) < 0 )
		return expressions_decay_copy ( t, given, place );

	if ( types_kind ( t.types, given ) == type_kind::VOID && ( ( read_mark ( t, "(" ) && read_mark ( t, ")", 1 ) ) || ( read_mark ( t, "{" ) && read_mark ( t, "}", 1 ) ) ) ) {

		operand made;

		t.at += 2;
		made.kind = operand_kind::VALUE;
		made.type = types_builtin ( type_kind::VOID );
		made.place = place;

		return made;

	}

	if ( read_mark ( t, "{" ) ) {

		type = guides_ahead ( t, given, place );

		if ( type == 0 )
			return expressions_bad ( );

		if ( types_is_scalar ( t.types, type ) ) {

			t.at++;

			if ( read_take_mark ( t, "}" ) )
				return convert_zero ( t, type );

			int32_t start = t.at;
			operand value = narrowing_checked ( t, expressions_assignment ( t ), type, true, start );

			read_take_mark ( t, "," );
			read_expect ( t, "}" );

			return expressions_is_bad ( value ) ? value : convert_to ( t, value, type, place, false );

		}

		const type_entry shape = types_at ( t.types, types_unqualified ( t.types, type ) );

		if ( shape.kind == type_kind::ARRAY && shape.length < 0 )
			type = types_array ( t.types, shape.base, initialize_count ( t, shape.base ) );

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) )
			return made;

		init_place at;

		at.address = made.value;
		aggregates_braced ( t, at, made.type, place );
		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	stock::list < operand > arguments;

	if ( !expressions_arguments ( t, arguments ) )
		return expressions_bad ( );

	if ( guides_class ( t, type ) >= 0 )
		type = guides_choose ( t, type, arguments, guides_form::VALUES, place );

	if ( type == 0 )
		return expressions_bad ( );

	if ( arguments.empty ( ) ) {

		if ( types_is_scalar ( t.types, type ) )
			return convert_zero ( t, type );

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) )
			return made;

		init_place at;

		at.address = made.value;
		initialize_value ( t, at, made.type, place );
		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	if ( initialize_constructors ( t, type ) >= 0 ) {

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) || !initialize_construct ( t, made.value, made.type, arguments, false, place ) )
			return expressions_bad ( );

		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	if ( arguments.count ( ) != 1 || aggregates_spreads ( t, type, arguments ) ) {

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) )
			return made;

		init_place at;

		at.address = made.value;
		aggregates_values ( t, at, made.type, arguments, place );
		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	if ( arguments [ 0 ].kind == operand_kind::BRACED ) {

		operand made = calls_braced ( t, arguments [ 0 ], type, place );

		return types_is_scalar ( t.types, made.type ) && !expressions_is_bad ( made ) ? convert_value ( t, made ) : made;

	}

	return expressions_cast ( t, type, arguments [ 0 ], place, EXPRESSIONS_STYLE_C );

}