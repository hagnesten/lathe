#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/plain_c/extras/extras.h"
#include "code/compile/front/abbreviated/abbreviated.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/declarations/messages/messages.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/spaces/spaces.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/declarations/templated/templated.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

void code::declarations_unit ( translation& t ) {

	while ( !read_end ( t ) ) {

		int32_t before = t.at;

		t.c_year = t.at < t.opening_tokens ? 0 : t.unit_c_year;
		t.extern_c = t.c_year > 0 ? 1 : 0;
		declarations_one ( t, false );

		if ( t.at == before )
			t.at++;

	}

	c_close_open ( t );
	extras_close ( t );

}

void code::declarations_one ( translation& t, bool member ) {

	if ( !read_step ( t ) || !read_enter ( t ) ) {

		read_leave ( t );

		return;

	}

	if ( read_take_mark ( t, ";" ) ) {

		read_leave ( t );

		return;

	}

	if ( !member ) {

		t.withholds_in = t.current;
		t.withheld.clear ( );

	}

	if ( !member && read_is ( t, KEYWORD_EXPORT ) ) {

		attached_export ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_NAMESPACE ) || ( read_is ( t, KEYWORD_INLINE ) && read_is ( t, KEYWORD_NAMESPACE, 1 ) ) ) {

		declarations_namespace ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_TEMPLATE ) ) {

		if ( read_mark ( t, "<", 1 ) )
			templated_declaration ( t );
		else
			templated_instantiation ( t );

		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_EXTERN ) && read_is ( t, KEYWORD_TEMPLATE, 1 ) ) {

		templated_instantiation ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_USING ) ) {

		declarations_using ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_STATIC_ASSERT ) ) {

		declarations_static_assert ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_IF_EXISTS ) || read_is ( t, KEYWORD_IF_NOT_EXISTS ) ) {

		if ( declarations_if_exists ( t ) ) {

			while ( !read_end ( t ) && !read_mark ( t, "}" ) )
				declarations_one ( t, member );

			read_expect ( t, "}" );

		}

		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_EXTERN ) && read_peek ( t, 1 ).kind == token_kind::STRING ) {

		declarations_linkage ( t );
		read_leave ( t );

		return;

	}

	if ( member && ( read_is ( t, KEYWORD_PUBLIC ) || read_is ( t, KEYWORD_PRIVATE ) || read_is ( t, KEYWORD_PROTECTED ) ) && read_mark ( t, ":", 1 ) ) {

		int32_t holder = scopes_record_of ( t, t.current );

		if ( holder >= 0 )
			t.records [ holder ].access = read_is ( t, KEYWORD_PUBLIC ) ? ENTITIES_PUBLIC : read_is ( t, KEYWORD_PROTECTED ) ? ENTITIES_PROTECTED : ENTITIES_PRIVATE;

		t.at += 2;
		read_leave ( t );

		return;

	}

	stock::list < template_parameter > invented;

	if ( t.instantiating < 0 && abbreviated_ahead ( t, invented ) ) {

		templated_function ( t, invented, { } );
		read_leave ( t );

		return;

	}

	int32_t record_index = member ? scopes_record_of ( t, t.current ) : -1;
	specifiers special;
	int32_t owner = -1;
	int32_t scope = -1;
	uint32_t kind = declarations_special_find ( t, special, owner, scope );

	if ( kind != 0 ) {

		declarations_special ( t, kind, owner, scope, special );
		read_leave ( t );

		return;

	}

	if ( guides_named ( t ) >= 0 ) {

		guides_declaration ( t );
		read_leave ( t );

		return;

	}

	specifiers given;
	int32_t start = t.at;
	int32_t errors = t.errors;

	if ( !declarations_specifiers ( t, given ) ) {

		read_skip_statement ( t );
		read_leave ( t );

		return;

	}

	if ( given.type == 0 ) {

		const piece& here = read_peek ( t );
		stock::writer message;

		if ( t.errors == errors && here.kind == token_kind::NAME && here.name >= KEYWORD_FINAL ) {

			message.add ( "unknown type name " ).add ( here.letters, here.size );
			read_problem ( t, t.at, message );

		} else if ( t.errors == errors ) {

			read_problem ( t, t.at == start ? t.at : start, "expected a declaration" );

		}

		read_skip_statement ( t );
		read_leave ( t );

		return;

	}

	if ( given.is_friend && record_index >= 0 ) {

		declarations_friend ( t, given );
		read_leave ( t );

		return;

	}

	if ( read_mark ( t, ";" ) ) {

		permission_settle ( t, -1, -1 );

		if ( member && record_index >= 0 && given.defined_type && types_is_record ( t.types, given.type ) && t.records [ types_at ( t.types, types_unqualified ( t.types, given.type ) ).entity ].name < 0 )
			declarations_anonymous ( t, record_index, given.type, start );
		else if ( !member && t.scopes [ t.current ].kind == scope_kind::NAMESPACE && declarations_is_anonymous ( t, given ) && t.records [ types_at ( t.types, types_unqualified ( t.types, given.type ) ).entity ].is_union )
			declarations_anonymous_static ( t, given, declarations_global );

		t.at++;
		read_leave ( t );

		return;

	}

	for ( ;; ) {

		declarator named;
		bool nameless = member && record_index >= 0 && read_mark ( t, ":" );

		if ( nameless ) {

			named.type = given.type;
			named.place = t.at;

		} else if ( !declarations_declarator ( t, given.type, named, false ) || read_failed ( t ) ) {

			read_skip_statement ( t );
			read_leave ( t );

			return;

		}

		permission_settle ( t, named.scope, named.name );

		if ( named.name < 0 && !nameless ) {

			read_problem ( t, named.place, "this declaration needs a name" );
			read_skip_statement ( t );
			read_leave ( t );

			return;

		}

		if ( given.is_typedef ) {

			int32_t made = scopes_declare ( t, t.current, named.name, symbol_kind::TYPE );

			if ( given.defined_type )
				linkage_name_type ( t, named.type, named.name );

			t.symbols [ made ].type = vectors_aligned ( t, declarations_full_type ( t, named ), named.marks.align );
			declarations_alias_align ( t, made, given, named );

		} else if ( types_kind ( t.types, named.type ) == type_kind::FUNCTION ) {

			declarations_function ( t, given, named, record_index );

			if ( named.has_body ) {

				read_leave ( t );

				return;

			}

		} else if ( member && record_index >= 0 ) {

			declarations_field ( t, given, named, record_index );

		} else {

			declarations_global ( t, given, named );

		}

		if ( read_take_mark ( t, "," ) )
			continue;

		if ( !read_expect ( t, ";" ) )
			read_skip_statement ( t );

		read_leave ( t );

		return;

	}

}

