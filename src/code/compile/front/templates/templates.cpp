#include "code/compile/front/templates/templates.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/qualify/qualify.h"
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

void code::templates_save ( translation& t, stock::list < pack_index >& packs, int32_t& at, int32_t& current, bool& pattern, bool& angle, int32_t& split, bool& discard ) {

	packs = stock::move ( t.packs );
	t.packs.clear ( );
	at = t.at;
	current = t.current;
	pattern = t.pattern;
	angle = t.in_angle;
	split = t.split_at;
	discard = t.discard;
	t.in_angle = false;
	t.split_at = -1;

}

void code::templates_restore ( translation& t, stock::list < pack_index >& packs, int32_t at, int32_t current, bool pattern, bool angle, int32_t split, bool discard ) {

	t.packs = stock::move ( packs );
	t.at = at;
	t.current = current;
	t.pattern = pattern;
	t.in_angle = angle;
	t.split_at = split;
	t.discard = discard;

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

			specifiers given;

			made.is_type = false;
			made.type_first = t.at;

			if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

				read_problem ( t, t.at, "expected a template parameter" );

				return false;

			}

			made.type_end = t.at;
			made.value_type = given.type;

		}

		if ( read_take_mark ( t, "..." ) )
			made.pack = true;

		if ( read_peek ( t ).kind == token_kind::NAME && read_peek ( t ).name >= KEYWORD_FINAL )
			made.name = read_name ( t );

		if ( read_take_mark ( t, "=" ) ) {

			made.default_first = t.at;
			made.default_end = read_element_end ( t, t.at, true );
			t.at = made.default_end;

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

		if ( read_take_mark ( t, ">" ) )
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

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	stock::list < template_argument > bound = so_far;
	specifiers made;

	while ( bound.count ( ) < t.templates [ primary ].parameters.count ( ) )
		bound.emplace ( );

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = templates_bind ( t, primary, bound.data ( ), index );
	t.at = one.type_first;

	bool fine = declarations_specifiers ( t, made ) && made.type != 0;

	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	return fine ? made.type : one.value_type;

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

bool code::templates_one_argument ( translation& t, template_argument& out ) {

	const piece& first = read_peek ( t );

	if ( t.pattern && first.kind == token_kind::NAME && templates_argument_ends ( t, 1 ) ) {

		int32_t found = scopes_find ( t, t.current, first.name );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::VALUE && t.symbols [ found ].first == TEMPLATES_PLACEHOLDER ) {

			out.kind = argument_kind::VALUE_PARAM;
			out.value = t.symbols [ found ].value;
			out.type = t.symbols [ found ].type;
			t.at++;

			return true;

		}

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

	if ( out.type != 0 && templates_argument_ends ( t ) )
		return true;

	t.at = start;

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
			bool type_given = given.kind == argument_kind::TYPE;
			bool wrong = one.is_template ? given.kind != argument_kind::TEMPLATE : ( given.kind == argument_kind::TEMPLATE || ( type_given != one.is_type && !( given.kind == argument_kind::TYPE && types_kind ( t.types, given.type ) == type_kind::PARAM && types_at ( t.types, given.type ).variadic ) ) );

			if ( wrong ) {

				stock::writer message;

				message.add ( "template argument " ).number ( i + 1 ).add ( one.is_template ? " must be a template" : one.is_type ? " must be a type" : " must be a value" );
				read_problem ( t, place, message );

				return false;

			}

			if ( given.kind == argument_kind::VALUE ) {

				int32_t value_type = templates_value_type ( t, primary, i, out, given.type );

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

		stock::list < pack_index > packs;
		int32_t at = 0;
		int32_t current = 0;
		bool pattern = false;
		bool angle = false;
		int32_t split = -1;
		bool discard = false;
		stock::list < template_argument > so_far = out;

		templates_save ( t, packs, at, current, pattern, angle, split, discard );

		while ( so_far.count ( ) < parameters.count ( ) ) {

			template_argument filler;

			so_far.push ( filler );

		}

		t.current = templates_bind ( t, primary, so_far.data ( ), i );
		t.at = one.default_first;
		t.pattern = pattern;

		template_argument made;
		bool fine = templates_one_argument ( t, made );

		templates_restore ( t, packs, at, current, pattern, angle, split, discard );

		if ( !fine )
			return false;

		if ( made.kind == argument_kind::VALUE ) {

			int32_t value_type = templates_value_type ( t, primary, i, out, made.type );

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

			if ( given.kind == argument_kind::VALUE_PARAM )
				t.symbols [ named ].first = TEMPLATES_PLACEHOLDER;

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

bool code::templates_deduce ( translation& t, int32_t pattern, int32_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	if ( !read_step ( t ) )
		return false;

	const type_entry p = types_at ( t.types, pattern );

	if ( !p.dependent )
		return pattern == actual;

	const type_entry a = types_at ( t.types, actual );

	switch ( p.kind ) {

		case type_kind::PARAM: {

			int32_t index = p.entity;
			int32_t target = actual;

			if ( index < 0 || index >= bound.count ( ) )
				return false;

			if ( p.qualifiers != 0 ) {

				if ( ( a.qualifiers & p.qualifiers ) != p.qualifiers && a.kind != type_kind::PARAM )
					return false;

				target = types_qualified ( t.types, types_unqualified ( t.types, actual ), static_cast < uint8_t > ( a.qualifiers & ~p.qualifiers ) );

			}

			if ( known [ index ] )
				return bound [ index ].kind == argument_kind::TYPE && bound [ index ].type == target;

			bound [ index ].kind = argument_kind::TYPE;
			bound [ index ].type = target;
			known [ index ] = 1;

			return true;

		}

		case type_kind::POINTER:
		case type_kind::REFERENCE:
		case type_kind::RVALUE:

			if ( a.kind != p.kind || a.qualifiers != p.qualifiers )
				return false;

			return templates_deduce ( t, p.base, a.base, bound, known );

		case type_kind::ARRAY:

			if ( a.kind != type_kind::ARRAY || a.length != p.length )
				return false;

			return templates_deduce ( t, p.base, a.base, bound, known );

		case type_kind::FUNCTION: {

			if ( a.kind != type_kind::FUNCTION || a.count != p.count )
				return false;

			if ( !templates_deduce ( t, p.base, a.base, bound, known ) )
				return false;

			for ( int32_t i = 0; i < p.count; i++ )
				if ( !templates_deduce ( t, t.types.lists [ p.first + i ], t.types.lists [ a.first + i ], bound, known ) )
					return false;

			return true;

		}

		case type_kind::TEMPLATE_ID: {

			stock::list < template_argument > pattern_arguments;

			pattern_arguments.add ( t.types.arguments.data ( ) + p.first, p.count );

			if ( a.kind == type_kind::TEMPLATE_ID ) {

				if ( a.entity != p.entity || a.qualifiers != p.qualifiers )
					return false;

				stock::list < template_argument > actual_arguments;

				actual_arguments.add ( t.types.arguments.data ( ) + a.first, a.count );

				return templates_match_arguments ( t, pattern_arguments.data ( ), pattern_arguments.count ( ), actual_arguments.data ( ), actual_arguments.count ( ), bound, known );

			}

			if ( a.kind != type_kind::RECORD || a.qualifiers != p.qualifiers || a.entity < 0 || t.records [ a.entity ].template_index != p.entity )
				return false;

			stock::list < template_argument > actual_arguments;

			actual_arguments.add ( t.types.arguments.data ( ) + t.records [ a.entity ].arguments_first, t.records [ a.entity ].arguments_count );

			return templates_match_arguments ( t, pattern_arguments.data ( ), pattern_arguments.count ( ), actual_arguments.data ( ), actual_arguments.count ( ), bound, known );

		}

		case type_kind::DEPENDENT:

			return true;

		default:

			return pattern == actual;

	}

}

bool code::templates_match_arguments ( translation& t, const template_argument* pattern, int32_t pattern_count, const template_argument* actual, int32_t actual_count, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	int32_t expanded = -1;

	if ( pattern_count > 0 ) {

		const template_argument& last = pattern [ pattern_count - 1 ];

		if ( last.kind == argument_kind::TYPE && types_kind ( t.types, last.type ) == type_kind::PARAM && types_at ( t.types, last.type ).variadic )
			expanded = types_at ( t.types, last.type ).entity;

	}

	int32_t fixed = expanded >= 0 ? pattern_count - 1 : pattern_count;

	if ( expanded < 0 && actual_count != pattern_count )
		return false;

	if ( expanded >= 0 && actual_count < fixed )
		return false;

	for ( int32_t i = 0; i < fixed; i++ ) {

		const template_argument& p = pattern [ i ];
		const template_argument& a = actual [ i ];

		if ( p.kind == argument_kind::TYPE ) {

			if ( a.kind != argument_kind::TYPE || !templates_deduce ( t, p.type, a.type, bound, known ) )
				return false;

		} else if ( p.kind == argument_kind::VALUE ) {

			if ( a.kind != argument_kind::VALUE || a.value != p.value )
				return false;

		} else if ( p.kind == argument_kind::VALUE_PARAM ) {

			int32_t index = static_cast < int32_t > ( p.value );

			if ( a.kind != argument_kind::VALUE || index < 0 || index >= bound.count ( ) )
				return false;

			if ( known [ index ] && bound [ index ].value != a.value )
				return false;

			bound [ index ] = a;
			known [ index ] = 1;

		} else if ( p.kind == argument_kind::PACK ) {

			if ( a.kind != argument_kind::PACK )
				return false;

			stock::list < template_argument > inner_pattern;
			stock::list < template_argument > inner_actual;

			inner_pattern.add ( t.types.arguments.data ( ) + p.first, p.count );
			inner_actual.add ( t.types.arguments.data ( ) + a.first, a.count );

			if ( !templates_match_arguments ( t, inner_pattern.data ( ), inner_pattern.count ( ), inner_actual.data ( ), inner_actual.count ( ), bound, known ) )
				return false;

		}

	}

	if ( expanded < 0 )
		return true;

	if ( expanded >= bound.count ( ) )
		return false;

	template_argument pack;

	pack.kind = argument_kind::PACK;
	pack.first = types_store_arguments ( t.types, actual + fixed, actual_count - fixed );
	pack.count = actual_count - fixed;

	if ( known [ expanded ] )
		return types_same_arguments ( t.types, t.types.arguments.data ( ) + bound [ expanded ].first, bound [ expanded ].count, t.types.arguments.data ( ) + pack.first, pack.count );

	bound [ expanded ] = pack;
	known [ expanded ] = 1;

	return true;

}

bool code::templates_pattern ( translation& t, int32_t partial, stock::list < template_argument >& out ) {

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	stock::list < template_argument > raw;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = templates_bind_placeholders ( t, partial, nullptr, nullptr );
	t.at = t.templates [ partial ].pattern_first - 1;
	t.pattern = true;
	t.discard = true;

	bool fine = templates_argument_list ( t, raw ) && templates_normalize ( t, t.templates [ partial ].primary, raw, out, t.templates [ partial ].place );

	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	return fine;

}

bool code::templates_more_special ( translation& t, int32_t a, int32_t b ) {

	stock::list < template_argument > pattern_a;
	stock::list < template_argument > pattern_b;

	if ( !templates_pattern ( t, a, pattern_a ) || !templates_pattern ( t, b, pattern_b ) )
		return false;

	stock::list < template_argument > bound;
	stock::list < uint8_t > known;

	bound.resize ( t.templates [ b ].parameters.count ( ) );
	known.fill ( t.templates [ b ].parameters.count ( ), 0 );

	bool b_takes_a = templates_match_arguments ( t, pattern_b.data ( ), pattern_b.count ( ), pattern_a.data ( ), pattern_a.count ( ), bound, known );

	bound.clear ( );
	bound.resize ( t.templates [ a ].parameters.count ( ) );
	known.fill ( t.templates [ a ].parameters.count ( ), 0 );

	bool a_takes_b = templates_match_arguments ( t, pattern_a.data ( ), pattern_a.count ( ), pattern_b.data ( ), pattern_b.count ( ), bound, known );

	return b_takes_a && !a_takes_b;

}

int32_t code::templates_choose_partial ( translation& t, int32_t primary, const template_argument* arguments, int32_t count, stock::list < template_argument >& bound ) {

	int32_t best = -1;
	stock::list < int32_t > partials = t.templates [ primary ].partials;

	for ( int32_t partial : partials ) {

		stock::list < template_argument > pattern;
		stock::list < template_argument > found;
		stock::list < uint8_t > known;
		int32_t wanted = t.templates [ partial ].parameters.count ( );

		if ( !templates_pattern ( t, partial, pattern ) )
			continue;

		found.resize ( wanted );
		known.fill ( wanted, 0 );

		if ( !templates_match_arguments ( t, pattern.data ( ), pattern.count ( ), arguments, count, found, known ) )
			continue;

		bool complete = true;

		for ( uint8_t one : known )
			complete = complete && one != 0;

		if ( !complete )
			continue;

		if ( best >= 0 && !templates_more_special ( t, partial, best ) )
			continue;

		best = partial;
		bound = stock::move ( found );

	}

	return best;

}

int32_t code::templates_instantiate ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const template_argument& one = arguments [ i ];
		bool dependent = one.kind == argument_kind::VALUE_PARAM || ( one.kind == argument_kind::TYPE && types_is_dependent ( t.types, one.type ) );

		for ( int32_t k = 0; one.kind == argument_kind::PACK && k < one.count; k++ ) {

			const template_argument& inner = t.types.arguments [ one.first + k ];

			dependent = dependent || inner.kind == argument_kind::VALUE_PARAM || ( inner.kind == argument_kind::TYPE && types_is_dependent ( t.types, inner.type ) );

		}

		if ( dependent )
			return types_template_id ( t.types, template_index, arguments, count );

	}

	int32_t key = types_template_id ( t.types, template_index, arguments, count );
	int32_t found = stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

	if ( found >= 0 )
		return t.records [ found ].type;

	if ( t.records.count ( ) > UNIT_MOST_INSTANCES ) {

		read_problem ( t, place, "too many template instances; a template may never end" );
		t.stopped = true;

		return 0;

	}

	int32_t index = t.records.count ( );
	record& made = t.records.emplace ( );

	made.name = t.templates [ template_index ].name;
	made.scope = t.templates [ template_index ].scope;
	made.is_class = t.templates [ template_index ].is_class;
	made.template_index = template_index;
	made.arguments_first = types_store_arguments ( t.types, arguments, count );
	made.arguments_count = count;
	made.place = place;
	made.type = types_record ( t.types, index );
	stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), index );

	stock::list < template_argument > bound;
	int32_t chosen = templates_choose_partial ( t, template_index, arguments, count, bound );
	int32_t bindings = chosen >= 0 ? templates_bind ( t, chosen, bound.data ( ), bound.count ( ) ) : templates_bind ( t, template_index, arguments, count );
	int32_t source = chosen >= 0 ? chosen : template_index;
	int32_t members = scopes_add ( t, scope_kind::RECORD, bindings, t.records [ index ].name, index );
	int32_t injected = scopes_declare ( t, members, t.records [ index ].name, symbol_kind::TYPE );

	t.symbols [ injected ].type = t.records [ index ].type;
	t.records [ index ].members = members;
	t.records [ index ].bindings = bindings;
	t.records [ index ].marks_first = t.templates [ source ].marks_first;

	if ( !t.templates [ source ].has_body )
		return t.records [ index ].type;

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.pattern = false;
	t.discard = false;
	t.current = members;

	int32_t emit = t.emit;
	int32_t instantiating = t.instantiating;

	t.instantiating = -1;

	t.emit = -1;

	if ( t.templates [ source ].bases_first >= 0 ) {

		t.at = t.templates [ source ].bases_first;
		declarations_bases ( t, index );

	}

	t.emit = emit;
	t.at = t.templates [ source ].first;

	if ( read_enter ( t ) )
		declarations_record_body ( t, index );

	read_leave ( t );
	t.instantiating = instantiating;
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	return t.records [ index ].type;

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

int32_t code::templates_alias ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;

	if ( t.templates [ template_index ].first < 0 )
		return types_dependent ( t.types );

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return 0;

	}

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = templates_bind ( t, template_index, arguments, count );
	t.at = t.templates [ template_index ].first;
	t.in_angle = false;

	int32_t type = declarations_type_id ( t );

	if ( type != 0 && t.at != t.templates [ template_index ].end ) {

		read_problem ( t, t.at, "expected ; after the type of an alias template" );
		type = 0;

	}

	templates_restore ( t, packs, at, current, pattern, angle, split, discard );
	read_leave ( t );

	if ( type == 0 )
		read_note ( t, place, "while using this alias template" );

	return type;

}

