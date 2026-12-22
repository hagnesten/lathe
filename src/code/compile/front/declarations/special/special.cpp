#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/outside/outside.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::declarations_special_owner ( translation& t, bool& destructor, int32_t& name_at ) {

	int32_t at = t.at;
	int32_t scope = t.current;
	int32_t record_index = -1;
	bool first = true;

	destructor = false;
	name_at = -1;

	if ( at < t.token_count && piece_mark ( t.tokens [ at ], "::" ) ) {

		scope = ENTITIES_GLOBAL_SCOPE;
		first = false;
		at++;

	}

	for ( int32_t step = 0; step < 64 && at + 2 < t.token_count; step++ ) {

		const piece& one = t.tokens [ at ];

		if ( one.kind != token_kind::NAME || one.name < KEYWORD_FINAL )
			return -1;

		if ( record_index >= 0 && one.name == t.records [ record_index ].name && piece_mark ( t.tokens [ at + 1 ], "(" ) ) {

			name_at = at;

			return record_index;

		}

		int32_t found = first ? scopes_find ( t, scope, one.name ) : scopes_find_here ( t, scope, one.name );
		int32_t open = piece_mark ( t.tokens [ at + 1 ], "<" ) ? at + 1 : -1;
		first = false;
		at = open >= 0 ? read_angle_close ( t, open ) + 1 : at + 1;

		if ( found < 0 || !piece_mark ( t.tokens [ at ], "::" ) )
			return -1;

		at++;
		symbol named = t.symbols [ found ];

		if ( open >= 0 ) {

			named.kind = symbol_kind::TYPE;
			named.type = outside_class ( t, found, open );

		}

		if ( named.kind == symbol_kind::NAMESPACE ) {

			scope = named.entity;
			record_index = -1;

			continue;

		}

		if ( named.kind != symbol_kind::TYPE || !types_is_record ( t.types, named.type ) )
			return -1;

		instances_finish ( t, named.type );
		record_index = types_at ( t.types, types_unqualified ( t.types, named.type ) ).entity;
		scope = t.records [ record_index ].members;

		if ( declarations_is_conversion ( t, at ) ) {

			name_at = at;

			return record_index;

		}

		if ( at + 2 < t.token_count && piece_mark ( t.tokens [ at ], "~" ) && t.tokens [ at + 1 ].kind == token_kind::NAME && t.tokens [ at + 1 ].name == t.records [ record_index ].name && piece_mark ( t.tokens [ at + 2 ], "(" ) ) {

			destructor = true;
			name_at = at;

			return record_index;

		}

	}

	return -1;

}

void code::declarations_skip_initializers ( translation& t ) {

	for ( int32_t step = 0; step < 100000 && !read_end ( t ); step++ ) {

		while ( !read_end ( t ) && !read_mark ( t, "(" ) && !read_mark ( t, "{" ) && !read_mark ( t, ";" ) ) {

			if ( read_mark ( t, "<" ) ) {

				t.at = read_angle_close ( t, t.at ) + 1;

				continue;

			}

			t.at++;

		}

		if ( !read_mark ( t, "(" ) && !read_mark ( t, "{" ) )
			return;

		read_skip_balanced ( t );
		read_take_mark ( t, "..." );

		if ( !read_take_mark ( t, "," ) )
			return;

	}

}

bool code::declarations_is_conversion ( const translation& t, int32_t at ) {

	if ( at + 1 >= t.token_count || t.tokens [ at ].kind != token_kind::NAME || t.tokens [ at ].name != KEYWORD_OPERATOR )
		return false;

	const piece& next = t.tokens [ at + 1 ];

	return next.kind == token_kind::NAME && next.name != KEYWORD_NEW && next.name != KEYWORD_DELETE;

}

