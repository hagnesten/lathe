#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::declarations_record ( translation& t, specifiers& given ) {

	bool is_union = read_is ( t, KEYWORD_UNION );
	bool is_class = read_is ( t, KEYWORD_CLASS );
	int32_t place = t.at;

	t.at++;

	int32_t marks_first = t.at;
	int32_t name = -1;

	read_skip_attributes ( t );

	if ( read_peek ( t ).kind == token_kind::NAME && read_peek ( t ).name >= KEYWORD_FINAL ) {

		resolved named;
		place = t.at;

		if ( !read_mark ( t, "::", 1 ) && !read_mark ( t, "<", 1 ) ) {

			name = read_name ( t );

		} else {

			if ( !qualify_parse ( t, named, false ) )
				return 0;

			if ( named.kind != symbol_kind::TYPE || !types_is_record ( t.types, named.type ) ) {

				read_problem ( t, place, "this does not name a class" );

				return 0;

			}

			if ( !read_mark ( t, "{" ) && !read_mark ( t, ":" ) )
				return named.type;

			return declarations_record_outside ( t, given, types_at ( t.types, named.type ).entity, marks_first );

		}

	}

	read_skip_attributes ( t );

	bool defining = read_mark ( t, "{" ) || read_mark ( t, ":" );

	if ( !defining ) {

		if ( name < 0 ) {

			read_problem ( t, place, "expected a class name or a body" );

			return 0;

		}

		int32_t found = scopes_find ( t, t.current, name );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::RECORD )
			return t.symbols [ found ].type;

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TEMPLATE ) {

			read_problem ( t, place, "a class template needs its arguments here" );

			return 0;

		}

	}

	int32_t index = -1;

	if ( name >= 0 ) {

		int32_t found = scopes_find_here ( t, t.current, name );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::RECORD ) {

			index = types_at ( t.types, t.symbols [ found ].type ).entity;

			if ( defining && ( t.records [ index ].complete || t.records [ index ].defining ) ) {

				read_problem ( t, place, "this class is defined twice" );

				return 0;

			}

		}

	}

	if ( index < 0 ) {

		index = t.records.count ( );

		record& made = t.records.emplace ( );

		made.name = name;
		made.scope = t.current;
		made.is_union = is_union;
		made.is_class = is_class;
		made.place = place;
		made.type = types_record ( t.types, index );

		int32_t members = scopes_add ( t, scope_kind::RECORD, t.current, name, index );

		t.records [ index ].members = members;

		if ( name >= 0 ) {

			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::TYPE );
			int32_t injected = scopes_declare ( t, members, name, symbol_kind::TYPE );

			t.symbols [ declared ].type = t.records [ index ].type;
			t.symbols [ injected ].type = t.records [ index ].type;

		}

	}

	return defining ? declarations_record_whole ( t, given, index, marks_first ) : t.records [ index ].type;

}

int32_t code::declarations_record_whole ( translation& t, specifiers& given, int32_t record_index, int32_t marks_first ) {

	if ( read_take_mark ( t, ":" ) && !declarations_bases ( t, record_index ) )
		return 0;

	given.defined_type = true;
	t.records [ record_index ].marks_first = marks_first;
	declarations_record_body ( t, record_index );

	return t.records [ record_index ].type;

}

int32_t code::declarations_record_outside ( translation& t, specifiers& given, int32_t record_index, int32_t marks_first ) {

	if ( t.records [ record_index ].complete || t.records [ record_index ].defining ) {

		read_problem ( t, marks_first, "this class is defined twice" );

		return 0;

	}

	int32_t members = t.records [ record_index ].members;
	int32_t outside = t.current;
	t.current = members;
	t.scopes [ members ].parent = declarations_inside ( t, t.records [ record_index ].scope );
	int32_t made = declarations_record_whole ( t, given, record_index, marks_first );
	t.current = outside;

	return made;

}

bool code::declarations_bases ( translation& t, int32_t record_index ) {

	for ( ;; ) {

		bool is_virtual = false;
		uint8_t access = t.records [ record_index ].is_class ? ENTITIES_PRIVATE : ENTITIES_PUBLIC;

		while ( read_is ( t, KEYWORD_PUBLIC ) || read_is ( t, KEYWORD_PROTECTED ) || read_is ( t, KEYWORD_PRIVATE ) || read_is ( t, KEYWORD_VIRTUAL ) ) {

			is_virtual = is_virtual || read_is ( t, KEYWORD_VIRTUAL );

			if ( !read_is ( t, KEYWORD_VIRTUAL ) )
				access = read_is ( t, KEYWORD_PUBLIC ) ? ENTITIES_PUBLIC : read_is ( t, KEYWORD_PROTECTED ) ? ENTITIES_PROTECTED : ENTITIES_PRIVATE;

			t.at++;

		}

		int32_t type = 0;
		int32_t named = t.at;

		if ( !qualify_type ( t, type ) || type == 0 ) {

			read_problem ( t, named, "expected the name of a base class" );

			return false;

		}

		if ( !types_is_record ( t.types, type ) || !scopes_complete ( t, type, named ) ) {

			if ( !types_is_record ( t.types, type ) )
				read_problem ( t, named, "a base must be a class" );

			return false;

		}

		int32_t base = types_at ( t.types, types_unqualified ( t.types, type ) ).entity;

		if ( base == record_index || t.records [ record_index ].bases.has ( base ) ) {

			read_problem ( t, named, "a class cannot be its own base or name the same base twice" );

			return false;

		}

		t.records [ record_index ].bases.push ( base );
		t.records [ record_index ].base_offsets.push ( 0 );
		t.records [ record_index ].base_virtual.push ( is_virtual ? 1 : 0 );
		t.records [ record_index ].base_access.push ( access );
		t.scopes [ t.records [ record_index ].members ].used.push ( t.records [ base ].members );
		read_take_mark ( t, "..." );

		if ( !read_take_mark ( t, "," ) )
			return true;

	}

}

