#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/abbreviated/abbreviated.h"
#include "code/compile/front/builtin_types/builtin_types.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/type_of/type_of.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/suffixes/suffixes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/implied/implied.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/concepts/concepts.h"

int32_t code::qualify_pack_index ( const translation& t, int32_t symbol ) {

	for ( int32_t i = t.packs.count ( ) - 1; i >= 0; i-- )
		if ( t.packs [ i ].symbol == symbol )
			return t.packs [ i ].index;

	return -1;

}

bool code::qualify_symbol_value ( translation& t, int32_t index, resolved& out ) {

	const symbol& one = t.symbols [ index ];

	out.symbol = index;
	out.kind = one.kind;
	out.type = one.type;
	out.value = one.value;
	out.object = one.kind == symbol_kind::VALUE ? one.entity : -1;

	if ( one.kind == symbol_kind::PARAMETER_PACK ) {

		int32_t element = qualify_pack_index ( t, index );

		if ( element >= 0 && element < one.count )
			out.pack_element = element;

		return true;

	}

	if ( one.kind != symbol_kind::PACK )
		return true;

	int32_t element = qualify_pack_index ( t, index );

	if ( element < 0 || element >= one.count )
		return true;

	const template_argument& argument = t.types.arguments [ one.first + element ];

	out.pack_element = element;

	if ( argument.kind == argument_kind::TYPE ) {

		out.kind = symbol_kind::TYPE;
		out.type = argument.type;

	} else if ( argument.kind == argument_kind::TEMPLATE ) {

		out.kind = symbol_kind::TEMPLATE;
		out.symbol = one.entity + element;

	} else {

		out.kind = symbol_kind::VALUE;
		out.type = argument.type;
		out.value = argument.value;
		out.object = argument.kind == argument_kind::OBJECT ? static_cast < int32_t > ( argument.value ) : -1;

	}

	return true;

}

bool code::qualify_indexed ( translation& t, int32_t index, resolved& out ) {

	const symbol one = t.symbols [ index ];
	int32_t close = read_close_of ( t, t.at + 1 );
	bool pack = one.kind == symbol_kind::PACK || one.kind == symbol_kind::PARAMETER_PACK;

	if ( t.pattern && ( !pack || templates_dependent ( t, t.at, close ) ) ) {

		out.kind = one.kind == symbol_kind::TYPE ? symbol_kind::TYPE : symbol_kind::VALUE;
		out.type = types_dependent ( t.types );
		t.at = close + 1;

		return true;

	}

	if ( !pack ) {

		read_problem ( t, t.at, "only a parameter pack can be indexed with ...[ ]" );

		return false;

	}

	operand value;
	bool angle = t.in_angle;

	t.at += 2;
	t.in_angle = false;

	bool fine = expressions_constant ( t, value );

	t.in_angle = angle;

	if ( !fine || !read_expect ( t, "]" ) )
		return false;

	if ( value.number < 0 || value.number >= one.count ) {

		stock::writer message;

		message.add ( "the pack " ).add ( names_letters ( t.names, one.name ) ).add ( " has " ).number ( one.count ).add ( one.count == 1 ? " element" : " elements" ).add ( ", so it has none at " ).number ( value.number );
		read_problem ( t, value.place, message );

		return false;

	}

	pack_index chosen;

	chosen.symbol = index;
	chosen.index = static_cast < int32_t > ( value.number );
	t.packs.push ( chosen );
	qualify_symbol_value ( t, index, out );
	t.packs.pop ( );

	return true;

}

int32_t code::qualify_scope_of_type ( translation& t, int32_t type ) {

	instances_finish ( t, type );

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::RECORD && one.entity >= 0 )
		return t.records [ one.entity ].members;

	if ( one.kind == type_kind::ENUM && one.entity >= 0 )
		return t.enums [ one.entity ].members;

	return -1;

}

int32_t code::qualify_scope_of_symbol ( translation& t, int32_t index ) {

	const symbol& one = t.symbols [ index ];

	if ( one.kind == symbol_kind::NAMESPACE )
		return one.entity;

	if ( one.kind == symbol_kind::TYPE )
		return qualify_scope_of_type ( t, one.type );

	return -1;

}