int32_t code::declarations_conversion_type ( translation& t ) {

	specifiers given;
	int32_t place = t.at;

	if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

		read_problem ( t, place, "expected the type a conversion function makes" );

		return 0;

	}

	int32_t type = given.type;

	for ( ;; ) {

		if ( read_take_mark ( t, "*" ) ) {

			type = types_pointer ( t.types, type );

			while ( read_is ( t, KEYWORD_CONST ) || read_is ( t, KEYWORD_VOLATILE ) ) {

				type = types_qualified ( t.types, type, read_is ( t, KEYWORD_CONST ) ? TYPES_CONST : TYPES_VOLATILE );
				t.at++;

			}

			continue;

		}

		if ( read_take_mark ( t, "&" ) ) {

			type = types_reference ( t.types, type );

			continue;

		}

		if ( read_take_mark ( t, "&&" ) ) {

			type = types_rvalue ( t.types, type );

			continue;

		}

		break;

	}

	return type;

}

int32_t code::declarations_conversion_name ( translation& t, int32_t type ) {

	stock::writer spelled;

	spelled.add ( "operator " );
	scopes_write_type ( t, type, spelled );

	return names_intern ( t.names, spelled.get ( ), spelled.size ( ) );

}

int32_t code::declarations_conversion ( translation& t, int32_t record_index, int32_t qualified_scope, int32_t start ) {

	specifiers given;
	declarator named;
	stock::list < int32_t > types;
	bool variadic = false;
	bool explicit_given = false;

	given.is_inline = false;
	given.place = start;

	for ( int32_t k = start; k < t.at; k++ ) {

		if ( t.tokens [ k ].kind != token_kind::NAME )
			continue;

		if ( t.tokens [ k ].name == KEYWORD_INLINE || t.tokens [ k ].name == KEYWORD_CONSTEXPR || t.tokens [ k ].name == KEYWORD_CONSTEVAL )
			given.is_inline = true;

		if ( t.tokens [ k ].name == KEYWORD_CONSTEXPR || t.tokens [ k ].name == KEYWORD_CONSTEVAL )
			given.is_constexpr = true;

		if ( t.tokens [ k ].name == KEYWORD_EXPLICIT )
			explicit_given = true;

		if ( t.tokens [ k ].name == KEYWORD_VIRTUAL )
			given.is_virtual = true;

	}

	named.place = t.at;
	named.scope = qualified_scope;
	t.at++;

	int32_t result = declarations_conversion_type ( t );

	if ( result == 0 ) {

		read_skip_statement ( t );

		return -1;

	}

	named.name = declarations_conversion_name ( t, result );

	if ( !read_mark ( t, "(" ) ) {

		read_problem ( t, t.at, "expected ( ) after the conversion function's type" );
		read_skip_statement ( t );

		return -1;

	}

	declarations_parameters ( t, named, types, variadic );

	if ( !types.empty ( ) || variadic )
		read_problem ( t, named.place, "a conversion function takes no parameters" );

	for ( ;; ) {

		read_skip_attributes ( t );

		if ( read_take ( t, KEYWORD_CONST ) ) {

			named.object_flags |= FUNCTION_CONST;

			continue;

		}

		if ( read_take ( t, KEYWORD_NOEXCEPT ) ) {

			named.no_throw = !( read_mark ( t, "(" ) && read_is ( t, KEYWORD_FALSE, 1 ) );

			if ( read_mark ( t, "(" ) )
				read_skip_balanced ( t );

			continue;

		}

		if ( read_take ( t, KEYWORD_VOLATILE ) || read_take_mark ( t, "&" ) || read_take_mark ( t, "&&" ) || read_take ( t, KEYWORD_OVERRIDE ) || read_take ( t, KEYWORD_FINAL ) )
			continue;

		break;

	}

	named.type = types_function ( t.types, result, nullptr, 0, false );

	int32_t index = declarations_function ( t, given, named, record_index );

	if ( index >= 0 ) {

		t.functions [ index ].flags |= FUNCTION_CONVERSION | ( explicit_given ? FUNCTION_EXPLICIT : 0u );

		if ( t.records [ record_index ].conversions.find ( index ) < 0 )
			t.records [ record_index ].conversions.push ( index );

	}

	if ( !named.has_body && !read_expect ( t, ";" ) )
		read_skip_statement ( t );

	return index;

}

