#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"

int32_t code::concepts_find ( translation& t, int32_t at ) {

	if ( at < 0 || at >= t.token_count || t.tokens [ at ].kind != token_kind::NAME || t.tokens [ at ].name < KEYWORD_FINAL )
		return -1;

	int32_t found = scopes_find ( t, t.current, t.tokens [ at ].name );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TEMPLATE || !t.templates [ t.symbols [ found ].entity ].is_concept )
		return -1;

	return t.symbols [ found ].entity;

}

int32_t code::concepts_skip_constraint ( translation& t, int32_t from ) {

	int32_t at = from;

	for ( int32_t step = 0; step < 4096 && at < t.token_count; step++ ) {

		const piece& one = t.tokens [ at ];

		if ( piece_mark ( one, "!" ) ) {

			at++;

			continue;

		}

		if ( piece_mark ( one, "(" ) ) {

			at = read_close_of ( t, at ) + 1;

		} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_REQUIRES ) {

			at++;

			if ( at < t.token_count && piece_mark ( t.tokens [ at ], "(" ) )
				at = read_close_of ( t, at ) + 1;

			if ( at < t.token_count && piece_mark ( t.tokens [ at ], "{" ) )
				at = read_close_of ( t, at ) + 1;

		} else if ( one.kind == token_kind::NAME || piece_mark ( one, "::" ) ) {

			if ( piece_mark ( one, "::" ) )
				at++;

			at++;

			if ( at < t.token_count && piece_mark ( t.tokens [ at ], "<" ) )
				at = read_angle_close ( t, at ) + 1;

			while ( at + 1 < t.token_count && piece_mark ( t.tokens [ at ], "::" ) && t.tokens [ at + 1 ].kind == token_kind::NAME ) {

				at += 2;

				if ( at < t.token_count && piece_mark ( t.tokens [ at ], "<" ) )
					at = read_angle_close ( t, at ) + 1;

			}

		} else {

			return at;

		}

		if ( at < t.token_count && ( piece_mark ( t.tokens [ at ], "&&" ) || piece_mark ( t.tokens [ at ], "||" ) ) ) {

			at++;

			continue;

		}

		return at;

	}

	return at;

}

void code::concepts_define ( translation& t, const stock::list < template_parameter >& parameters, int32_t place ) {

	t.at++;

	int32_t name_place = t.at;
	int32_t name = read_name ( t );

	if ( name < 0 || !read_expect ( t, "=" ) ) {

		read_skip_statement ( t );

		return;

	}

	int32_t end = templates_statement_end ( t, t.at );
	int32_t index = t.templates.count ( );
	template_entry& made = t.templates.emplace ( );

	made.is_concept = true;
	made.name = name;
	made.scope = t.current;
	made.parameters = parameters;
	made.first = t.at;
	made.end = end;
	made.place = name_place;
	made.has_body = true;

	int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::TEMPLATE );

	t.symbols [ declared ].entity = index;
	t.at = end;
	read_expect ( t, ";" );

}

bool code::concepts_check ( translation& t, int32_t first, int32_t end, int32_t bindings ) {

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	int32_t failures = t.quiet_failures;

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return false;

	}

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = bindings;
	t.at = first;
	t.discard = true;
	t.pattern = false;
	t.in_angle = false;
	t.quiet++;

	operand value = expressions_binary ( t, 3 );

	t.quiet--;

	bool holds = t.quiet_failures == failures && value.kind == operand_kind::CONSTANT && value.number != 0 && t.at == end;

	t.quiet_failures = failures;
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );
	read_leave ( t );

	return holds;

}

bool code::concepts_satisfied ( translation& t, int32_t concept_index, const template_argument* arguments, int32_t count, int32_t place ) {

	if ( !t.templates [ concept_index ].is_concept )
		return false;

	int32_t bindings = templates_bind ( t, concept_index, arguments, count );

	return concepts_check ( t, t.templates [ concept_index ].first, t.templates [ concept_index ].end, bindings );

}