bool code::qualify_decltype_head ( const translation& t ) {

	return read_is ( t, KEYWORD_DECLTYPE ) && read_mark ( t, "(", 1 ) && piece_mark ( t.tokens [ read_close_of ( t, t.at + 1 ) + 1 ], "::" );

}

int32_t code::qualify_decltype ( translation& t ) {

	if ( !t.pattern || !templates_dependent ( t, t.at, read_close_of ( t, t.at ) ) )
		return expressions_asked_type ( t );

	read_skip_balanced ( t );

	return types_dependent ( t.types );

}

void code::qualify_skip_dependent ( translation& t ) {

	while ( read_mark ( t, "::" ) && read_peek ( t, 1 ).kind == token_kind::NAME ) {

		t.at += read_is ( t, KEYWORD_TEMPLATE, 1 ) ? 3 : 2;

		if ( read_mark ( t, "<" ) )
			templates_skip_arguments ( t );

	}

}

bool code::qualify_called_with ( const translation& t ) {

	if ( t.c_year > 0 || !read_mark ( t, "<" ) )
		return false;

	int32_t close = read_angle_close ( t, t.at );

	return close > t.at && close + 1 < t.token_count && piece_mark ( t.tokens [ close ], ">" ) && piece_mark ( t.tokens [ close + 1 ], "(" );

}

bool code::qualify_with_arguments ( translation& t, resolved& out ) {

	out.has_arguments = templates_argument_list ( t, out.arguments );

	return out.has_arguments;

}

void code::qualify_uncover ( const translation& t, resolved& named ) {

	bool covered = named.kind == symbol_kind::FUNCTION || named.kind == symbol_kind::VARIABLE || named.kind == symbol_kind::FIELD;
	int32_t hidden = covered && named.scope >= 0 ? scopes_tag_here ( t, named.scope, named.name ) : -1;

	if ( hidden < 0 || t.symbols [ hidden ].kind != symbol_kind::TYPE )
		return;

	named.kind = symbol_kind::TYPE;
	named.type = t.symbols [ hidden ].type;

}

bool code::qualify_later ( const translation& t, int32_t found, int32_t place ) {

	if ( found < 0 || t.c_year > 0 || t.source.modules.count ( ) > 1 )
		return false;

	const symbol& one = t.symbols [ found ];

	return one.kind == symbol_kind::VARIABLE && one.next < 0 && one.declared > place && one.scope >= 0 && t.scopes [ one.scope ].kind == scope_kind::NAMESPACE;

}