int32_t code::templates_variable ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	int32_t key = types_template_id ( t.types, template_index, arguments, count );
	int32_t found = stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

	if ( found >= 0 )
		return found;

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	specifiers given;
	declarator named;
	int32_t emit = t.emit;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );

	int32_t bindings = templates_bind ( t, template_index, arguments, count );

	t.current = bindings;
	t.at = t.templates [ template_index ].first;
	t.pattern = false;
	t.discard = false;
	t.emit = -1;

	int32_t made = -1;

	if ( declarations_specifiers ( t, given ) && declarations_declarator ( t, given.type, named, false ) ) {

		int32_t type = named.type;

		if ( types_kind ( t.types, type ) == type_kind::AUTO )
			type = declarations_deduce ( t, type, given.is_constexpr );
		else if ( given.is_constexpr && types_kind ( t.types, type ) != type_kind::ARRAY )
			type = types_qualified ( t.types, type, TYPES_CONST );

		stock::writer spelled;
		int32_t scope = t.templates [ template_index ].scope;

		if ( scope > 0 ) {

			scopes_write_name ( t, scope, spelled );
			spelled.add ( "::" );

		}

		spelled.add ( names_letters ( t.names, named.name ) ).letter ( '<' );
		scopes_write_arguments ( t, arguments, count, spelled );
		spelled.letter ( '>' );

		bool internal = scopes_internal ( t, scope );
		stock::writer linked;

		if ( internal )
			linked.add ( spelled.get ( ), spelled.size ( ) );
		else
			mangle_variable_template ( t, template_index, arguments, count, type, linked );

		int32_t symbol = ir_symbol_find ( t.module, linked.get ( ), linked.size ( ) );

		if ( symbol < 0 ) {

			symbol = ir_symbol_add ( t.module, linked.get ( ), linked.size ( ), ir_symbol_kind::DATA );
			t.module.symbols [ symbol ].shown = stock::text ( spelled.get ( ), spelled.size ( ) );

		}

		t.module.symbols [ symbol ].local = internal;
		t.module.symbols [ symbol ].shared = !internal;
		t.module.symbols [ symbol ].file = t.tokens [ named.place ].file;
		t.module.symbols [ symbol ].line = t.tokens [ named.place ].line;

		int32_t index = t.variables.count ( );
		variable& one = t.variables.emplace ( );

		one.name = named.name;
		one.type = type;
		one.storage = storage_kind::GLOBAL;
		one.place = named.place;
		one.symbol = symbol;
		made = scopes_declare ( t, bindings, named.name, symbol_kind::VARIABLE );
		t.symbols [ made ].entity = index;
		t.symbols [ made ].type = type;
		stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), made );

		if ( types_is_integer ( t.types, type ) && types_is_const ( t.types, type ) && read_mark ( t, "=" ) ) {

			int32_t start = t.at;
			int32_t failures = t.quiet_failures;
			operand value;

			t.at++;
			t.quiet++;

			bool known = expressions_constant ( t, value ) && t.quiet_failures == failures;

			t.quiet--;
			t.quiet_failures = failures;
			t.at = start;

			if ( known ) {

				t.variables [ index ].known = true;
				t.variables [ index ].number = convert_wrap ( t, value.number, type );

			}

		}

		if ( scopes_complete ( t, type, named.place ) )
			initialize_global ( t, symbol, type, named.place );

	}

	t.emit = emit;
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	return made;

}

