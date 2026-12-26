#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/pragmas/pragmas.h"
#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/declarations/spaces/spaces.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::declarations_record ( translation& t, specifiers& given ) {

	bool is_union = read_is ( t, KEYWORD_UNION );
	bool is_class = read_is ( t, KEYWORD_CLASS );
	bool is_interface = piece_is ( read_peek ( t ), "__interface" );
	int32_t place = t.at;

	t.at++;

	int32_t marks_first = t.at;
	int32_t name = -1;
	attribute_set marks = read_skip_attributes ( t );

	if ( read_mark ( t, "::" ) || ( read_peek ( t ).kind == token_kind::NAME && read_peek ( t ).name >= KEYWORD_FINAL ) ) {

		resolved named;
		place = t.at;

		if ( !read_mark ( t, "::" ) && !read_mark ( t, "::", 1 ) && !read_mark ( t, "<", 1 ) ) {

			name = read_name ( t );

		} else {

			if ( !qualify_parse ( t, named, false ) )
				return 0;

			qualify_uncover ( t, named );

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

	bool is_final = read_take ( t, KEYWORD_FINAL );
	bool defining = read_mark ( t, "{" ) || read_mark ( t, ":" );

	if ( !defining ) {

		if ( name < 0 ) {

			read_problem ( t, place, "expected a class name or a body" );

			return 0;

		}

		bool declares = read_mark ( t, ";" ) && !given.is_friend;
		int32_t tag = c_tag ( t, name );
		int32_t found = declares ? scopes_tag_here ( t, c_tag_home ( t ), tag ) : scopes_tag ( t, t.current, tag );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::RECORD ) {

			if ( marks.uuid >= 0 )
				t.records [ types_at ( t.types, t.symbols [ found ].type ).entity ].uuid = marks.uuid;

			return t.symbols [ found ].type;

		}

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TEMPLATE ) {

			read_problem ( t, place, "a class template needs its arguments here" );

			return 0;

		}

	}

	int32_t index = -1;
	int32_t before = -1;
	int32_t holder = given.is_friend ? scopes_enclosing_namespace ( t, t.current ) : c_tag_home ( t );

	while ( t.c_year == 0 && !defining && !given.is_friend && !read_mark ( t, ";" ) && ( t.scopes [ holder ].kind == scope_kind::RECORD || t.scopes [ holder ].kind == scope_kind::PARAMETERS || t.scopes [ holder ].kind == scope_kind::BINDINGS ) )
		holder = t.scopes [ holder ].parent;

	int32_t tag = c_tag ( t, name );

	if ( name >= 0 ) {

		int32_t found = scopes_tag_here ( t, holder, tag );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::RECORD ) {

			index = types_at ( t.types, t.symbols [ found ].type ).entity;

			if ( defining && t.c_year >= 2023 && t.records [ index ].complete ) {

				before = index;
				index = -1;

			} else if ( defining && ( t.records [ index ].complete || t.records [ index ].defining ) ) {

				read_problem ( t, place, "this class is defined twice" );

				return 0;

			}

		}

	}

	if ( index < 0 ) {

		index = t.records.count ( );

		record& made = t.records.emplace ( );

		made.name = name;
		made.scope = holder;
		made.is_union = is_union;
		made.is_class = is_class;
		made.is_interface = is_interface;
		made.place = place;
		made.ordinal = linkage_ordinal ( t, holder, place );
		made.type = types_record ( t.types, index );

		int32_t members = scopes_add ( t, scope_kind::RECORD, holder, name, index );

		t.records [ index ].members = members;

		if ( name >= 0 && before < 0 ) {

			int32_t declared = scopes_declare ( t, holder, tag, symbol_kind::TYPE );

			t.symbols [ declared ].type = t.records [ index ].type;

			if ( t.c_year == 0 ) {

				int32_t injected = scopes_declare ( t, members, name, symbol_kind::TYPE );

				t.symbols [ injected ].type = t.records [ index ].type;

			}

		}

	}

	if ( defining )
		t.records [ index ].is_class = is_class;

	t.records [ index ].is_final = is_final || t.records [ index ].is_final;

	t.records [ index ].lanes = ( marks.flags & READ_LANES ) != 0 || t.records [ index ].lanes;

	if ( marks.uuid >= 0 )
		t.records [ index ].uuid = marks.uuid;

	if ( marks.tags >= 0 )
		t.records [ index ].tags = marks.tags;

	if ( !defining )
		return t.records [ index ].type;

	if ( name >= 0 && !t.pattern && t.scopes [ holder ].kind == scope_kind::RECORD && !t.records [ t.scopes [ holder ].entity ].specialized && scopes_templated ( t, t.scopes [ holder ].entity ) ) {

		given.defined_type = true;
		declarations_record_later ( t, index, marks_first );

		return t.records [ index ].type;

	}

	int32_t made = declarations_record_whole ( t, given, index, marks_first );

	if ( before < 0 || made == 0 )
		return made;

	if ( !c_records_agree ( t, before, index ) )
		read_problem ( t, place, "this class is defined twice, and not the same way" );

	return t.records [ before ].type;

}