bool code::qualify_parse ( translation& t, resolved& out, bool quiet ) {

	int32_t start = t.at;
	int32_t scope = -1;

	out.symbol = -1;
	out.kind = symbol_kind::NONE;
	out.type = 0;
	out.scope = -1;
	out.name = -1;
	out.place = t.at;
	out.qualified = false;
	out.has_arguments = false;
	out.arguments.clear ( );
	out.pack_element = -1;

	if ( read_mark ( t, "::" ) ) {

		scope = ENTITIES_GLOBAL_SCOPE;
		out.qualified = true;
		t.at++;

	} else if ( qualify_decltype_head ( t ) ) {

		t.at++;
		out.type = qualify_decltype ( t );
		out.kind = symbol_kind::TYPE;

		if ( types_is_dependent ( t.types, out.type ) ) {

			qualify_skip_dependent ( t );

			return true;

		}

		scope = out.type == 0 ? -1 : qualify_scope_of_type ( t, out.type );

		if ( scope < 0 ) {

			if ( out.type != 0 )
				read_problem ( t, start, "this type has no members to name with ::" );

			t.at = start;

			return false;

		}

		out.qualified = true;
		t.at++;

	}

	for ( ;; ) {

		if ( !read_step ( t ) )
			return false;

		if ( scope >= 0 && read_is ( t, KEYWORD_TEMPLATE ) )
			t.at++;

		int32_t place = t.at;
		int32_t name = -1;
		const piece& here = read_peek ( t );

		if ( read_is ( t, KEYWORD_OPERATOR ) ) {

			name = qualify_operator_name ( t );

			if ( name < 0 ) {

				t.at = start;

				return false;

			}

		} else if ( read_mark ( t, "~" ) && read_peek ( t, 1 ).kind == token_kind::NAME && scope >= 0 ) {

			if ( t.scopes [ scope ].kind == scope_kind::RECORD ) {

				out.name = names_intern ( t.names, DECLARATIONS_DESTRUCTOR );
				out.place = place;
				out.scope = scope;
				out.symbol = scopes_find_here ( t, scope, out.name );
				out.kind = symbol_kind::FUNCTION;
				t.at += 2;

				return true;

			}

			stock::writer spelled;
			const piece& after = read_peek ( t, 1 );

			spelled.letter ( '~' ).add ( after.letters, after.size );
			name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
			t.at += 2;

		} else if ( here.kind == token_kind::NAME && here.name >= KEYWORD_FINAL ) {

			name = here.name;
			t.at++;

		} else {

			if ( scope >= 0 && !quiet )
				read_problem ( t, t.at, "expected a name after ::" );

			t.at = start;

			return false;

		}

		int32_t found = scope >= 0 ? scopes_find_here ( t, scope, name ) : read_mark ( t, "::" ) ? scopes_find_holder ( t, t.current, name ) : scopes_find ( t, t.current, name );

		int32_t inside = scope >= 0 ? -1 : scopes_record_of ( t, t.current );

		if ( !out.declares )
			found = implied_assign ( t, inside >= 0 ? t.records [ inside ].members : scope, name, found );

		if ( scope < 0 && qualify_later ( t, found, place ) )
			found = -1;

		out.name = name;
		out.place = place;
		out.scope = scope;

		if ( found < 0 ) {

			out.kind = symbol_kind::NONE;
			out.symbol = -1;

			if ( scope >= 0 && !quiet ) {

				stock::writer message;

				message.add ( names_letters ( t.names, name ) ).add ( " is not declared in " );
				scopes_write_name ( t, scope, message );

				if ( scope == ENTITIES_GLOBAL_SCOPE )
					message.add ( "the global namespace" );

				read_problem ( t, place, message );

			}

			if ( scope >= 0 ) {

				t.at = start;

				return false;

			}

			return !qualify_called_with ( t ) || qualify_with_arguments ( t, out );

		}

		qualify_symbol_value ( t, found, out );

		if ( read_mark ( t, "..." ) && read_mark ( t, "[", 1 ) && !qualify_indexed ( t, found, out ) ) {

			t.at = start;

			return false;

		}

		int32_t injected = -1;

		if ( out.kind == symbol_kind::FUNCTION && read_mark ( t, "<" ) ) {

			injected = templates_function_from ( t, found );
			out.kind = injected >= 0 ? symbol_kind::TEMPLATE : out.kind;

			if ( injected < 0 && qualify_called_with ( t ) )
				return qualify_with_arguments ( t, out );

		}

		if ( out.kind == symbol_kind::TYPE && read_mark ( t, "<" ) ) {

			injected = qualify_injected ( t, found );
			out.kind = injected >= 0 ? symbol_kind::TEMPLATE : out.kind;

		}

		if ( out.kind == symbol_kind::TEMPLATE && read_mark ( t, "<" ) ) {

			int32_t index = injected >= 0 ? injected : t.symbols [ out.symbol ].entity;
			stock::list < template_argument > arguments;

			if ( !templates_arguments ( t, index, arguments ) ) {

				t.at = start;

				return false;

			}

			if ( t.templates [ index ].is_function ) {

				out.has_arguments = true;
				out.arguments = stock::move ( arguments );

				return true;

			}

			if ( t.templates [ index ].is_concept ) {

				out.kind = symbol_kind::VALUE;
				out.type = types_builtin ( type_kind::BOOL );
				out.value = concepts_satisfied ( t, index, arguments.data ( ), arguments.count ( ) ) ? 1 : 0;

				return true;

			}

			if ( t.templates [ index ].is_variable ) {

				if ( instances_open ( t, arguments.data ( ), arguments.count ( ) ) ) {

					out.kind = symbol_kind::VALUE;
					out.type = types_dependent ( t.types );
					out.value = 0;

					return true;

				}

				int32_t made = instances_variable ( t, index, arguments.data ( ), arguments.count ( ), place );

				if ( made < 0 ) {

					t.at = start;

					return false;

				}

				out.kind = symbol_kind::VARIABLE;
				out.symbol = made;
				out.type = t.symbols [ made ].type;

				return true;

			}

			out.type = t.templates [ index ].is_alias ? instances_alias ( t, index, arguments.data ( ), arguments.count ( ), place ) : instances_class ( t, index, arguments.data ( ), arguments.count ( ), place );
			out.kind = symbol_kind::TYPE;

			if ( out.type == 0 ) {

				t.at = start;

				return false;

			}

		}

		if ( !read_mark ( t, "::" ) || ( read_peek ( t, 1 ).kind != token_kind::NAME && !read_mark ( t, "~", 1 ) ) )
			return true;

		if ( out.kind == symbol_kind::TYPE && types_is_dependent ( t.types, out.type ) ) {

			if ( start == 0 || t.tokens [ start - 1 ].name != KEYWORD_TYPENAME )
				t.assumed_types++;

			qualify_skip_dependent ( t );
			out.type = types_dependent ( t.types );

			return true;

		}

		int32_t inner = out.kind == symbol_kind::NAMESPACE ? t.symbols [ found ].entity : out.kind == symbol_kind::TYPE ? qualify_scope_of_type ( t, out.type ) : -1;

		if ( inner < 0 ) {

			if ( !quiet ) {

				stock::writer message;

				message.add ( names_letters ( t.names, name ) ).add ( " has no members to name with ::" );
				read_problem ( t, place, message );

			}

			t.at = start;

			return false;

		}

		t.at++;
		scope = inner;
		out.qualified = true;

	}

}

