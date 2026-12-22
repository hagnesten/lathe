#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/spaces/spaces.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

void code::declarations_unit ( translation& t ) {

	while ( !read_end ( t ) ) {

		int32_t before = t.at;

		declarations_one ( t, false );

		if ( t.at == before )
			t.at++;

	}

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

	if ( read_is ( t, KEYWORD_NAMESPACE ) || ( read_is ( t, KEYWORD_INLINE ) && read_is ( t, KEYWORD_NAMESPACE, 1 ) ) ) {

		declarations_namespace ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_TEMPLATE ) ) {

		templates_declaration ( t );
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

	int32_t record_index = member ? scopes_record_of ( t, t.current ) : -1;
	specifiers special;

	if ( member && record_index >= 0 && t.instantiating < 0 ) {

		int32_t name = t.records [ record_index ].name;
		int32_t start = t.at;

		if ( !declarations_special_words ( t, special ) ) {

			read_skip_statement ( t );
			read_leave ( t );

			return;

		}

		bool destructor = read_mark ( t, "~" ) && read_is ( t, name, 1 ) && read_mark ( t, "(", 2 );
		bool constructor = read_is ( t, name ) && read_mark ( t, "(", 1 );

		if ( constructor || destructor ) {

			declarations_special ( t, record_index, -1, destructor, special );
			read_leave ( t );

			return;

		}

		if ( declarations_is_conversion ( t, t.at ) ) {

			declarations_conversion ( t, record_index, -1, special );
			read_leave ( t );

			return;

		}

		t.at = start;

	}

	if ( !member && t.instantiating < 0 ) {

		bool destructor = false;
		int32_t name_at = -1;
		int32_t start = t.at;

		declarations_special_words ( t, special );

		int32_t owner = declarations_special_owner ( t, destructor, name_at );

		if ( owner >= 0 ) {

			t.at = name_at;

			if ( declarations_is_conversion ( t, name_at ) )
				declarations_conversion ( t, owner, t.records [ owner ].members, special );
			else
				declarations_special ( t, owner, t.records [ owner ].members, destructor, special );

			read_leave ( t );

			return;

		}

		t.at = start;

	}

	specifiers given;
	int32_t start = t.at;

	if ( !declarations_specifiers ( t, given ) ) {

		read_skip_statement ( t );
		read_leave ( t );

		return;

	}

	if ( given.type == 0 ) {

		const piece& here = read_peek ( t );
		stock::writer message;

		if ( here.kind == token_kind::NAME && here.name >= KEYWORD_FINAL ) {

			message.add ( "unknown type name " ).add ( here.letters, here.size );
			read_problem ( t, t.at, message );

		} else {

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

		if ( member && record_index >= 0 && given.defined_type && types_is_record ( t.types, given.type ) && t.records [ types_at ( t.types, types_unqualified ( t.types, given.type ) ).entity ].name < 0 )
			declarations_anonymous ( t, record_index, given.type, start );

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

		if ( named.name < 0 && !nameless ) {

			read_problem ( t, named.place, "this declaration needs a name" );
			read_skip_statement ( t );
			read_leave ( t );

			return;

		}

		if ( given.is_typedef ) {

			int32_t made = scopes_declare ( t, t.current, named.name, symbol_kind::TYPE );

			t.symbols [ made ].type = named.type;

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

void code::declarations_static_assert ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "(" ) ) {

		read_skip_statement ( t );

		return;

	}

	operand value;

	if ( !expressions_constant ( t, value ) ) {

		read_skip_statement ( t );

		return;

	}

	stock::text said;

	if ( read_take_mark ( t, "," ) ) {

		const piece& message = read_peek ( t );

		if ( message.kind == token_kind::STRING )
			string_value ( message.letters, message.size, said );

		t.at++;

	}

	read_expect ( t, ")" );
	read_expect ( t, ";" );

	if ( value.number == 0 ) {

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