int32_t code::declarations_special ( translation& t, int32_t record_index, int32_t qualified_scope, bool destructor, int32_t start ) {

	specifiers given;
	declarator named;
	stock::list < int32_t > types;
	bool variadic = false;
	int32_t inits_first = -1;
	int32_t inits_end = -1;
	bool explicit_given = false;

	given.is_inline = false;
	given.place = start;

	for ( int32_t k = start; k < t.at; k++ ) {

		if ( t.tokens [ k ].kind != token_kind::NAME )
			continue;

		if ( t.tokens [ k ].name == KEYWORD_INLINE || t.tokens [ k ].name == KEYWORD_CONSTEXPR || t.tokens [ k ].name == KEYWORD_CONSTEVAL )
			given.is_inline = true;

		if ( t.tokens [ k ].name == KEYWORD_CONSTEXPR || t.tokens [ k ].name == KEYWORD_CONSTEVAL )
			given.is_constexpr = true;

		if ( t.tokens [ k ].name == KEYWORD_EXPLICIT )
			explicit_given = true;

		if ( t.tokens [ k ].name == KEYWORD_VIRTUAL )
			given.is_virtual = true;

	}

	if ( given.is_virtual && !destructor ) {

		read_problem ( t, start, "a constructor cannot be virtual" );
		given.is_virtual = false;

	}

	named.place = t.at;
	named.scope = qualified_scope;
	named.name = names_intern ( t.names, destructor ? DECLARATIONS_DESTRUCTOR : DECLARATIONS_CONSTRUCTOR );
	t.at += destructor ? 2 : 1;

	int32_t outside = t.current;

	if ( qualified_scope >= 0 )
		t.current = declarations_inside ( t, qualified_scope );

	declarations_parameters ( t, named, types, variadic );
	t.current = outside;

	while ( read_is ( t, KEYWORD_NOEXCEPT ) ) {

		t.at++;

		if ( read_mark ( t, "(" ) )
			read_skip_balanced ( t );

	}

	if ( destructor && !types.empty ( ) )
		read_problem ( t, named.place, "a destructor takes no parameters" );

	named.type = types_function ( t.types, types_builtin ( type_kind::VOID ), types.data ( ), types.count ( ), variadic );

	if ( !destructor && read_mark ( t, ":" ) ) {

		t.at++;
		inits_first = t.at;
		declarations_skip_initializers ( t );
		inits_end = t.at;

		if ( !read_mark ( t, "{" ) )
			read_problem ( t, t.at, "expected the constructor's body after its initializers" );

	}

	int32_t index = declarations_function ( t, given, named, record_index );

	if ( index >= 0 ) {

		function& made = t.functions [ index ];
		record& owner = t.records [ record_index ];

		made.flags |= ( destructor ? FUNCTION_DESTRUCTOR : FUNCTION_CONSTRUCTOR ) | ( explicit_given ? FUNCTION_EXPLICIT : 0u );

		if ( inits_first >= 0 ) {

			made.inits_first = inits_first;
			made.inits_end = inits_end;

		}

		if ( destructor ) {

			owner.user_destructor = ( made.flags & FUNCTION_DEFAULTED ) == 0 || ( made.flags & FUNCTION_VIRTUAL );

		} else {

			owner.user_constructor = true;
			owner.provided_constructor = owner.provided_constructor || ( made.flags & ( FUNCTION_DEFAULTED | FUNCTION_DELETED ) ) == 0;

			if ( ( made.flags & FUNCTION_DEFAULTED ) == 0 && types.count ( ) == 1 && types_is_reference ( t.types, types [ 0 ] ) && convert_same_unqualified ( t, types_at ( t.types, types [ 0 ] ).base, owner.type ) )
				owner.user_copy = true;

		}

	}

	if ( !named.has_body && !read_expect ( t, ";" ) )
		read_skip_statement ( t );

	return index;

}