int32_t code::qualify_injected ( const translation& t, int32_t found ) {

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TYPE || t.scopes [ t.symbols [ found ].scope ].kind != scope_kind::RECORD || types_kind ( t.types, t.symbols [ found ].type ) != type_kind::RECORD )
		return -1;

	const record& named = t.records [ types_at ( t.types, t.symbols [ found ].type ).entity ];

	return named.name == t.symbols [ found ].name ? named.template_index : -1;

}

bool code::qualify_names_class ( const translation& t, int32_t template_index ) {

	const template_entry& one = t.templates [ template_index ];

	return one.parameter < 0 && !one.is_function && !one.is_alias && !one.is_variable && !one.is_concept;

}

bool code::qualify_deduces ( const translation& t, int32_t template_index ) {

	const template_entry& one = t.templates [ template_index ];

	return qualify_names_class ( t, template_index ) || ( one.is_alias && one.parameter < 0 );

}

bool code::qualify_type ( translation& t, int32_t& type ) {

	if ( builtin_types_named ( t ) ) {

		type = builtin_types_read ( t );

		return type != 0;

	}

	int32_t start = t.at;
	const piece& first = read_peek ( t );

	if ( read_is ( t, KEYWORD_DECLTYPE ) && read_mark ( t, "(", 1 ) && !qualify_decltype_head ( t ) ) {

		t.at++;
		type = qualify_decltype ( t );

		return type != 0;

	}

	if ( !( first.kind == token_kind::NAME && first.name >= KEYWORD_FINAL ) && !read_mark ( t, "::" ) && !qualify_decltype_head ( t ) )
		return false;

	resolved found;

	bool fine = qualify_parse ( t, found, true );

	if ( fine && found.kind == symbol_kind::NONE && t.lenient ) {

		if ( read_mark ( t, "<" ) )
			templates_skip_arguments ( t );

		type = types_dependent ( t.types );

		return true;

	}

	if ( fine && found.kind == symbol_kind::TEMPLATE && !found.has_arguments && !t.in_angle && qualify_deduces ( t, t.symbols [ found.symbol ].entity ) ) {

		type = types_auto ( t.types, t.symbols [ found.symbol ].entity );

		return true;

	}

	if ( !fine || found.kind != symbol_kind::TYPE ) {

		t.at = start;

		return false;

	}

	type = found.type;
	t.alias_type = type;
	t.alias_align = found.symbol >= 0 ? t.symbols [ found.symbol ].align : 0;
	permission_type ( t, found );

	return true;

}

