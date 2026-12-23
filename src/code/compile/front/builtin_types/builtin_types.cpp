#include "code/compile/front/builtin_types/builtin_types.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

bool code::builtin_types_changes ( const translation& t ) {

	int32_t name = read_peek ( t ).name;

	return name >= KEYWORD_REMOVE_CONST && name <= KEYWORD_DECAY && read_mark ( t, "(", 1 );

}

bool code::builtin_types_named ( const translation& t ) {

	return read_is ( t, KEYWORD_UNDERLYING_TYPE ) || read_is ( t, KEYWORD_MAKE_SEQUENCE ) || read_is ( t, KEYWORD_PACK_ELEMENT ) || read_is ( t, KEYWORD_TYPEOF ) || builtin_types_changes ( t );

}

int32_t code::builtin_types_read ( translation& t ) {

	int32_t place = t.at;
	bool element = read_is ( t, KEYWORD_PACK_ELEMENT );
	bool plain = piece_is ( read_peek ( t ), "typeof_unqual" );
	stock::list < template_argument > given;

	if ( read_take ( t, KEYWORD_UNDERLYING_TYPE ) )
		return builtin_types_underlying ( t );

	if ( read_take ( t, KEYWORD_TYPEOF ) )
		return plain ? types_unqualified ( t.types, builtin_types_typeof ( t ) ) : builtin_types_typeof ( t );

	if ( builtin_types_changes ( t ) )
		return builtin_types_changed ( t );

	t.at++;

	if ( !read_mark ( t, "<" ) ) {

		read_expect ( t, "<" );

		return 0;

	}

	if ( !templates_argument_list ( t, given ) )
		return 0;

	if ( instances_open ( t, given.data ( ), given.count ( ) ) )
		return types_dependent ( t.types );

	return element ? builtin_types_element ( t, given, place ) : builtin_types_sequence ( t, given, place );

}

int32_t code::builtin_types_typeof ( translation& t ) {

	if ( !read_mark ( t, "(" ) ) {

		read_expect ( t, "(" );

		return 0;

	}

	int32_t open = t.at++;
	int32_t type = declarations_try_type ( t );

	if ( type != 0 && read_take_mark ( t, ")" ) )
		return types_referred ( t.types, type );

	t.at = open;

	return types_referred ( t.types, qualify_decltype ( t ) );

}

int32_t code::builtin_types_changed ( translation& t ) {

	int32_t name = read_peek ( t ).name;

	t.at += 2;

	int32_t type = declarations_type_id ( t );

	if ( type == 0 || !read_expect ( t, ")" ) )
		return 0;

	if ( types_is_dependent ( t.types, type ) )
		return types_dependent ( t.types );

	const type_entry one = types_at ( t.types, type );
	int32_t plain = types_unqualified ( t.types, type );
	uint8_t held = types_qualifiers ( t.types, type );
	int32_t innermost = type;

	while ( types_kind ( t.types, innermost ) == type_kind::ARRAY )
		innermost = types_at ( t.types, innermost ).base;

	switch ( name ) {

		case KEYWORD_REMOVE_CONST: return types_qualified ( t.types, plain, static_cast < uint8_t > ( held & ~TYPES_CONST ) );
		case KEYWORD_REMOVE_VOLATILE: return types_qualified ( t.types, plain, static_cast < uint8_t > ( held & ~TYPES_VOLATILE ) );
		case KEYWORD_REMOVE_CV: return plain;
		case KEYWORD_REMOVE_REFERENCE: return types_referred ( t.types, type );
		case KEYWORD_REMOVE_CVREF: return types_unqualified ( t.types, types_referred ( t.types, type ) );
		case KEYWORD_REMOVE_POINTER: return one.kind == type_kind::POINTER ? one.base : type;
		case KEYWORD_REMOVE_EXTENT: return one.kind == type_kind::ARRAY ? one.base : type;
		case KEYWORD_REMOVE_ALL_EXTENTS: return innermost;
		case KEYWORD_ADD_POINTER: return builtin_types_plain_function ( t, type ) ? types_pointer ( t.types, types_referred ( t.types, type ) ) : type;
		case KEYWORD_DECAY: return builtin_types_decayed ( t, types_referred ( t.types, type ) );
		default: return builtin_types_referring ( t, type, name == KEYWORD_ADD_RVALUE_REFERENCE );

	}

}