int32_t code::templates_pack_of ( translation& t, int32_t type ) {

	for ( int32_t step = 0; step < 64 && type > 0; step++ ) {

		const type_entry one = types_at ( t.types, type );

		if ( one.kind == type_kind::PARAM )
			return one.variadic ? one.entity : -1;

		if ( one.kind != type_kind::POINTER && one.kind != type_kind::REFERENCE && one.kind != type_kind::RVALUE && one.kind != type_kind::ARRAY )
			return -1;

		type = types_unqualified ( t.types, one.base );

	}

	return -1;

}

bool code::templates_deduce_argument ( translation& t, int32_t pattern, const operand& argument, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	if ( !types_is_dependent ( t.types, pattern ) || argument.kind == operand_kind::BRACED )
		return true;

	if ( argument.kind == operand_kind::OVERLOADS ) {

		operand only = argument.symbol >= 0 ? calls_only ( t, argument ) : argument;

		return only.kind == operand_kind::OVERLOADS || templates_deduce_argument ( t, pattern, only, bound, known );

	}

	int32_t actual = argument.type;

	if ( types_is_reference ( t.types, pattern ) ) {

		int32_t inner = types_at ( t.types, pattern ).base;

		if ( types_kind ( t.types, pattern ) == type_kind::RVALUE && types_kind ( t.types, inner ) == type_kind::PARAM && types_at ( t.types, inner ).qualifiers == 0 && argument.lvalue )
			actual = types_reference ( t.types, actual );

		uint8_t stripped = types_at ( t.types, inner ).qualifiers;

		if ( stripped != 0 && !types_is_reference ( t.types, actual ) )
			actual = types_qualified ( t.types, types_unqualified ( t.types, actual ), static_cast < uint8_t > ( types_at ( t.types, actual ).qualifiers & ~stripped ) );

		pattern = types_unqualified ( t.types, inner );

	} else {

		const type_entry given = types_at ( t.types, actual );

		if ( given.kind == type_kind::ARRAY )
			actual = types_pointer ( t.types, given.base );
		else if ( given.kind == type_kind::FUNCTION )
			actual = types_pointer ( t.types, actual );
		else
			actual = types_unqualified ( t.types, actual );

		pattern = types_unqualified ( t.types, pattern );

	}

	return templates_deduce ( t, pattern, actual, bound, known );

}