bool code::concepts_template_holds ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	const stock::list < template_parameter > parameters = t.templates [ template_index ].parameters;
	int32_t requires_first = t.templates [ template_index ].requires_first;
	int32_t requires_end = t.templates [ template_index ].requires_end;

	for ( int32_t i = 0; i < parameters.count ( ) && i < count; i++ ) {

		if ( parameters [ i ].constraint < 0 )
			continue;

		stock::list < template_argument > given;

		if ( arguments [ i ].kind == argument_kind::PACK )
			given.add ( t.types.arguments.data ( ) + arguments [ i ].first, arguments [ i ].count );
		else
			given.push ( arguments [ i ] );

		for ( const template_argument& element : given ) {

			stock::list < template_argument > checked;

			checked.push ( element );

			if ( parameters [ i ].constraint_first >= 0 ) {

				stock::list < pack_index > packs;
				int32_t at = 0;
				int32_t current = 0;
				bool pattern = false;
				bool angle = false;
				int32_t split = -1;
				bool discard = false;
				stock::list < template_argument > extra;

				templates_save ( t, packs, at, current, pattern, angle, split, discard );
				t.current = templates_bind ( t, template_index, arguments, count );
				t.at = parameters [ i ].constraint_first;

				bool fine = templates_argument_list ( t, extra );

				templates_restore ( t, packs, at, current, pattern, angle, split, discard );

				if ( !fine )
					return false;

				for ( const template_argument& one : extra )
					checked.push ( one );

			}

			if ( !concepts_satisfied ( t, parameters [ i ].constraint, checked.data ( ), checked.count ( ), place ) )
				return false;

		}

	}

	if ( requires_first < 0 )
		return true;

	return concepts_check ( t, requires_first, requires_end, templates_bind ( t, template_index, arguments, count ) );

}

bool code::concepts_requirement ( translation& t, int32_t end ) {

	int32_t failures = t.quiet_failures;
	bool discard = t.discard;
	bool angle = t.in_angle;
	bool holds = true;

	t.discard = true;
	t.in_angle = false;
	t.quiet++;

	if ( read_take ( t, KEYWORD_TYPENAME ) ) {

		int32_t type = 0;

		holds = qualify_type ( t, type ) && type != 0 && t.at == end;

	} else if ( read_take ( t, KEYWORD_REQUIRES ) ) {

		operand value = expressions_binary ( t, 3 );

		holds = value.kind == operand_kind::CONSTANT && value.number != 0 && t.at == end;

	} else if ( read_mark ( t, "{" ) ) {

		int32_t close = read_close_of ( t, t.at );

		t.at++;

		operand value = expressions_parse ( t );

		holds = !expressions_is_bad ( value ) && t.at == close;
		t.at = close + 1;
		read_take ( t, KEYWORD_NOEXCEPT );

		if ( holds && read_take_mark ( t, "->" ) ) {

			int32_t concept_index = concepts_find ( t, t.at );

			if ( concept_index < 0 ) {

				holds = false;

			} else {

				stock::list < template_argument > checked;
				template_argument first;

				first.kind = argument_kind::TYPE;
				first.type = value.lvalue ? types_reference ( t.types, value.type ) : types_unqualified ( t.types, value.type );
				checked.push ( first );
				t.at++;

				if ( read_mark ( t, "<" ) ) {

					stock::list < template_argument > extra;

					holds = templates_argument_list ( t, extra );

					for ( const template_argument& one : extra )
						checked.push ( one );

				}

				holds = holds && t.at == end && concepts_satisfied ( t, concept_index, checked.data ( ), checked.count ( ), t.at );

			}

		}

		holds = holds && t.at == end;

	} else {

		operand value = expressions_parse ( t );

		holds = !expressions_is_bad ( value ) && t.at == end;

	}

	t.quiet--;
	holds = holds && t.quiet_failures == failures;
	t.quiet_failures = failures;
	t.discard = discard;
	t.in_angle = angle;

	return holds;

}

code::operand code::concepts_requires ( translation& t ) {

	int32_t saved = t.current;
	int32_t scope = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	t.at++;
	t.current = scope;

	if ( read_mark ( t, "(" ) ) {

		declarator named;
		stock::list < int32_t > types;
		bool variadic = false;

		declarations_parameters ( t, named, types, variadic );

		for ( int32_t i = 0; i < types.count ( ) && i < named.parameter_names.count ( ); i++ ) {

			if ( named.parameter_names [ i ] < 0 )
				continue;

			int32_t index = t.variables.count ( );
			variable& made = t.variables.emplace ( );

			made.name = named.parameter_names [ i ];
			made.type = types [ i ];
			made.storage = storage_kind::GLOBAL;
			made.reference = false;

			int32_t declared = scopes_declare ( t, scope, made.name, symbol_kind::VARIABLE );

			t.symbols [ declared ].entity = index;
			t.symbols [ declared ].type = types [ i ];

		}

	}

	if ( !read_mark ( t, "{" ) ) {

		read_expect ( t, "{" );
		t.current = saved;

		return expressions_bad ( );

	}

	int32_t close = read_close_of ( t, t.at );
	bool all = true;

	t.at++;

	while ( t.at < close && !read_end ( t ) ) {

		int32_t end = templates_statement_end ( t, t.at );

		if ( end > close )
			end = close;

		all = concepts_requirement ( t, end ) && all;
		t.at = end + 1;

	}

	t.at = close + 1;
	t.current = saved;

	return convert_bool ( all );

}