#include "code/compile/front/templates/templates.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/outside/outside.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/calls/calls.h"
#include "stock/memory/bytes/bytes.h"

void code::templates_save ( translation& t, replay_state& out ) {

	out.packs = stock::move ( t.packs );
	out.at = t.at;
	out.current = t.current;
	out.split_at = t.split_at;
	out.pattern = t.pattern;
	out.in_angle = t.in_angle;
	out.discard = t.discard;
	t.packs.clear ( );
	t.in_angle = false;
	t.split_at = -1;

}

void code::templates_restore ( translation& t, replay_state& from ) {

	t.packs = stock::move ( from.packs );
	t.at = from.at;
	t.current = from.current;
	t.split_at = from.split_at;
	t.pattern = from.pattern;
	t.in_angle = from.in_angle;
	t.discard = from.discard;

}
bool code::templates_close ( translation& t ) {

	if ( read_mark ( t, ">>" ) ) {

		if ( t.split_at == t.at ) {

			t.split_at = -1;
			t.at++;

		} else {

			t.split_at = t.at;

		}

		return true;

	}

	return read_take_mark ( t, ">" );

}

bool code::templates_expansion ( translation& t, int32_t start, int32_t end, int32_t dots, pack_expansion& out ) {

	stock::list < int32_t > opens;

	for ( int32_t i = start; i < end; i++ ) {

		const piece& one = t.tokens [ i ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) )
			opens.push ( i );
		else if ( !opens.empty ( ) && ( piece_mark ( one, ")" ) || piece_mark ( one, "]" ) || piece_mark ( one, "}" ) ) )
			opens.pop ( );

		if ( one.kind != token_kind::NAME || ( i > start && ( piece_mark ( t.tokens [ i - 1 ], "::" ) || piece_mark ( t.tokens [ i - 1 ], "." ) || piece_mark ( t.tokens [ i - 1 ], "->" ) ) ) )
			continue;

		int32_t found = scopes_find ( t, t.current, one.name );

		if ( found < 0 )
			continue;

		const symbol& named = t.symbols [ found ];

		if ( named.kind == symbol_kind::TYPE && types_kind ( t.types, named.type ) == type_kind::PARAM && types_at ( t.types, named.type ).variadic )
			out.placeholder = true;

		if ( ( named.kind != symbol_kind::PACK && named.kind != symbol_kind::PARAMETER_PACK ) || qualify_pack_index ( t, found ) >= 0 || out.symbols.has ( found ) || templates_expanded_inside ( t, opens, i, end, dots ) )
			continue;

		if ( !out.symbols.empty ( ) && named.count != out.length ) {

			stock::writer message;

			message.add ( "the parameter packs " ).add ( names_letters ( t.names, t.symbols [ out.symbols [ 0 ] ].name ) ).add ( " and " ).add ( names_letters ( t.names, one.name ) );
			message.add ( " are expanded together but hold " ).number ( out.length ).add ( " and " ).number ( named.count ).add ( " elements" );
			read_problem ( t, i, message );
			out.length = 0;

			return true;

		}

		out.symbols.push ( found );
		out.length = named.count;

	}

	return !out.symbols.empty ( ) || out.placeholder;

}

bool code::templates_expanded_inside ( const translation& t, const stock::list < int32_t >& opens, int32_t at, int32_t end, int32_t dots ) {

	int32_t inner = 0;
	int32_t outer = opens.count ( );
	int32_t angles = 0;
	bool passed = false;

	for ( int32_t i = at + 1; i < end; i++ ) {

		const piece& one = t.tokens [ i ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) ) {

			inner++;

		} else if ( piece_mark ( one, ")" ) || piece_mark ( one, "]" ) || piece_mark ( one, "}" ) ) {

			if ( inner > 0 ) {

				inner--;

				continue;

			}

			if ( outer == 0 )
				return false;

			int32_t open = opens [ --outer ];

			if ( ( open > 0 && piece_mark ( t.tokens [ open - 1 ], "..." ) ) || piece_mark ( t.tokens [ open + 1 ], "..." ) )
				return true;

			passed = false;
			angles = 0;

		} else if ( inner > 0 ) {

			continue;

		} else if ( piece_mark ( one, "," ) ) {

			passed = passed || angles == 0;

		} else if ( piece_mark ( one, "<" ) && t.tokens [ i - 1 ].kind == token_kind::NAME ) {

			angles++;

		} else if ( piece_mark ( one, ">" ) || piece_mark ( one, ">>" ) ) {

			angles -= piece_mark ( one, ">" ) ? 1 : 2;

			if ( angles < 0 ) {

				angles = 0;
				passed = false;

			}

		} else if ( piece_mark ( one, "..." ) && i != dots && !passed && angles == 0 ) {

			return true;

		}

	}

	return false;

}

void code::templates_element_begin ( translation& t, const pack_expansion& packs, int32_t index ) {

	for ( int32_t symbol : packs.symbols ) {

		pack_index made;

		made.symbol = symbol;
		made.index = index;
		t.packs.push ( made );

	}

}

void code::templates_element_end ( translation& t, const pack_expansion& packs ) {

	for ( int32_t i = 0; i < packs.symbols.count ( ); i++ )
		t.packs.pop ( );

}

bool code::templates_parameters ( translation& t, stock::list < template_parameter >& out ) {

	if ( read_take_mark ( t, ">" ) )
		return true;

	int32_t saved = t.current;
	int32_t scope = scopes_add ( t, scope_kind::BINDINGS, t.current, -1, -1 );
	bool fine = templates_parameter_list ( t, scope, out );

	t.current = saved;

	return fine;

}

