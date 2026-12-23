#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/guides/guides.h"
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

			if ( read_mark ( t, "<" ) )
				t.at = read_angle_close ( t, t.at ) + 1;
			else if ( read_mark ( t, "[" ) )
				read_skip_balanced ( t );
			else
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

bool code::declarations_special_words ( translation& t, specifiers& given ) {

	given.place = t.at;

	for ( ;; ) {

		read_join ( given.marks, read_attributes ( t ) );

		if ( read_is ( t, KEYWORD_EXPLICIT ) ) {

			if ( !declarations_explicit ( t, given ) )
				return false;

		} else if ( read_is ( t, KEYWORD_CONSTEXPR ) || read_is ( t, KEYWORD_CONSTEVAL ) ) {

			given.is_constexpr = true;
			given.is_consteval = read_is ( t, KEYWORD_CONSTEVAL );
			given.is_inline = true;
			t.at++;

		} else if ( read_take ( t, KEYWORD_INLINE ) ) {

			given.is_inline = true;

		} else if ( read_take ( t, KEYWORD_VIRTUAL ) ) {

			given.is_virtual = true;

		} else {

			return true;

		}

	}

}

bool code::declarations_is_conversion ( const translation& t, int32_t at ) {

	if ( at + 1 >= t.token_count || t.tokens [ at ].kind != token_kind::NAME || t.tokens [ at ].name != KEYWORD_OPERATOR )
		return false;

	const piece& next = t.tokens [ at + 1 ];

	return next.kind == token_kind::NAME && next.name != KEYWORD_NEW && next.name != KEYWORD_DELETE && next.name != KEYWORD_CO_AWAIT;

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

uint32_t code::declarations_special_find ( translation& t, specifiers& given, int32_t& record_index, int32_t& scope ) {

	int32_t start = t.at;

	record_index = scopes_record_of ( t, t.current );
	scope = -1;

	if ( !declarations_special_words ( t, given ) ) {

		t.at = start;

		return 0;

	}

	if ( record_index >= 0 ) {

		int32_t name = t.records [ record_index ].name;

		if ( read_mark ( t, "~" ) && read_is ( t, name, 1 ) && read_mark ( t, "(", 2 ) )
			return FUNCTION_DESTRUCTOR;

		if ( read_is ( t, name ) && read_mark ( t, "(", 1 ) )
			return FUNCTION_CONSTRUCTOR;

		if ( declarations_is_conversion ( t, t.at ) )
			return FUNCTION_CONVERSION;

	}

	bool destructor = false;
	int32_t name_at = -1;

	record_index = declarations_special_owner ( t, destructor, name_at );

	if ( record_index < 0 ) {

		t.at = start;

		return 0;

	}

	t.at = name_at;
	scope = t.records [ record_index ].members;

	return declarations_is_conversion ( t, name_at ) ? FUNCTION_CONVERSION : destructor ? FUNCTION_DESTRUCTOR : FUNCTION_CONSTRUCTOR;

}

bool code::declarations_special_declarator ( translation& t, uint32_t kind, int32_t scope, declarator& named ) {

	stock::list < int32_t > types;
	bool variadic = false;
	int32_t outside = t.current;
	int32_t result = types_builtin ( type_kind::VOID );

	named.place = t.at;
	named.scope = scope;
	named.special = kind;

	if ( scope >= 0 )
		t.current = declarations_inside ( t, scope );

	if ( kind == FUNCTION_CONVERSION ) {

		t.at++;
		result = declarations_conversion_type ( t );

		if ( result != 0 && !read_mark ( t, "(" ) ) {

			read_problem ( t, t.at, "expected ( ) after the conversion function's type" );
			result = 0;

		}

		if ( result == 0 ) {

			t.current = outside;

			return false;

		}

		named.name = declarations_conversion_name ( t, result );

	} else {

		named.name = names_intern ( t.names, kind == FUNCTION_DESTRUCTOR ? DECLARATIONS_DESTRUCTOR : DECLARATIONS_CONSTRUCTOR );
		t.at += kind == FUNCTION_DESTRUCTOR ? 2 : 1;

	}

	named.parameters_first = t.at;
	declarations_parameters ( t, named, types, variadic );
	declarations_after_parameters ( t, named );
	declarations_needs ( t, named );
	t.current = outside;

	int32_t allowed = kind == FUNCTION_CONVERSION && ( named.object_flags & FUNCTION_SELF ) ? 1 : 0;

	if ( kind != FUNCTION_CONSTRUCTOR && ( types.count ( ) > allowed || variadic ) )
		read_problem ( t, named.place, kind == FUNCTION_DESTRUCTOR ? "a destructor takes no parameters" : "a conversion function takes no parameters" );

	named.type = types_function ( t.types, result, types.data ( ), types.count ( ), variadic );

	named.tried = read_take ( t, KEYWORD_TRY );

	if ( kind == FUNCTION_CONSTRUCTOR && read_take_mark ( t, ":" ) ) {

		named.inits_first = t.at;
		declarations_skip_initializers ( t );
		named.inits_end = t.at;

		if ( !read_mark ( t, "{" ) )
			read_problem ( t, t.at, "expected the constructor's body after its initializers" );

	}

	return !read_failed ( t );

}

void code::declarations_special ( translation& t, uint32_t kind, int32_t record_index, int32_t scope, specifiers& given ) {

	declarator named;

	if ( given.is_virtual && kind == FUNCTION_CONSTRUCTOR ) {

		read_problem ( t, given.place, "a constructor cannot be virtual" );
		given.is_virtual = false;

	}

	if ( !declarations_special_declarator ( t, kind, scope, named ) ) {

		read_skip_statement ( t );

		return;

	}

	int32_t index = declarations_function ( t, given, named, record_index );

	if ( index >= 0 ) {

		function& made = t.functions [ index ];
		record& owner = t.records [ record_index ];
		bool written = ( made.flags & ( FUNCTION_DEFAULTED | FUNCTION_DELETED ) ) == 0;

		made.flags |= kind | ( given.is_explicit ? FUNCTION_EXPLICIT : 0u );

		if ( named.inits_first >= 0 ) {

			made.inits_first = named.inits_first;
			made.inits_end = named.inits_end;

		}

		if ( kind == FUNCTION_DESTRUCTOR ) {

			owner.user_destructor = ( made.flags & FUNCTION_DEFAULTED ) == 0 || ( made.flags & FUNCTION_VIRTUAL );

		} else if ( kind == FUNCTION_CONSTRUCTOR ) {

			owner.user_constructor = true;
			owner.provided_constructor = owner.provided_constructor || written;

			if ( t.instantiating < 0 && ( made.flags & FUNCTION_DEFAULTED ) == 0 && declarations_copies_own ( t, record_index, named ) )
				owner.user_copy = true;

		} else if ( t.instantiating < 0 && owner.conversions.find ( index ) < 0 ) {

			owner.conversions.push ( index );

		}

	}

	if ( !named.has_body && !read_expect ( t, ";" ) )
		read_skip_statement ( t );

}

bool code::declarations_signature ( translation& t, specifiers& given, declarator& named ) {

	if ( guides_named ( t ) >= 0 )
		return guides_declarator ( t, given, named );

	int32_t record_index = -1;
	int32_t scope = -1;
	uint32_t kind = declarations_special_find ( t, given, record_index, scope );

	if ( kind != 0 )
		return declarations_special_declarator ( t, kind, scope, named );

	given = specifiers ( );

	return declarations_specifiers ( t, given ) && declarations_declarator ( t, given.type, named, false );

}