bool code::templates_function_pattern ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known, int32_t& type, int32_t& pack_position ) {

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	specifiers given;
	declarator named;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = templates_bind_placeholders ( t, template_index, known, is_known );
	t.at = t.templates [ template_index ].first;
	t.pattern = true;
	t.discard = true;

	bool fine = declarations_specifiers ( t, given ) && declarations_declarator ( t, given.type, named, false );

	type = named.type;
	pack_position = named.pack_first;
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	return fine && types_kind ( t.types, type ) == type_kind::FUNCTION;

}

int32_t code::templates_function ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, int32_t place ) {

	stock::list < template_parameter > parameters = t.templates [ template_index ].parameters;
	stock::list < template_argument > bound;
	stock::list < uint8_t > known;
	int32_t wanted = parameters.count ( );

	bound.resize ( wanted );
	known.fill ( wanted, 0 );

	int32_t used = 0;

	for ( int32_t i = 0; i < wanted && used < explicit_count; i++ ) {

		if ( parameters [ i ].pack ) {

			bound [ i ].kind = argument_kind::PACK;
			bound [ i ].first = types_store_arguments ( t.types, explicit_arguments + used, explicit_count - used );
			bound [ i ].count = explicit_count - used;
			known [ i ] = 1;
			used = explicit_count;

			break;

		}

		template_argument given = explicit_arguments [ used++ ];

		if ( ( given.kind == argument_kind::TYPE ) != parameters [ i ].is_type )
			return -1;

		if ( given.kind == argument_kind::VALUE ) {

			given.value = convert_wrap ( t, given.value, parameters [ i ].value_type );
			given.type = parameters [ i ].value_type;

		}

		bound [ i ] = given;
		known [ i ] = 1;

	}

	if ( used < explicit_count )
		return -1;

	bool complete = true;

	for ( uint8_t one : known )
		complete = complete && one != 0;

	if ( !complete && arguments ) {

		int32_t type = 0;
		int32_t pack_position = -1;

		if ( !templates_function_pattern ( t, template_index, bound.data ( ), known.data ( ), type, pack_position ) )
			return -1;

		const type_entry function_type = types_at ( t.types, type );

		for ( int32_t i = 0; i < function_type.count && i < count; i++ ) {

			if ( i == pack_position )
				break;

			if ( !templates_deduce_argument ( t, t.types.lists [ function_type.first + i ], arguments [ i ], bound, known ) )
				return -1;

		}

		if ( pack_position >= 0 && pack_position < function_type.count ) {

			int32_t pattern = t.types.lists [ function_type.first + pack_position ];
			int32_t pack = templates_pack_of ( t, pattern );

			if ( pack >= 0 && pack < wanted && !known [ pack ] ) {

				stock::list < template_argument > elements;

				for ( int32_t j = pack_position; j < count; j++ ) {

					stock::list < template_argument > local = bound;
					stock::list < uint8_t > local_known = known;

					if ( !templates_deduce_argument ( t, pattern, arguments [ j ], local, local_known ) || !local_known [ pack ] )
						return -1;

					for ( int32_t i = 0; i < wanted; i++ ) {

						if ( i == pack || known [ i ] || !local_known [ i ] )
							continue;

						bound [ i ] = local [ i ];
						known [ i ] = 1;

					}

					elements.push ( local [ pack ] );

				}

				bound [ pack ].kind = argument_kind::PACK;
				bound [ pack ].first = types_store_arguments ( t.types, elements.data ( ), elements.count ( ) );
				bound [ pack ].count = elements.count ( );
				known [ pack ] = 1;

			}

		}

	}

	for ( int32_t i = 0; i < wanted; i++ ) {

		if ( known [ i ] )
			continue;

		if ( parameters [ i ].pack ) {

			bound [ i ].kind = argument_kind::PACK;
			bound [ i ].first = 0;
			bound [ i ].count = 0;
			known [ i ] = 1;

			continue;

		}

		if ( parameters [ i ].default_first < 0 )
			return -1;

		stock::list < pack_index > packs;
		int32_t at = 0;
		int32_t current = 0;
		bool pattern = false;
		bool angle = false;
		int32_t split = -1;
		bool discard = false;
		template_argument made;

		templates_save ( t, packs, at, current, pattern, angle, split, discard );
		t.current = templates_bind ( t, template_index, bound.data ( ), i );
		t.at = parameters [ i ].default_first;

		bool fine = templates_one_argument ( t, made );

		templates_restore ( t, packs, at, current, pattern, angle, split, discard );

		if ( !fine )
			return -1;

		bound [ i ] = made;
		known [ i ] = 1;

	}

	if ( !concepts_template_holds ( t, template_index, bound.data ( ), bound.count ( ), place ) )
		return -1;

	return templates_function_instance ( t, template_index, bound.data ( ), bound.count ( ), place );

}