bool code::templates_parameter_list ( translation& t, int32_t scope, stock::list < template_parameter >& out ) {

	for ( ;; ) {

		template_parameter made;

		t.current = scope;

		if ( !read_step ( t ) )
			return false;

		int32_t constrained = read_is ( t, KEYWORD_TEMPLATE ) ? -1 : concepts_find ( t, t.at );

		if ( read_is ( t, KEYWORD_TEMPLATE ) ) {

			t.at++;

			if ( read_mark ( t, "<" ) )
				t.at = read_angle_close ( t, t.at ) + 1;

			if ( !read_take ( t, KEYWORD_CLASS ) && !read_take ( t, KEYWORD_TYPENAME ) ) {

				read_problem ( t, t.at, "a template template parameter needs class or typename after its parameters" );

				return false;

			}

			made.is_type = false;
			made.is_template = true;

		} else if ( constrained >= 0 && !read_mark ( t, "::", 1 ) ) {

			made.is_type = true;
			made.constraint = constrained;
			t.at++;

			if ( read_mark ( t, "<" ) ) {

				made.constraint_first = t.at;
				t.at = read_angle_close ( t, t.at ) + 1;
				made.constraint_end = t.at;

			}

		} else if ( read_is ( t, KEYWORD_TYPENAME ) || read_is ( t, KEYWORD_CLASS ) ) {

			t.at++;
			made.is_type = true;

		} else {

			bool pattern = t.pattern;

			t.pattern = true;
			made.is_type = false;
			made.type_first = t.at;

			bool fine = templates_value_parameter ( t, made );

			t.pattern = pattern;

			if ( !fine ) {

				read_problem ( t, t.at, "expected a template parameter" );

				return false;

			}

		}

		if ( made.is_type || made.is_template ) {

			made.pack = read_take_mark ( t, "..." );

			if ( read_peek ( t ).kind == token_kind::NAME && read_peek ( t ).name >= KEYWORD_FINAL )
				made.name = read_name ( t );

		}

		if ( read_take_mark ( t, "=" ) ) {

			made.default_first = t.at;
			made.default_end = read_element_end ( t, t.at, true );
			t.at = made.default_end;

			if ( read_mark ( t, ">>" ) )
				t.split_at = t.at;

		}

		if ( made.name >= 0 && made.is_template ) {

			int32_t declared = scopes_declare ( t, scope, made.name, symbol_kind::TEMPLATE );

			t.symbols [ declared ].entity = templates_placeholder ( t );

		} else if ( made.name >= 0 ) {

			int32_t declared = scopes_declare ( t, scope, made.name, made.is_type ? symbol_kind::TYPE : symbol_kind::VALUE );

			t.symbols [ declared ].type = made.is_type ? types_param ( t.types, out.count ( ), made.pack ) : made.value_type;
			t.symbols [ declared ].value = out.count ( );
			t.symbols [ declared ].first = made.is_type ? 0 : TEMPLATES_PLACEHOLDER;

		}

		out.push ( made );

		if ( read_take_mark ( t, "," ) )
			continue;

		if ( templates_close ( t ) )
			return true;

		read_expect ( t, ">" );

		return false;

	}

}

int32_t code::templates_placeholder ( translation& t ) {

	if ( t.placeholder_template >= 0 )
		return t.placeholder_template;

	int32_t name = names_intern ( t.names, "(template parameter)" );

	t.placeholder_template = t.templates.count ( );

	template_entry& made = t.templates.emplace ( );

	made.is_alias = true;
	made.name = name;
	made.scope = ENTITIES_GLOBAL_SCOPE;
	made.first = -1;
	made.has_body = true;

	return t.placeholder_template;

}

int32_t code::templates_value_type ( translation& t, int32_t primary, int32_t index, const stock::list < template_argument >& so_far, int32_t given ) {

	const template_parameter one = t.templates [ primary ].parameters [ index ];

	if ( types_kind ( t.types, one.value_type ) == type_kind::AUTO )
		return given != 0 ? given : one.value_type;

	if ( !types_is_dependent ( t.types, one.value_type ) || one.type_first < 0 )
		return one.value_type;

	replay_state before;
	stock::list < template_argument > bound = so_far;
	template_parameter made;

	while ( bound.count ( ) < t.templates [ primary ].parameters.count ( ) )
		bound.emplace ( );

	templates_save ( t, before );
	t.current = templates_bind ( t, primary, bound.data ( ), index );
	t.at = one.type_first;

	bool fine = templates_value_parameter ( t, made );

	templates_restore ( t, before );

	return fine ? made.value_type : 0;

}

bool code::templates_value_parameter ( translation& t, template_parameter& out ) {

	specifiers given;
	declarator named;

	if ( !declarations_specifiers ( t, given ) || given.type == 0 || !declarations_declarator ( t, given.type, named, true ) )
		return false;

	out.value_type = declarations_parameter_type ( t, named.type );
	out.name = named.name;
	out.pack = named.pack_parameter;

	return true;

}

int32_t code::templates_function_from ( const translation& t, int32_t symbol ) {

	for ( int32_t walk = symbol; walk >= 0; walk = t.symbols [ walk ].next )
		if ( t.symbols [ walk ].kind == symbol_kind::TEMPLATE && t.templates [ t.symbols [ walk ].entity ].is_function )
			return t.symbols [ walk ].entity;

	return -1;

}