int32_t code::builtin_types_decayed ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return types_pointer ( t.types, one.base );

	if ( one.kind == type_kind::FUNCTION )
		return builtin_types_plain_function ( t, type ) ? types_pointer ( t.types, type ) : type;

	return types_unqualified ( t.types, type );

}

int32_t code::builtin_types_referring ( translation& t, int32_t type, bool rvalue ) {

	type_kind kind = types_kind ( t.types, type );

	if ( kind == type_kind::VOID || kind == type_kind::REFERENCE || !builtin_types_plain_function ( t, type ) )
		return type;

	if ( !rvalue )
		return types_reference ( t.types, types_referred ( t.types, type ) );

	return kind == type_kind::RVALUE ? type : types_rvalue ( t.types, type );

}

bool code::builtin_types_plain_function ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	return one.kind != type_kind::FUNCTION || ( one.qualifiers & ( TYPES_CONST | TYPES_VOLATILE | TYPES_ON_LVALUE | TYPES_ON_TEMPORARY ) ) == 0;

}

int32_t code::builtin_types_underlying ( translation& t ) {

	int32_t place = t.at;

	if ( !read_expect ( t, "(" ) )
		return 0;

	int32_t type = declarations_type_id ( t );

	if ( type == 0 || !read_expect ( t, ")" ) )
		return 0;

	if ( types_is_dependent ( t.types, type ) )
		return types_dependent ( t.types );

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ENUM && one.entity >= 0 )
		return t.enums [ one.entity ].underlying;

	read_problem ( t, place, "__underlying_type needs an enumeration" );

	return 0;

}

int32_t code::builtin_types_element ( translation& t, const stock::list < template_argument >& given, int32_t place ) {

	bool fine = !given.empty ( ) && given [ 0 ].kind == argument_kind::VALUE;

	if ( fine && ( given [ 0 ].value < 0 || given [ 0 ].value >= given.count ( ) - 1 ) ) {

		read_problem ( t, place, "the index of __type_pack_element is past the end of its types" );

		return 0;

	}

	if ( fine && given [ static_cast < int32_t > ( given [ 0 ].value ) + 1 ].kind == argument_kind::TYPE )
		return given [ static_cast < int32_t > ( given [ 0 ].value ) + 1 ].type;

	read_problem ( t, place, "__type_pack_element needs an index and types" );

	return 0;

}

int32_t code::builtin_types_sequence ( translation& t, const stock::list < template_argument >& given, int32_t place ) {

	if ( given.count ( ) != 3 || given [ 0 ].kind != argument_kind::TEMPLATE || given [ 1 ].kind != argument_kind::TYPE || given [ 2 ].kind != argument_kind::VALUE ) {

		read_problem ( t, place, "__make_integer_seq needs a class template, a type and a length" );

		return 0;

	}

	if ( given [ 2 ].value < 0 || given [ 2 ].value > BUILTIN_TYPES_LONGEST ) {

		read_problem ( t, place, given [ 2 ].value < 0 ? "the length of an integer sequence cannot be negative" : "this integer sequence is too long" );

		return 0;

	}

	int32_t target = static_cast < int32_t > ( given [ 0 ].value );
	stock::list < template_argument > raw;
	stock::list < template_argument > made;

	raw.push ( given [ 1 ] );

	for ( int64_t i = 0; i < given [ 2 ].value; i++ ) {

		template_argument& one = raw.emplace ( );

		one.kind = argument_kind::VALUE;
		one.type = given [ 1 ].type;
		one.value = i;

	}

	if ( !templates_normalize ( t, target, raw, made, place ) )
		return 0;

	if ( t.templates [ target ].is_alias )
		return instances_alias ( t, target, made.data ( ), made.count ( ), place );

	return instances_class ( t, target, made.data ( ), made.count ( ), place );

}