int32_t code::templates_function_instance ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	int32_t key = types_template_id ( t.types, template_index, arguments, count );
	int32_t found = stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

	if ( found >= 0 )
		return found;

	if ( t.functions.count ( ) > UNIT_MOST_INSTANCES ) {

		read_problem ( t, place, "too many function template instances" );
		t.stopped = true;

		return -1;

	}

	int32_t definition = t.templates [ template_index ].definition;
	int32_t made = templates_replay ( t, template_index, template_index, arguments, count, -1 );

	if ( made < 0 )
		return -1;

	stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), made );

	if ( definition >= 0 )
		templates_replay ( t, definition, template_index, arguments, count, made );
	else if ( !t.templates [ template_index ].has_body ) {

		template_instance& waiting = t.templates [ template_index ].instances.emplace ( );

		waiting.key = key;
		waiting.entity = made;

	}

	return made;

}

int32_t code::templates_replay ( translation& t, int32_t from, int32_t template_index, const template_argument* arguments, int32_t count, int32_t known ) {

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	int32_t saved_instantiating = t.instantiating;
	int32_t saved_instantiated = t.instantiated;
	int32_t saved_first = t.instantiating_first;
	int32_t saved_count = t.instantiating_count;
	int32_t emit = t.emit;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = templates_bind ( t, from, arguments, count );
	t.at = t.templates [ from ].first;
	t.pattern = false;
	t.discard = false;
	t.instantiating = template_index;
	t.instantiating_first = types_store_arguments ( t.types, arguments, count );
	t.instantiating_count = count;
	t.instantiated = known;
	t.emit = -1;

	if ( read_enter ( t ) )
		declarations_one ( t, t.templates [ template_index ].record >= 0 );

	read_leave ( t );

	int32_t made = t.instantiated;

	t.emit = emit;
	t.instantiating = saved_instantiating;
	t.instantiated = saved_instantiated;
	t.instantiating_first = saved_first;
	t.instantiating_count = saved_count;
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	return made;

}