bool code::templates_argument_ends ( const translation& t, int32_t ahead ) {

	return read_mark ( t, ",", ahead ) || read_mark ( t, ">", ahead ) || read_mark ( t, ">>", ahead ) || read_mark ( t, "...", ahead );

}

bool code::templates_may_name_template ( const translation& t ) {

	int32_t at = read_mark ( t, "::" ) ? t.at + 1 : t.at;

	while ( t.tokens [ at ].kind == token_kind::NAME && piece_mark ( t.tokens [ at + 1 ], "::" ) )
		at += 2;

	if ( t.tokens [ at ].kind != token_kind::NAME )
		return false;

	return !piece_mark ( t.tokens [ at + 1 ], "<" ) || piece_mark ( t.tokens [ read_angle_close ( t, at + 1 ) + 1 ], "::" );

}

bool code::templates_named_value ( const translation& t, template_argument& out ) {

	int32_t found = read_peek ( t ).kind == token_kind::NAME ? scopes_find ( t, t.current, read_peek ( t ).name ) : -1;

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::VALUE || t.symbols [ found ].first != TEMPLATES_PLACEHOLDER )
		return false;

	out.kind = t.symbols [ found ].value < 0 ? argument_kind::EXPRESSION : argument_kind::VALUE_PARAM;
	out.value = t.symbols [ found ].value;
	out.type = t.symbols [ found ].type;

	return true;

}

bool code::templates_names_member ( const translation& t, int32_t at ) {

	return at > 0 && ( piece_mark ( t.tokens [ at - 1 ], "::" ) || piece_mark ( t.tokens [ at - 1 ], "." ) || piece_mark ( t.tokens [ at - 1 ], "->" ) );

}

bool code::templates_dependent ( const translation& t, int32_t from, int32_t end ) {

	for ( int32_t i = from; i < end; i++ ) {

		if ( t.tokens [ i ].kind != token_kind::NAME || templates_names_member ( t, i ) )
			continue;

		int32_t found = scopes_find ( t, t.current, t.tokens [ i ].name );

		if ( found < 0 )
			continue;

		const symbol& one = t.symbols [ found ];

		if ( one.kind == symbol_kind::VALUE ? one.first == TEMPLATES_PLACEHOLDER : one.kind == symbol_kind::TEMPLATE ? one.entity == t.placeholder_template : ( one.kind == symbol_kind::TYPE || one.kind == symbol_kind::VARIABLE ) && types_is_dependent ( t.types, one.type ) )
			return true;

	}

	return false;

}

int64_t code::templates_expression_key ( const translation& t, int32_t from, int32_t end ) {

	uint64_t key = 1469598103934665603ull;

	for ( int32_t i = from; i < end; i++ ) {

		const piece& one = t.tokens [ i ];
		int32_t found = one.kind == token_kind::NAME && !templates_names_member ( t, i ) ? scopes_find ( t, t.current, one.name ) : -1;
		uint64_t part = ir_name_key ( one.letters, one.size );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::VALUE && t.symbols [ found ].first == TEMPLATES_PLACEHOLDER )
			part = static_cast < uint64_t > ( t.symbols [ found ].value );
		else if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_is_dependent ( t.types, t.symbols [ found ].type ) )
			part = static_cast < uint64_t > ( t.symbols [ found ].type );

		key = ( key ^ part ) * 1099511628211ull;

	}

	return static_cast < int64_t > ( key );

}

bool code::templates_one_argument ( translation& t, template_argument& out ) {

	int32_t first = t.at;

	if ( t.pattern && templates_argument_ends ( t, 1 ) && templates_named_value ( t, out ) ) {

		t.at++;

		return true;

	}

	if ( templates_may_name_template ( t ) ) {

		int32_t start = t.at;
		resolved named;
		int32_t failures = t.quiet_failures;

		t.quiet++;

		bool fine = qualify_parse ( t, named, true );

		t.quiet--;
		t.quiet_failures = failures;

		if ( fine && named.kind == symbol_kind::TEMPLATE && !named.has_arguments && named.symbol >= 0 && templates_argument_ends ( t ) ) {

			out.kind = argument_kind::TEMPLATE;
			out.value = t.symbols [ named.symbol ].entity;

			return true;

		}

		t.at = start;

	}

	int32_t start = t.at;

	out.type = declarations_try_type ( t );

	if ( out.type != 0 && templates_argument_ends ( t ) ) {

		if ( types_kind ( t.types, out.type ) == type_kind::DEPENDENT )
			out.value = templates_expression_key ( t, first, t.at );

		return true;

	}

	t.at = start;
	int32_t end = read_element_end ( t, start, true );

	if ( t.pattern && templates_dependent ( t, start, end ) ) {

		out.kind = argument_kind::EXPRESSION;
		out.type = types_dependent ( t.types );
		out.value = templates_expression_key ( t, start, end );
		t.at = end;

		return true;

	}

	operand value;
	bool angle = t.in_angle;

	t.in_angle = true;

	bool fine = expressions_constant ( t, value );

	t.in_angle = angle;

	if ( !fine )
		return false;

	out.kind = argument_kind::VALUE;
	out.type = value.type;
	out.value = value.number;

	return true;

}

