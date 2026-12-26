#include "code/compile/front/declarations/spaces/spaces.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/outside/outside.h"
#include "code/compile/front/possible/possible.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

void code::declarations_namespace ( translation& t ) {

	bool is_inline = read_take ( t, KEYWORD_INLINE );

	t.at++;
	read_skip_attributes ( t );

	if ( !read_mark ( t, "{" ) && read_peek ( t ).kind != token_kind::NAME ) {

		read_problem ( t, t.at, "expected a namespace name" );
		read_skip_statement ( t );

		return;

	}

	if ( !is_inline && read_mark ( t, "=", 1 ) ) {

		declarations_namespace_alias ( t );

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

		if ( read_take ( t, KEYWORD_INLINE ) )
			is_inline = true;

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
		is_inline = false;

		int32_t tags = read_skip_attributes ( t ).tags;

		if ( tags >= 0 )
			t.scopes [ inner ].tags = tags;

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

void code::declarations_namespace_alias ( translation& t ) {

	int32_t name = read_name ( t );
	int32_t place = ++t.at;
	resolved named;

	if ( !qualify_parse ( t, named, false ) || named.kind != symbol_kind::NAMESPACE ) {

		read_problem ( t, place, "a namespace alias needs a namespace" );
		read_skip_statement ( t );

		return;

	}

	int32_t target = t.symbols [ named.symbol ].entity;
	int32_t made = scopes_declare ( t, t.current, name, symbol_kind::NAMESPACE );

	t.symbols [ made ].entity = target;
	read_expect ( t, ";" );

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

	int32_t alias = t.at;
	int32_t name = read_peek ( t ).name;
	attribute_set marks;

	if ( read_peek ( t ).kind == token_kind::NAME ) {

		t.at++;
		marks = read_attributes ( t );

	}

	if ( t.at > alias && read_take_mark ( t, "=" ) ) {

		int32_t type = declarations_type_id ( t );

		if ( type != 0 ) {

			int32_t made = scopes_declare ( t, t.current, name, symbol_kind::TYPE );

			t.symbols [ made ].type = marks.vector != 0 ? vectors_of ( t, type, marks.vector, alias ) : type;
			t.symbols [ made ].align = marks.align;

		}

		read_expect ( t, ";" );

		return;

	}

	t.at = alias;

	if ( !declarations_each ( t, scopes_record_of ( t, t.current ), declarations_using_one ) ) {

		read_skip_statement ( t );

		return;

	}

	read_expect ( t, ";" );

}

int32_t code::declarations_inherited ( translation& t ) {

	int32_t start = t.at;

	read_take ( t, KEYWORD_TYPENAME );

	if ( read_peek ( t ).kind != token_kind::NAME || read_peek ( t ).name < KEYWORD_FINAL ) {

		t.at = start;

		return -1;

	}

	int32_t name = read_name ( t );
	int32_t open = read_mark ( t, "<" ) ? t.at : -1;

	if ( open >= 0 )
		t.at = read_angle_close ( t, open ) + 1;

	bool same = read_mark ( t, "::" ) && read_is ( t, name, 1 );
	int32_t found = same ? scopes_find_holder ( t, t.current, name ) : -1;
	int32_t type = found < 0 ? 0 : open >= 0 ? outside_class ( t, found, open ) : t.symbols [ found ].type;

	if ( type == 0 || !types_is_record ( t.types, type ) ) {

		t.at = start;

		return -1;

	}

	t.at += 2;

	return types_at ( t.types, types_unqualified ( t.types, type ) ).entity;

}

void code::declarations_inherit ( translation& t, int32_t record_index, int32_t base ) {

	int32_t name = names_intern ( t.names, DECLARATIONS_CONSTRUCTOR );
	int32_t type = t.records [ base ].type;

	t.records [ record_index ].inherits = true;
	t.records [ record_index ].user_constructor = true;

	for ( int32_t walk = initialize_constructors ( t, type ); walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol one = t.symbols [ walk ];

		if ( one.kind == symbol_kind::FUNCTION ) {

			const type_entry shape = types_at ( t.types, t.functions [ one.entity ].type );

			if ( declarations_find_function ( t, t.records [ record_index ].members, name, t.functions [ one.entity ].type, 0, t.functions [ one.entity ].needs ) >= 0 )
				continue;

			if ( shape.count == 0 || ( shape.count == 1 && convert_same_unqualified ( t, types_referred ( t.types, t.types.lists [ shape.first ] ), type ) ) )
				continue;

		}

		int32_t made = scopes_declare ( t, t.records [ record_index ].members, name, one.kind );

		t.symbols [ made ].entity = one.entity;
		t.symbols [ made ].type = one.type;

	}

}

void code::declarations_inherit_default ( translation& t, int32_t record_index ) {

	int32_t name = names_intern ( t.names, DECLARATIONS_CONSTRUCTOR );
	int32_t members = t.records [ record_index ].members;

	const stock::list < int32_t > bases = t.records [ record_index ].bases;
	bool own = false;

	for ( int32_t walk = scopes_head ( t, members, name ); walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( ( one.kind == symbol_kind::FUNCTION ? t.functions [ one.entity ].record : t.templates [ one.entity ].record ) != record_index )
			continue;

		if ( one.kind == symbol_kind::FUNCTION && ( types_at ( t.types, t.functions [ one.entity ].type ).count == 0 || ( !t.functions [ one.entity ].defaults_first.empty ( ) && t.functions [ one.entity ].defaults_first [ 0 ] >= 0 ) ) )
			return;

		own = true;

	}

	for ( int32_t i = 0; i < bases.count ( ) && own; i++ )
		if ( !possible_default ( t, t.records [ bases [ i ] ].type, t.at ).holds )
			return;

	int32_t index = t.functions.count ( );
	function& made = t.functions.emplace ( );

	made.name = name;
	made.scope = members;
	made.context = members;
	made.record = record_index;
	made.type = types_function ( t.types, types_builtin ( type_kind::VOID ), nullptr, 0, false );
	made.flags = FUNCTION_INLINE | FUNCTION_CONSTRUCTOR | FUNCTION_DEFAULTED | FUNCTION_IMPLICIT;
	made.place = t.records [ record_index ].place;

	int32_t declared = scopes_declare ( t, members, name, symbol_kind::FUNCTION );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = t.functions [ index ].type;

}

bool code::declarations_using_one ( translation& t, int32_t holder ) {

	int32_t place = t.at;
	int32_t base = holder >= 0 ? declarations_inherited ( t ) : -1;

	if ( base >= 0 ) {

		declarations_inherit ( t, holder, base );

		return true;

	}

	resolved named;

	read_take ( t, KEYWORD_TYPENAME );

	if ( !qualify_parse ( t, named, false ) || named.symbol < 0 || !named.qualified ) {

		read_problem ( t, place, "using needs a qualified name" );

		return false;

	}

	if ( holder >= 0 && named.kind == symbol_kind::TYPE && types_is_record ( t.types, named.type ) && t.records [ types_at ( t.types, types_unqualified ( t.types, named.type ) ).entity ].members == named.scope ) {

		declarations_inherit ( t, holder, types_at ( t.types, types_unqualified ( t.types, named.type ) ).entity );

		return true;

	}

	int32_t hiding = t.symbols [ named.symbol ].scope;
	int32_t hidden = named.kind == symbol_kind::FUNCTION || named.kind == symbol_kind::VARIABLE ? scopes_head ( t, hiding, named.name ) : -1;

	for ( int32_t walk = hidden >= 0 && t.symbols [ hidden ].kind == symbol_kind::TYPE && !attached_hidden ( t, hidden ) ? hidden : named.symbol; walk >= 0; walk = attached_next ( t, walk ) ) {

		symbol copied = t.symbols [ walk ];

		if ( copied.name != named.name || ( holder >= 0 && copied.kind == symbol_kind::FUNCTION && declarations_find_function ( t, t.current, copied.name, copied.type, t.functions [ copied.entity ].flags & FUNCTION_OBJECT, t.functions [ copied.entity ].needs ) >= 0 ) )
			continue;

		int32_t made = scopes_declare ( t, t.current, copied.name, copied.kind );
		int32_t next = t.symbols [ made ].next;
		uint8_t access = t.symbols [ made ].access;
		int32_t declared = t.symbols [ made ].declared;

		t.symbols [ made ] = copied;
		t.symbols [ made ].access = access;
		t.symbols [ made ].declared = declared;
		t.symbols [ made ].again = -1;
		t.symbols [ made ].exported = t.exporting > 0;
		t.symbols [ made ].scope = t.current;
		t.symbols [ made ].next = next;

		if ( copied.kind != symbol_kind::FUNCTION && copied.kind != symbol_kind::TEMPLATE )
			break;

	}

	return true;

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

	if ( read_mark ( t, "{" ) )
		attached_loosen ( t, t.at, read_close_of ( t, t.at ) + 1 );

	if ( read_take_mark ( t, "{" ) ) {

		while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

			int32_t before = t.at;

			declarations_one ( t, false );

			if ( t.at == before )
				t.at++;

		}

		read_expect ( t, "}" );

	} else {

		t.linked = !read_is ( t, KEYWORD_TEMPLATE );
		declarations_one ( t, false );
		t.linked = false;

	}

	if ( c )
		t.extern_c--;

}