bool code::templates_vague ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( !one.dependent )
		return false;

	if ( one.kind == type_kind::DEPENDENT )
		return true;

	if ( one.kind == type_kind::TEMPLATE_ID ) {

		for ( int32_t i = 0; i < one.count; i++ )
			if ( t.types.arguments [ one.first + i ].kind == argument_kind::TYPE && templates_vague ( t, t.types.arguments [ one.first + i ].type ) )
				return true;

		return false;

	}

	if ( one.kind == type_kind::FUNCTION )
		for ( int32_t i = 0; i < one.count; i++ )
			if ( templates_vague ( t, t.types.lists [ one.first + i ] ) )
				return true;

	return one.base > 0 && templates_vague ( t, one.base );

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

	for ( int32_t walk = scopes_find_here ( t, target, name ); walk >= 0; walk = t.symbols [ walk ].next ) {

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

		if ( !templates_function_pattern ( t, before, nullptr, nullptr, old_type, old_pack ) || !templates_function_pattern ( t, index, nullptr, nullptr, new_type, new_pack ) || old_type != new_type || old_pack != new_pack )
			continue;

		if ( !body ) {

			if ( templates_vague ( t, new_type ) )
				continue;

			return true;

		}

		t.templates [ index ].scope = t.templates [ before ].scope;
		t.templates [ before ].definition = index;
		t.templates [ before ].has_body = true;

		stock::list < template_instance > waiting = t.templates [ before ].instances;

		t.templates [ before ].instances.clear ( );

		for ( const template_instance& one : waiting ) {

			stock::list < template_argument > arguments;
			const type_entry key = types_at ( t.types, one.key );

			arguments.add ( t.types.arguments.data ( ) + key.first, key.count );
			templates_replay ( t, index, before, arguments.data ( ), arguments.count ( ), one.entity );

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

	if ( stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) ) >= 0 ) {

		read_problem ( t, place, "this specialization comes after the same arguments were already used" );

		return -1;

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

			if ( made >= 0 )
				t.records [ made ].is_class = is_class;

			if ( made < 0 || read_take_mark ( t, ";" ) ) {

				if ( made < 0 )
					read_skip_statement ( t );

				return;

			}

			if ( !read_mark ( t, "{" ) ) {

				read_expect ( t, "{" );
				read_skip_statement ( t );

				return;

			}

			t.records [ made ].marks_first = marks_first;
			declarations_record_body ( t, made );
			read_expect ( t, ";" );

			return;

		}

		declarations_one ( t, scopes_record_of ( t, t.current ) >= 0 );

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

	int32_t requires_first = -1;
	int32_t requires_end = -1;

	if ( read_take ( t, KEYWORD_REQUIRES ) ) {

		requires_first = t.at;
		requires_end = concepts_skip_constraint ( t, t.at );
		t.at = requires_end;

	}

	if ( read_is ( t, KEYWORD_STRUCT ) || read_is ( t, KEYWORD_CLASS ) || read_is ( t, KEYWORD_UNION ) ) {

		bool is_class = read_is ( t, KEYWORD_CLASS );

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
			made.parameters = parameters;
			made.primary = primary;
			made.pattern_first = t.at + 1;
			made.pattern_end = close;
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
			made.place = name_place;
			made.record = scopes_record_of ( t, t.current );

			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::TEMPLATE );

			t.symbols [ declared ].entity = primary;

		}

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

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	specifiers given;
	declarator named;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = templates_bind_placeholders ( t, index, nullptr, nullptr );
	t.pattern = true;
	t.discard = true;
	t.at = at;

	bool fine = declarations_specifiers ( t, given ) && declarations_declarator ( t, given.type, named, false );
	int32_t after = t.at;

	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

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

	int32_t target = named.scope >= 0 ? named.scope : t.current;

	if ( templates_merge ( t, index, target ) )
		return;

	if ( named.scope >= 0 && named.scope != t.current ) {

		read_problem ( t, named.place, "this function template was not declared in that scope" );

		return;

	}

	int32_t declared = scopes_declare ( t, target, named.name, symbol_kind::TEMPLATE );

	t.symbols [ declared ].entity = index;

}