bool code::templates_argument_list ( translation& t, stock::list < template_argument >& raw ) {

	int32_t open = t.at;

	if ( !read_take_mark ( t, "<" ) )
		return false;

	if ( templates_close ( t ) )
		return true;

	for ( ;; ) {

		if ( !read_step ( t ) )
			return false;

		int32_t start = t.at;
		int32_t end = read_element_end ( t, start, true );
		bool expansion = end > start && piece_mark ( t.tokens [ end - 1 ], "..." );

		if ( !expansion ) {

			template_argument made;

			if ( !templates_one_argument ( t, made ) )
				return false;

			raw.push ( made );

		} else {

			pack_expansion packs;

			if ( !templates_expansion ( t, start, end - 1, end - 1, packs ) ) {

				read_problem ( t, start, "... must follow a pattern that names a parameter pack" );

				return false;

			}

			if ( packs.symbols.empty ( ) ) {

				template_argument made;

				if ( !templates_one_argument ( t, made ) )
					return false;

				raw.push ( made );

			} else {

				for ( int32_t k = 0; k < packs.length; k++ ) {

					template_argument made;

					templates_element_begin ( t, packs, k );
					t.at = start;

					bool fine = templates_one_argument ( t, made );

					templates_element_end ( t, packs );

					if ( !fine )
						return false;

					raw.push ( made );

				}

			}

			t.at = end;

		}

		if ( t.at == end - 1 && read_mark ( t, "..." ) )
			t.at++;

		if ( read_take_mark ( t, "," ) )
			continue;

		if ( templates_close ( t ) )
			return true;

		read_problem ( t, open, "the template argument list is not closed with >" );

		return false;

	}

}

bool code::templates_normalize ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, stock::list < template_argument >& out, int32_t place ) {

	int32_t primary = t.templates [ template_index ].primary >= 0 ? t.templates [ template_index ].primary : template_index;
	stock::list < template_parameter > parameters = t.templates [ primary ].parameters;
	int32_t used = 0;

	out.clear ( );

	for ( int32_t i = 0; i < parameters.count ( ); i++ ) {

		const template_parameter& one = parameters [ i ];

		if ( one.pack ) {

			template_argument pack;

			pack.kind = argument_kind::PACK;
			pack.first = types_store_arguments ( t.types, raw.data ( ) + used, raw.count ( ) - used );
			pack.count = raw.count ( ) - used;
			used = raw.count ( );
			out.push ( pack );

			continue;

		}

		if ( used < raw.count ( ) ) {

			template_argument given = raw [ used++ ];

			if ( !one.is_type && given.kind == argument_kind::TYPE && types_kind ( t.types, given.type ) == type_kind::DEPENDENT )
				given.kind = argument_kind::EXPRESSION;
			bool type_given = given.kind == argument_kind::TYPE;
			bool wrong = one.is_template ? given.kind != argument_kind::TEMPLATE && given.kind != argument_kind::EXPRESSION : ( given.kind == argument_kind::TEMPLATE || ( type_given != one.is_type && !( given.kind == argument_kind::TYPE && types_kind ( t.types, given.type ) == type_kind::PARAM && types_at ( t.types, given.type ).variadic ) ) );

			if ( wrong ) {

				stock::writer message;

				message.add ( "template argument " ).number ( i + 1 ).add ( one.is_template ? " must be a template" : one.is_type ? " must be a type" : " must be a value" );
				read_problem ( t, place, message );

				return false;

			}

			if ( given.kind == argument_kind::VALUE ) {

				int32_t value_type = templates_value_type ( t, primary, i, out, given.type );

				if ( value_type == 0 )
					return false;

				if ( !types_is_dependent ( t.types, value_type ) )
					given.value = convert_wrap ( t, given.value, value_type );

				given.type = value_type;

			}

			out.push ( given );

			continue;

		}

		if ( one.default_first < 0 ) {

			stock::writer message;

			message.add ( "too few template arguments for " ).add ( names_letters ( t.names, t.templates [ primary ].name ) );
			read_problem ( t, place, message );

			return false;

		}

		replay_state before;
		stock::list < template_argument > so_far = out;

		templates_save ( t, before );

		while ( so_far.count ( ) < parameters.count ( ) ) {

			template_argument filler;

			so_far.push ( filler );

		}

		t.current = templates_bind ( t, one.default_names < 0 ? primary : one.default_names, so_far.data ( ), i );
		t.at = one.default_first;
		t.pattern = before.pattern;

		template_argument made;
		bool fine = templates_one_argument ( t, made );

		templates_restore ( t, before );

		if ( !fine )
			return false;

		if ( made.kind == argument_kind::VALUE ) {

			int32_t value_type = templates_value_type ( t, primary, i, out, made.type );

			if ( value_type == 0 )
				return false;

			if ( !types_is_dependent ( t.types, value_type ) )
				made.value = convert_wrap ( t, made.value, value_type );

			made.type = value_type;

		}

		out.push ( made );

	}

	if ( used < raw.count ( ) ) {

		stock::writer message;

		message.add ( "too many template arguments for " ).add ( names_letters ( t.names, t.templates [ primary ].name ) );
		read_problem ( t, place, message );

		return false;

	}

	return true;

}

bool code::templates_arguments ( translation& t, int32_t template_index, stock::list < template_argument >& out ) {

	int32_t place = t.at;
	stock::list < template_argument > raw;

	if ( !templates_argument_list ( t, raw ) )
		return false;

	if ( t.templates [ template_index ].is_function || template_index == t.placeholder_template ) {

		out = stock::move ( raw );

		return true;

	}

	return templates_normalize ( t, template_index, raw, out, place );

}