void code::declarations_record_later ( translation& t, int32_t record_index, int32_t marks_first ) {

	t.records [ record_index ].marks_first = marks_first;
	t.records [ record_index ].whole_first = t.at;
	t.records [ record_index ].pending = true;

	while ( !read_end ( t ) && !read_mark ( t, "{" ) ) {

		if ( read_mark ( t, "(" ) )
			read_skip_balanced ( t );
		else
			t.at++;

	}

	read_skip_body ( t );
	read_skip_attributes ( t );

}

int32_t code::declarations_record_whole ( translation& t, specifiers& given, int32_t record_index, int32_t marks_first ) {

	if ( read_take_mark ( t, ":" ) && !declarations_each ( t, record_index, declarations_base ) )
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
	t.records [ record_index ].pending = false;
	t.scopes [ members ].parent = declarations_inside ( t, t.records [ record_index ].scope );
	t.current = members;
	int32_t made = declarations_record_whole ( t, given, record_index, marks_first );
	t.current = outside;

	return made;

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
		t.records [ record_index ].imported = ( marks.flags & READ_IMPORT ) != 0;

		if ( marks.uuid >= 0 )
			t.records [ record_index ].uuid = marks.uuid;

	}

	if ( !read_expect ( t, "{" ) ) {

		t.current = saved;

		return;

	}

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t before = t.at;

		declarations_one ( t, true );

		if ( t.at == before )
			t.at++;

	}

	read_expect ( t, "}" );
	t.records [ record_index ].access = ENTITIES_PUBLIC;

	if ( read_is ( t, KEYWORD_ATTRIBUTE ) )
		read_join ( marks, read_attributes ( t ) );

	if ( t.records [ record_index ].inherits )
		declarations_inherit_default ( t, record_index );

	comparisons_imply_equal ( t, record_index );
	t.records [ record_index ].pack = ( marks.flags & READ_PACKED ) ? 1 : pragmas_at ( t.source.packing, open, 0 );
	t.records [ record_index ].hiding = pragmas_at ( t.source.hiding, open, PRAGMAS_HIDE_OVERRIDDEN );
	scopes_layout ( t, record_index, marks );
	t.current = saved;

}

int32_t code::declarations_lambda_record ( translation& t, int32_t owner ) {

	int32_t index = t.records.count ( );
	record& made = t.records.emplace ( );
	stock::writer spelled;

	spelled.add ( "lambda_" ).number ( t.lambdas++ );
	made.name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	made.scope = t.current;
	made.is_lambda = true;
	made.defining = true;
	made.place = t.at;
	made.owner = owner;
	made.ordinal = linkage_lambda ( t, owner );
	made.type = types_record ( t.types, index );
	t.records [ index ].members = scopes_add ( t, scope_kind::RECORD, t.current, t.records [ index ].name, index );

	return index;

}