bool code::declarations_if_exists ( translation& t ) {

	bool wanted = read_is ( t, KEYWORD_IF_EXISTS );
	resolved named;

	t.at++;

	if ( !read_expect ( t, "(" ) )
		return false;

	int32_t close = read_close_of ( t, t.at - 1 );
	bool found = qualify_parse ( t, named, true ) && named.kind != symbol_kind::NONE;

	t.at = close + 1;

	if ( !read_mark ( t, "{" ) ) {

		read_problem ( t, t.at, "expected { after this name" );

		return false;

	}

	if ( found != wanted ) {

		read_skip_balanced ( t );

		return false;

	}

	t.at++;

	return true;

}

stock::text code::declarations_message ( translation& t ) {

	stock::writer whole;
	stock::text part;

	for ( ; read_peek ( t ).kind == token_kind::STRING; t.at++ ) {

		string_value ( read_peek ( t ).letters, read_peek ( t ).size, part );
		whole.add ( part );

	}

	return whole.take ( );

}

void code::declarations_static_assert ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "(" ) ) {

		read_skip_statement ( t );

		return;

	}

	bool holds = false;

	if ( !expressions_truth ( t, holds ) ) {

		read_skip_statement ( t );

		return;

	}

	stock::text said;

	if ( read_take_mark ( t, "," ) ) {

		if ( read_peek ( t ).kind == token_kind::STRING || t.c_year > 0 )
			said = declarations_message ( t );
		else
			messages_read ( t, !holds, said );

	}

	read_expect ( t, ")" );
	read_expect ( t, ";" );

	if ( !holds ) {

		stock::writer message;

		message.add ( "static_assert failed" );

		if ( !said.empty ( ) )
			message.add ( ": " ).add ( said );

		read_problem ( t, place, message );

	}

}

void code::declarations_skip_body ( translation& t, int32_t& first, int32_t& end ) {

	first = t.at;
	read_skip_balanced ( t );
	end = t.at;

}