int32_t code::templates_bind ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count ) {

	const template_entry& one = t.templates [ template_index ];
	int32_t made = scopes_add ( t, scope_kind::BINDINGS, one.scope, -1, template_index );
	stock::list < template_parameter > parameters = one.parameters;

	for ( int32_t i = 0; i < parameters.count ( ) && i < count; i++ ) {

		const template_parameter& parameter = parameters [ i ];
		const template_argument& given = arguments [ i ];

		if ( parameter.name < 0 )
			continue;

		if ( given.kind == argument_kind::PACK ) {

			int32_t named = scopes_declare ( t, made, parameter.name, symbol_kind::PACK );

			t.symbols [ named ].first = given.first;
			t.symbols [ named ].count = given.count;

		} else if ( given.kind == argument_kind::TEMPLATE || parameter.is_template ) {

			int32_t named = scopes_declare ( t, made, parameter.name, symbol_kind::TEMPLATE );

			t.symbols [ named ].entity = given.kind == argument_kind::TEMPLATE ? static_cast < int32_t > ( given.value ) : templates_placeholder ( t );

		} else if ( given.kind == argument_kind::TYPE ) {

			int32_t named = scopes_declare ( t, made, parameter.name, symbol_kind::TYPE );

			t.symbols [ named ].type = given.type;

		} else {

			int32_t named = scopes_declare ( t, made, parameter.name, symbol_kind::VALUE );

			t.symbols [ named ].type = given.type;
			t.symbols [ named ].value = given.value;

			if ( given.kind == argument_kind::VALUE_PARAM || given.kind == argument_kind::EXPRESSION )
				t.symbols [ named ].first = TEMPLATES_PLACEHOLDER;

			if ( given.kind == argument_kind::EXPRESSION )
				t.symbols [ named ].value = -1;

		}

	}

	return made;

}

int32_t code::templates_bind_placeholders ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known ) {

	const template_entry& one = t.templates [ template_index ];
	int32_t made = scopes_add ( t, scope_kind::BINDINGS, one.scope, -1, template_index );
	stock::list < template_parameter > parameters = one.parameters;

	for ( int32_t i = 0; i < parameters.count ( ); i++ ) {

		const template_parameter& parameter = parameters [ i ];

		if ( parameter.name < 0 )
			continue;

		if ( known && is_known && is_known [ i ] ) {

			const template_argument& given = known [ i ];
			int32_t named = scopes_declare ( t, made, parameter.name, given.kind == argument_kind::PACK ? symbol_kind::PACK : given.kind == argument_kind::TEMPLATE ? symbol_kind::TEMPLATE : given.kind == argument_kind::TYPE ? symbol_kind::TYPE : symbol_kind::VALUE );

			t.symbols [ named ].type = given.type;
			t.symbols [ named ].value = given.value;
			t.symbols [ named ].first = given.first;
			t.symbols [ named ].count = given.count;

			if ( given.kind == argument_kind::TEMPLATE )
				t.symbols [ named ].entity = static_cast < int32_t > ( given.value );

			continue;

		}

		if ( parameter.is_template ) {

			int32_t named = scopes_declare ( t, made, parameter.name, symbol_kind::TEMPLATE );

			t.symbols [ named ].entity = templates_placeholder ( t );

		} else if ( parameter.is_type ) {

			int32_t named = scopes_declare ( t, made, parameter.name, symbol_kind::TYPE );

			t.symbols [ named ].type = types_param ( t.types, i, parameter.pack );

		} else {

			int32_t named = scopes_declare ( t, made, parameter.name, symbol_kind::VALUE );

			t.symbols [ named ].type = parameter.value_type;
			t.symbols [ named ].value = i;
			t.symbols [ named ].first = TEMPLATES_PLACEHOLDER;

		}

	}

	return made;

}

int32_t code::templates_skip_bases ( translation& t ) {

	if ( !read_mark ( t, ":" ) )
		return -1;

	int32_t first = t.at + 1;

	t.at++;

	while ( !read_end ( t ) && !read_mark ( t, "{" ) && !read_mark ( t, ";" ) ) {

		if ( read_mark ( t, "<" ) ) {

			t.at = read_angle_close ( t, t.at ) + 1;

			continue;

		}

		if ( read_mark ( t, "(" ) || read_mark ( t, "[" ) ) {

			read_skip_balanced ( t );

			continue;

		}

		t.at++;

	}

	return first;

}

int32_t code::templates_statement_end ( const translation& t, int32_t from ) {

	int32_t depth = 0;

	for ( int32_t at = from; at < t.token_count; at++ ) {

		const piece& one = t.tokens [ at ];

		if ( one.kind == token_kind::END )
			return at;

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) )
			depth++;
		else if ( piece_mark ( one, ")" ) || piece_mark ( one, "]" ) || piece_mark ( one, "}" ) )
			depth--;
		else if ( depth <= 0 && piece_mark ( one, ";" ) )
			return at;

	}

	return t.token_count - 1;

}

bool code::templates_same_tokens ( const translation& t, int32_t a, int32_t b, int32_t a_first, int32_t a_end, int32_t b_first, int32_t b_end ) {

	if ( a_first < 0 || b_first < 0 )
		return a_first < 0 && b_first < 0;

	if ( a_end - a_first != b_end - b_first )
		return false;

	const stock::list < template_parameter >& left = t.templates [ a ].parameters;
	const stock::list < template_parameter >& right = t.templates [ b ].parameters;

	for ( int32_t i = 0; i < a_end - a_first; i++ ) {

		const piece& one = t.tokens [ a_first + i ];
		const piece& other = t.tokens [ b_first + i ];
		bool renamed = false;

		for ( int32_t k = 0; k < left.count ( ) && k < right.count ( ) && !renamed; k++ )
			renamed = one.kind == token_kind::NAME && other.kind == token_kind::NAME && one.name == left [ k ].name && other.name == right [ k ].name;

		if ( !renamed && ( one.kind != other.kind || one.size != other.size || !stock::bytes_equal ( one.letters, other.letters, one.size ) ) )
			return false;

	}

	return true;

}

