#include "code/compile/front/builtin_types/builtin_types.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

bool code::builtin_types_named ( const translation& t ) {

	return read_is ( t, KEYWORD_UNDERLYING_TYPE ) || read_is ( t, KEYWORD_MAKE_SEQUENCE ) || read_is ( t, KEYWORD_PACK_ELEMENT );

}

int32_t code::builtin_types_read ( translation& t ) {

	int32_t place = t.at;
	bool element = read_is ( t, KEYWORD_PACK_ELEMENT );
	stock::list < template_argument > given;

	if ( read_take ( t, KEYWORD_UNDERLYING_TYPE ) )
		return builtin_types_underlying ( t );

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