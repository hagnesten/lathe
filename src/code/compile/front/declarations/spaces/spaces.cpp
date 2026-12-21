#include "code/compile/front/declarations/spaces/spaces.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

void code::declarations_namespace ( translation& t ) {

	bool is_inline = read_take ( t, KEYWORD_INLINE );

	t.at++;

	if ( !read_mark ( t, "{" ) && read_peek ( t ).kind != token_kind::NAME ) {

		read_problem ( t, t.at, "expected a namespace name" );
		read_skip_statement ( t );

		return;

	}

	int32_t saved = t.current;

	if ( read_mark ( t, "{" ) ) {

		int32_t name = names_intern ( t.names, DECLARATIONS_NAMELESS );
		int32_t found = scopes_find_here ( t, t.current, name );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::NAMESPACE && t.symbols [ found ].scope == t.current ) {

			t.current = t.symbols [ found ].entity;

		} else {

			int32_t inner = scopes_add ( t, scope_kind::NAMESPACE, t.current, name, -1 );
			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::NAMESPACE );

			t.symbols [ declared ].entity = inner;
			t.scopes [ inner ].internal = true;
			t.scopes [ inner ].inline_namespace = is_inline;
			t.scopes [ t.current ].used.push ( inner );
			t.current = inner;

		}

	}

	for ( bool named = t.current == saved; named; ) {

		int32_t name = read_name ( t );

		if ( name < 0 )
			break;

		int32_t found = scopes_find_here ( t, t.current, name );
		int32_t inner = -1;

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::NAMESPACE && t.symbols [ found ].scope == t.current ) {

			inner = t.symbols [ found ].entity;

		} else {

			inner = scopes_add ( t, scope_kind::NAMESPACE, t.current, name, -1 );

			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::NAMESPACE );

			t.symbols [ declared ].entity = inner;

			if ( is_inline ) {

				t.scopes [ inner ].inline_namespace = true;
				t.scopes [ t.current ].used.push ( inner );

			}

			if ( t.current == ENTITIES_GLOBAL_SCOPE && names_is ( t.names, name, "std" ) )
				t.std_scope = inner;

		}

		t.current = inner;

		if ( !read_take_mark ( t, "::" ) )
			break;

	}

	if ( read_expect ( t, "{" ) ) {

		while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

			int32_t before = t.at;

			declarations_one ( t, false );

			if ( t.at == before )
				t.at++;

		}

		read_expect ( t, "}" );

	}

	t.current = saved;

}

void code::declarations_using ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( read_take ( t, KEYWORD_NAMESPACE ) ) {

		resolved named;

		if ( !qualify_parse ( t, named, false ) || named.kind != symbol_kind::NAMESPACE ) {

			read_problem ( t, place, "using namespace needs a namespace" );
			read_skip_statement ( t );

			return;

		}

		t.scopes [ t.current ].used.push ( t.symbols [ named.symbol ].entity );
		read_expect ( t, ";" );

		return;

	}

	if ( read_take ( t, KEYWORD_ENUM ) ) {

		int32_t type = 0;
		int32_t named_place = t.at;

		if ( !qualify_type ( t, type ) || types_kind ( t.types, type ) != type_kind::ENUM || types_at ( t.types, type ).entity < 0 ) {

			read_problem ( t, named_place, "using enum needs an enumeration" );
			read_skip_statement ( t );

			return;

		}

		t.scopes [ t.current ].used.push ( t.enums [ types_at ( t.types, type ).entity ].members );
		read_expect ( t, ";" );

		return;

	}

	if ( read_peek ( t ).kind == token_kind::NAME && read_mark ( t, "=", 1 ) ) {

		int32_t name = read_peek ( t ).name;

		t.at += 2;

		int32_t type = declarations_type_id ( t );

		if ( type != 0 ) {

			int32_t made = scopes_declare ( t, t.current, name, symbol_kind::TYPE );

			t.symbols [ made ].type = type;

		}

		read_expect ( t, ";" );

		return;

	}

	resolved named;

	if ( !qualify_parse ( t, named, false ) || named.symbol < 0 || !named.qualified ) {

		read_problem ( t, place, "using needs a qualified name" );
		read_skip_statement ( t );

		return;

	}

	for ( int32_t walk = named.symbol; walk >= 0; walk = t.symbols [ walk ].next ) {

		symbol copied = t.symbols [ walk ];

		if ( copied.name != named.name )
			continue;

		int32_t made = scopes_declare ( t, t.current, copied.name, copied.kind );
		int32_t next = t.symbols [ made ].next;

		t.symbols [ made ] = copied;
		t.symbols [ made ].scope = t.current;
		t.symbols [ made ].next = next;

		if ( copied.kind != symbol_kind::FUNCTION && copied.kind != symbol_kind::TEMPLATE )
			break;

	}

	read_expect ( t, ";" );

}

void code::declarations_linkage ( translation& t ) {

	t.at++;

	const piece& language = read_peek ( t );
	stock::text named;

	string_value ( language.letters, language.size, named );

	if ( named != "C" && named != "C++" )
		read_problem ( t, t.at, "only extern \"C\" and extern \"C++\" are known" );

	bool c = named == "C";

	t.at++;

	if ( c )
		t.extern_c++;

	if ( read_take_mark ( t, "{" ) ) {

		while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

			int32_t before = t.at;

			declarations_one ( t, false );

			if ( t.at == before )
				t.at++;

		}

		read_expect ( t, "}" );

	} else {

		declarations_one ( t, false );

	}

	if ( c )
		t.extern_c--;

}