bool code::templates_same_constraints ( const translation& t, int32_t a, int32_t b ) {

	const template_entry& left = t.templates [ a ];
	const template_entry& right = t.templates [ b ];

	if ( !templates_same_tokens ( t, a, b, left.requires_first, left.requires_end, right.requires_first, right.requires_end ) )
		return false;

	for ( int32_t i = 0; i < left.parameters.count ( ); i++ ) {

		const template_parameter& one = left.parameters [ i ];
		const template_parameter& other = right.parameters [ i ];

		if ( one.is_type != other.is_type || one.is_template != other.is_template || one.pack != other.pack || one.constraint != other.constraint )
			return false;

		if ( !templates_same_tokens ( t, a, b, one.constraint_first, one.constraint_end, other.constraint_first, other.constraint_end ) )
			return false;

	}

	return true;

}

bool code::templates_merge ( translation& t, int32_t index, int32_t target ) {

	int32_t name = t.templates [ index ].name;

	for ( int32_t walk = scopes_head ( t, target, name ); walk >= 0; walk = t.symbols [ walk ].next ) {

		int32_t before = t.symbols [ walk ].entity;

		if ( t.symbols [ walk ].kind != symbol_kind::TEMPLATE || t.symbols [ walk ].scope != target || before == index || !t.templates [ before ].is_function )
			continue;

		bool body = t.templates [ index ].has_body;

		if ( t.templates [ before ].parameters.count ( ) != t.templates [ index ].parameters.count ( ) || t.templates [ before ].object_flags != t.templates [ index ].object_flags || ( body && t.templates [ before ].has_body ) || !templates_same_constraints ( t, before, index ) )
			continue;

		int32_t old_type = 0;
		int32_t new_type = 0;
		int32_t old_pack = -1;
		int32_t new_pack = -1;

		if ( !deduction_function_pattern ( t, before, nullptr, nullptr, old_type, old_pack ) || !deduction_function_pattern ( t, index, nullptr, nullptr, new_type, new_pack ) || old_type != new_type || old_pack != new_pack )
			continue;

		if ( !body && deduction_vague ( t, new_type ) )
			continue;

		if ( t.templates [ index ].home < 0 )
			t.symbols [ walk ].friend_of = -1;

		if ( !body )
			return true;

		if ( t.templates [ index ].home < 0 )
			t.templates [ index ].scope = declarations_inside ( t, scopes_template_home ( t, before ) );
		t.templates [ before ].definition = index;
		t.templates [ before ].has_body = true;

		stock::list < template_instance > waiting = t.templates [ before ].instances;

		t.templates [ before ].instances.clear ( );

		for ( const template_instance& one : waiting ) {

			stock::list < template_argument > arguments;
			const type_entry key = types_at ( t.types, one.key );

			arguments.add ( t.types.arguments.data ( ) + key.first, key.count );
			instances_replay ( t, index, before, arguments.data ( ), arguments.count ( ), one.entity );

			if ( t.functions [ one.entity ].symbol >= 0 )
				calls_request ( t, one.entity );

		}

		return true;

	}

	return false;

}
int32_t code::templates_specialize_record ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, int32_t place ) {

	stock::list < template_argument > arguments;

	if ( !templates_normalize ( t, template_index, raw, arguments, place ) )
		return -1;

	int32_t key = types_template_id ( t.types, template_index, arguments.data ( ), arguments.count ( ) );

	int32_t used = stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

	if ( used >= 0 && ( t.records [ used ].complete || t.records [ used ].defining ) ) {

		read_problem ( t, place, "this specialization comes after the same arguments were already used" );

		return -1;

	}

	if ( used >= 0 ) {

		t.records [ used ].pending = false;
		t.records [ used ].place = place;
		t.scopes [ t.records [ used ].members ].parent = t.current;

		return used;

	}

	int32_t index = t.records.count ( );
	record& made = t.records.emplace ( );

	made.name = t.templates [ template_index ].name;
	made.scope = t.current;
	made.template_index = template_index;
	made.arguments_first = types_store_arguments ( t.types, arguments.data ( ), arguments.count ( ) );
	made.arguments_count = arguments.count ( );
	made.place = place;
	made.type = types_record ( t.types, index );

	int32_t members = scopes_add ( t, scope_kind::RECORD, t.current, made.name, index );
	int32_t injected = scopes_declare ( t, members, t.records [ index ].name, symbol_kind::TYPE );

	t.symbols [ injected ].type = t.records [ index ].type;
	t.records [ index ].members = members;
	stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), index );

	return index;

}

int32_t code::templates_register_function ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, int32_t place ) {

	int32_t key = types_template_id ( t.types, template_index, raw.data ( ), raw.count ( ) );

	return stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

}