void code::declarations_record_body ( translation& t, int32_t record_index ) {

	int32_t saved = t.current;

	t.records [ record_index ].defining = true;
	t.records [ record_index ].access = t.records [ record_index ].is_class ? ENTITIES_PRIVATE : ENTITIES_PUBLIC;
	t.current = t.records [ record_index ].members;

	attribute_set marks;
	int32_t open = t.at;

	if ( t.records [ record_index ].marks_first >= 0 ) {

		t.at = t.records [ record_index ].marks_first;
		marks = read_attributes ( t );
		t.at = open;

	}

	if ( !read_expect ( t, "{" ) ) {

		t.current = saved;

		return;

	}

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t before = t.at;

		declarations_member ( t, record_index );

		if ( t.at == before )
			t.at++;

	}

	read_expect ( t, "}" );

	if ( read_is ( t, KEYWORD_ATTRIBUTE ) )
		read_join ( marks, read_attributes ( t ) );

	t.records [ record_index ].pack = ( marks.flags & READ_PACKED ) ? 1 : read_pack ( t, open );
	scopes_layout ( t, record_index, marks );
	t.current = saved;

}

void code::declarations_member ( translation& t, int32_t record_index ) {

	declarations_one ( t, true );

}

void code::declarations_field ( translation& t, const specifiers& given, declarator& named, int32_t record_index ) {

	if ( given.is_static ) {

		specifiers member = given;

		member.is_static = false;
		member.is_member = true;
		member.is_extern = !( given.is_inline || given.is_constexpr || read_mark ( t, "=" ) || read_mark ( t, "{" ) );

		if ( t.records [ record_index ].is_lambda || t.records [ record_index ].name < 0 ) {

			read_problem ( t, named.place, "a class without a name cannot have static data members" );

			if ( read_take_mark ( t, "=" ) )
				read_skip_to ( t, ";" );

			return;

		}

		declarations_global ( t, member, named );

		return;

	}

	type_kind kind = types_kind ( t.types, named.type );

	if ( kind == type_kind::AUTO || kind == type_kind::VOID ) {

		read_problem ( t, named.place, kind == type_kind::VOID ? "a field cannot be void" : "a field cannot take its type from a value" );

		return;

	}

	if ( kind == type_kind::ARRAY && types_at ( t.types, named.type ).length < 0 ) {

		read_problem ( t, named.place, "a field array needs a size" );

		return;

	}

	if ( !scopes_complete ( t, named.type, named.place ) )
		return;

	if ( scopes_field ( t, record_index, named.name ) >= 0 ) {

		stock::writer message;

		message.add ( "the field " ).add ( names_letters ( t.names, named.name ) ).add ( " is declared twice" );
		read_problem ( t, named.place, message );

	}

	attribute_set marks = given.marks;

	read_join ( marks, named.marks );

	int32_t required = marks.align > 0 ? read_asked_align ( t, scopes_align ( t, named.type ), marks ) : 1;
	int32_t index = t.fields.count ( );
	field& made = t.fields.emplace ( );

	made.name = named.name;
	made.type = named.type;
	made.record = record_index;
	made.required = required;
	made.place = named.place;
	made.access = t.records [ record_index ].access;
	made.is_mutable = given.is_mutable;

	if ( read_take_mark ( t, "=" ) ) {

		t.fields [ index ].init_first = t.at;
		t.fields [ index ].init_end = read_element_end ( t, t.at, false );
		t.at = t.fields [ index ].init_end;

	} else if ( read_mark ( t, "{" ) ) {

		t.fields [ index ].init_first = t.at;
		read_skip_balanced ( t );
		t.fields [ index ].init_end = t.at;

	}

	t.records [ record_index ].fields.push ( index );

	int32_t declared = scopes_declare ( t, t.records [ record_index ].members, named.name, symbol_kind::FIELD );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = named.type;

}

int32_t code::declarations_lambda_record ( translation& t ) {

	int32_t index = t.records.count ( );
	record& made = t.records.emplace ( );
	stock::writer spelled;

	spelled.add ( "lambda_" ).number ( t.lambdas++ );
	made.name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	made.scope = t.current;
	made.is_lambda = true;
	made.defining = true;
	made.place = t.at;
	made.type = types_record ( t.types, index );
	t.records [ index ].members = scopes_add ( t, scope_kind::RECORD, t.current, t.records [ index ].name, index );

	return index;

}