bool code::qualify_starts_type ( translation& t ) {

	const piece& first = read_peek ( t );

	if ( first.kind == token_kind::NAME && first.name >= 0 && first.name < KEYWORD_FINAL && !builtin_types_named ( t ) && !qualify_decltype_head ( t ) ) {

		switch ( first.name ) {

			case KEYWORD_VOID: case KEYWORD_BOOL: case KEYWORD_CHAR: case KEYWORD_CHAR8_T: case KEYWORD_CHAR16_T: case KEYWORD_CHAR32_T: case KEYWORD_WCHAR_T:
			case KEYWORD_SHORT: case KEYWORD_INT: case KEYWORD_LONG: case KEYWORD_SIGNED: case KEYWORD_UNSIGNED: case KEYWORD_FLOAT: case KEYWORD_DOUBLE:
			case KEYWORD_INT64: case KEYWORD_INT128: case KEYWORD_AUTO: case KEYWORD_CONST: case KEYWORD_VOLATILE: case KEYWORD_ATOMIC: case KEYWORD_COMPLEX: case KEYWORD_BIT_INT: case KEYWORD_STRUCT: case KEYWORD_CLASS: case KEYWORD_UNION:
			case KEYWORD_ENUM: case KEYWORD_TYPENAME: case KEYWORD_DECLTYPE: case KEYWORD_CONSTEXPR: case KEYWORD_STATIC: case KEYWORD_INLINE:
			case KEYWORD_TYPEDEF: case KEYWORD_EXTERN: case KEYWORD_CONSTINIT: case KEYWORD_CONSTEVAL: case KEYWORD_REGISTER: case KEYWORD_MUTABLE:
			case KEYWORD_THREAD_LOCAL: case KEYWORD_VIRTUAL: case KEYWORD_EXPLICIT: case KEYWORD_FRIEND: case KEYWORD_CDECL: case KEYWORD_STDCALL:

				return true;

			default:

				return false;

		}

	}

	if ( abbreviated_constrained ( t ) >= 0 )
		return true;

	int32_t start = t.at;
	int32_t type = 0;
	bool found = qualify_type ( t, type );

	t.at = start;

	return found;

}

int32_t code::qualify_operator_name ( translation& t ) {

	int32_t place = t.at;
	stock::writer spelled;

	t.at++;
	if ( read_peek ( t ).kind == token_kind::STRING )
		return suffixes_operator_name ( t );

	spelled.add ( "operator" );

	if ( read_mark ( t, "(" ) && read_mark ( t, ")", 1 ) ) {

		spelled.add ( "()" );
		t.at += 2;

	} else if ( read_mark ( t, "[" ) && read_mark ( t, "]", 1 ) ) {

		spelled.add ( "[]" );
		t.at += 2;

	} else if ( read_peek ( t ).kind == token_kind::MARK ) {

		const piece& mark = read_peek ( t );

		spelled.add ( mark.letters, mark.size );
		t.at++;

	} else if ( read_take ( t, KEYWORD_CO_AWAIT ) ) {

		spelled.add ( " co_await" );

	} else if ( read_is ( t, KEYWORD_NEW ) || read_is ( t, KEYWORD_DELETE ) ) {

		spelled.add ( read_is ( t, KEYWORD_NEW ) ? " new" : " delete" );
		t.at++;
		dynamic_implicit ( t );

		if ( read_mark ( t, "[" ) && read_mark ( t, "]", 1 ) ) {

			spelled.add ( "[]" );
			t.at += 2;

		}

	} else {

		int32_t type = declarations_conversion_type ( t );

		if ( type == 0 ) {

			read_problem ( t, place, "expected an operator or a type after operator" );

			return -1;

		}

		return declarations_conversion_name ( t, type );

	}

	return names_intern ( t.names, spelled.get ( ), spelled.size ( ) );

}