void code::templates_declaration ( translation& t ) {

	t.at++;

	if ( !read_expect ( t, "<" ) ) {

		read_skip_statement ( t );

		return;

	}

	if ( read_take_mark ( t, ">" ) ) {

		if ( read_is ( t, KEYWORD_STRUCT ) || read_is ( t, KEYWORD_CLASS ) || read_is ( t, KEYWORD_UNION ) ) {

			bool is_class = read_is ( t, KEYWORD_CLASS );
			bool is_union = read_is ( t, KEYWORD_UNION );

			t.at++;

			int32_t marks_first = t.at;

			read_skip_attributes ( t );

			int32_t name_place = t.at;
			int32_t name = read_name ( t );
			int32_t found = name >= 0 ? scopes_find ( t, t.current, name ) : -1;

			if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TEMPLATE || t.templates [ t.symbols [ found ].entity ].is_function || !read_mark ( t, "<" ) ) {

				read_problem ( t, name_place, "expected a class template and its arguments" );
				read_skip_statement ( t );

				return;

			}

			stock::list < template_argument > raw;

			if ( !templates_argument_list ( t, raw ) ) {

				read_skip_statement ( t );

				return;

			}

			int32_t made = templates_specialize_record ( t, t.symbols [ found ].entity, raw, name_place );

			if ( made < 0 ) {

				read_skip_statement ( t );

				return;

			}

			t.records [ made ].is_class = is_class;
			t.records [ made ].is_union = is_union;

			if ( read_take_mark ( t, ";" ) )
				return;

			specifiers given;

			if ( declarations_record_whole ( t, given, made, marks_first ) == 0 )
				read_skip_statement ( t );

			read_expect ( t, ";" );

			return;

		}

		stock::list < template_parameter > none;
		bool replaces = t.replaces_member;

		if ( outside_specialization ( t, none ) )
			return;

		t.replaces_member = true;
		declarations_one ( t, scopes_record_of ( t, t.current ) >= 0 );
		t.replaces_member = replaces;

		return;

	}

	stock::list < template_parameter > parameters;

	if ( !templates_parameters ( t, parameters ) ) {

		read_skip_statement ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_CONCEPT ) ) {

		concepts_define ( t, parameters, t.at );

		return;

	}

	if ( outside_member ( t, parameters ) || ( !read_is ( t, KEYWORD_USING ) && !read_is ( t, KEYWORD_REQUIRES ) && outside_specialization ( t, parameters ) ) )
		return;

	int32_t requires_first = -1;
	int32_t requires_end = -1;

	if ( read_take ( t, KEYWORD_REQUIRES ) ) {

		requires_first = t.at;
		requires_end = concepts_skip_constraint ( t, t.at );
		t.at = requires_end;

	}

	if ( read_is ( t, KEYWORD_FRIEND ) && ( read_is ( t, KEYWORD_STRUCT, 1 ) || read_is ( t, KEYWORD_CLASS, 1 ) || read_is ( t, KEYWORD_UNION, 1 ) ) ) {

		read_skip_statement ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_STRUCT ) || read_is ( t, KEYWORD_CLASS ) || read_is ( t, KEYWORD_UNION ) ) {

		bool is_class = read_is ( t, KEYWORD_CLASS );
		bool is_union = read_is ( t, KEYWORD_UNION );

		t.at++;

		int32_t marks_first = t.at;

		read_skip_attributes ( t );

		int32_t name_place = t.at;
		int32_t name = read_name ( t );

		if ( name < 0 ) {

			read_skip_statement ( t );

			return;

		}

		int32_t existing = scopes_find_here ( t, t.current, name );
		int32_t primary = existing >= 0 && t.symbols [ existing ].kind == symbol_kind::TEMPLATE ? t.symbols [ existing ].entity : -1;

		if ( read_mark ( t, "<" ) ) {

			if ( primary < 0 ) {

				existing = scopes_find ( t, t.current, name );
				primary = existing >= 0 && t.symbols [ existing ].kind == symbol_kind::TEMPLATE ? t.symbols [ existing ].entity : -1;

			}

			if ( primary < 0 ) {

				read_problem ( t, name_place, "a partial specialization needs its primary template first" );
				read_skip_statement ( t );

				return;

			}

			int32_t index = t.templates.count ( );
			template_entry& made = t.templates.emplace ( );
			int32_t close = read_angle_close ( t, t.at );

			made.name = name;
			made.scope = t.current;
			made.is_class = is_class;
			made.is_union = is_union;
			made.parameters = parameters;
			made.primary = primary;
			made.pattern_first = t.at + 1;
			made.pattern_end = close;
			made.checks = outside_checks ( t, t.at + 1, close );
			made.place = name_place;
			made.record = scopes_record_of ( t, t.current );
			t.at = close + 1;

			int32_t bases_first = templates_skip_bases ( t );

			if ( !read_mark ( t, "{" ) ) {

				read_problem ( t, t.at, "a partial specialization needs a body" );
				read_skip_statement ( t );

				return;

			}

			t.templates [ index ].bases_first = bases_first;
			t.templates [ index ].marks_first = marks_first;
			t.templates [ index ].first = t.at;
			read_skip_balanced ( t );
			t.templates [ index ].end = t.at;
			t.templates [ index ].has_body = true;
			t.templates [ primary ].partials.push ( index );
			read_expect ( t, ";" );

			return;

		}

		if ( primary < 0 ) {

			primary = t.templates.count ( );

			template_entry& made = t.templates.emplace ( );

			made.name = name;
			made.scope = t.current;
			made.is_class = is_class;
			made.is_union = is_union;
			made.place = name_place;
			made.record = scopes_record_of ( t, t.current );

			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::TEMPLATE );

			t.symbols [ declared ].entity = primary;

		}

		templates_keep_defaults ( t, primary, parameters );
		t.templates [ primary ].parameters = parameters;

		if ( read_take_mark ( t, ";" ) )
			return;

		int32_t bases_first = templates_skip_bases ( t );

		if ( !read_mark ( t, "{" ) ) {

			read_expect ( t, "{" );
			read_skip_statement ( t );

			return;

		}

		if ( t.templates [ primary ].has_body ) {

			read_problem ( t, name_place, "this class template is defined twice" );

		}

		t.templates [ primary ].first = t.at;
		t.templates [ primary ].bases_first = bases_first;
		t.templates [ primary ].marks_first = marks_first;
		read_skip_balanced ( t );
		t.templates [ primary ].end = t.at;
		t.templates [ primary ].has_body = true;
		read_expect ( t, ";" );

		return;

	}

	if ( read_is ( t, KEYWORD_USING ) ) {

		t.at++;

		int32_t name_place = t.at;
		int32_t name = read_name ( t );

		read_skip_attributes ( t );

		if ( name < 0 || !read_expect ( t, "=" ) ) {

			read_skip_statement ( t );

			return;

		}

		int32_t end = templates_statement_end ( t, t.at );
		int32_t alias = t.templates.count ( );
		template_entry& made = t.templates.emplace ( );

		made.is_alias = true;
		made.name = name;
		made.scope = t.current;
		made.parameters = parameters;
		made.first = t.at;
		made.end = end;
		made.place = name_place;
		made.has_body = true;
		made.record = scopes_record_of ( t, t.current );

		int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::TEMPLATE );

		t.symbols [ declared ].entity = alias;
		t.at = end;
		read_expect ( t, ";" );

		return;

	}

	int32_t index = t.templates.count ( );
	template_entry& made = t.templates.emplace ( );

	made.is_function = true;
	made.scope = t.current;
	made.parameters = parameters;
	made.first = t.at;
	made.place = t.at;
	made.record = scopes_record_of ( t, t.current );
	made.access = made.record >= 0 ? t.records [ made.record ].access : ENTITIES_PUBLIC;

	replay_state before;
	specifiers given;
	declarator named;

	templates_save ( t, before );
	t.current = templates_bind_placeholders ( t, index, nullptr, nullptr );
	t.pattern = true;
	t.discard = true;
	t.at = before.at;

	bool fine = declarations_specifiers ( t, given ) && declarations_declarator ( t, given.type, named, false );
	int32_t after = t.at;

	templates_restore ( t, before );

	if ( fine && named.name >= 0 && types_kind ( t.types, named.type ) != type_kind::FUNCTION && named.scope < 0 ) {

		int32_t end = templates_statement_end ( t, after );

		t.templates [ index ].is_function = false;
		t.templates [ index ].is_variable = true;
		t.templates [ index ].name = named.name;
		t.templates [ index ].end = end;
		t.templates [ index ].has_body = true;
		t.templates [ index ].place = named.place;

		int32_t declared = scopes_declare ( t, t.current, named.name, symbol_kind::TEMPLATE );

		t.symbols [ declared ].entity = index;
		t.at = end;
		read_expect ( t, ";" );

		return;

	}

	if ( !fine || named.name < 0 || types_kind ( t.types, named.type ) != type_kind::FUNCTION ) {

		if ( fine && named.name >= 0 )
			read_problem ( t, named.place, "a static member of a class template defined outside the class is not supported yet; set it in the class with inline or constexpr" );

		t.at = after;
		read_skip_statement ( t );

		return;

	}

	t.at = after;

	bool body = read_mark ( t, "{" );

	if ( body )
		read_skip_balanced ( t );
	else
		read_skip_statement ( t );

	t.templates [ index ].requires_first = requires_first >= 0 ? requires_first : named.requires_first;
	t.templates [ index ].requires_end = requires_first >= 0 ? requires_end : named.requires_end;
	t.templates [ index ].name = named.name;
	t.templates [ index ].end = t.at;
	t.templates [ index ].has_body = body;
	t.templates [ index ].place = named.place;

	t.templates [ index ].object_flags = named.object_flags;

	if ( given.is_friend && ( named.scope >= 0 || named.has_arguments ) )
		return;

	if ( given.is_friend ) {

		t.templates [ index ].home = scopes_enclosing_namespace ( t, t.current );
		t.templates [ index ].record = -1;

	}

	int32_t target = named.scope >= 0 ? named.scope : given.is_friend ? t.templates [ index ].home : t.current;

	if ( templates_merge ( t, index, target ) )
		return;

	if ( named.scope >= 0 && named.scope != t.current ) {

		read_problem ( t, named.place, "this function template was not declared in that scope" );

		return;

	}

	int32_t declared = scopes_declare ( t, target, named.name, symbol_kind::TEMPLATE );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].friend_of = given.is_friend ? scopes_record_of ( t, t.current ) : -1;

}

void code::templates_keep_defaults ( translation& t, int32_t template_index, stock::list < template_parameter >& given ) {

	const stock::list < template_parameter > before = t.templates [ template_index ].parameters;
	int32_t names = -1;

	for ( int32_t i = 0; i < before.count ( ) && i < given.count ( ); i++ ) {

		if ( before [ i ].default_first < 0 || given [ i ].default_first >= 0 )
			continue;

		if ( before [ i ].default_names < 0 && names < 0 ) {

			template_entry made;

			names = t.templates.count ( );
			made.scope = t.templates [ template_index ].scope;
			made.parameters = before;
			t.templates.push ( made );

		}

		given [ i ].default_first = before [ i ].default_first;
		given [ i ].default_end = before [ i ].default_end;
		given [ i ].default_names = before [ i ].default_names < 0 ? names : before [ i ].default_names;

	}

}