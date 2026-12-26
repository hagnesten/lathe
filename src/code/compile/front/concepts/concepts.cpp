#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/constants/constants.h"
#include "code/compile/front/constraints/constraints.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/type_of/type_of.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/throws/throws.h"
#include "stock/memory/bytes/bytes.h"

int32_t code::concepts_find ( const translation& t, int32_t at, int32_t& after ) {

	int32_t scope = t.current;

	if ( piece_mark ( t.tokens [ at ], "::" ) ) {

		scope = ENTITIES_GLOBAL_SCOPE;
		at++;

	}

	while ( t.tokens [ at ].kind == token_kind::NAME && t.tokens [ at ].name >= KEYWORD_FINAL ) {

		int32_t found = scopes_find ( t, scope, t.tokens [ at ].name );

		if ( found < 0 )
			return -1;

		const symbol& named = t.symbols [ found ];

		if ( named.kind == symbol_kind::TEMPLATE && t.templates [ named.entity ].is_concept ) {

			after = at + 1;

			return named.entity;

		}

		if ( named.kind != symbol_kind::NAMESPACE || !piece_mark ( t.tokens [ at + 1 ], "::" ) )
			return -1;

		scope = named.entity;
		at += 2;

	}

	return -1;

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

			if ( at < t.token_count && one.kind == token_kind::NAME && piece_mark ( t.tokens [ at ], "(" ) && stock::starts ( names_letters ( t.names, one.name ), "__" ) )
				at = read_close_of ( t, at ) + 1;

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

void code::concepts_define ( translation& t, const stock::list < template_parameter >& parameters ) {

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

bool code::concepts_any ( translation& t, int32_t end ) {

	bool holds = concepts_all ( t, end );

	while ( t.at < end && read_take_mark ( t, "||" ) ) {

		if ( holds )
			t.at = end;
		else
			holds = concepts_all ( t, end );

	}

	return holds && t.at == end;

}

bool code::concepts_all ( translation& t, int32_t end ) {

	bool holds = concepts_one ( t, constraints_atom_end ( t, end ) );

	while ( t.at < end && read_take_mark ( t, "&&" ) ) {

		int32_t stop = constraints_atom_end ( t, end );

		if ( holds )
			holds = concepts_one ( t, stop );
		else
			t.at = stop;

	}

	return holds;

}

bool code::concepts_one ( translation& t, int32_t end ) {

	int32_t start = t.at;
	int32_t failures = t.quiet_failures;
	bool holds = false;

	if ( read_mark ( t, "(" ) && read_close_of ( t, start ) + 1 == end && expressions_fold_dots ( t, start, end - 1 ) < 0 ) {

		if ( read_enter ( t ) ) {

			t.at++;
			holds = concepts_any ( t, end - 1 );

		}

		read_leave ( t );
		t.at = end;

		return holds;

	}

	int32_t outside = t.atom_end;

	t.atom_end = end;
	t.quiet++;

	operand value = constraints_chooses ( t, end ) ? expressions_assignment ( t ) : expressions_binary ( t, CONSTANTS_ATOM_LEVEL );

	if ( t.quiet_failures == failures && value.kind != operand_kind::CONSTANT && !expressions_is_bad ( value ) && types_kind ( t.types, types_unqualified ( t.types, value.type ) ) == type_kind::BOOL )
		constants_value ( t, start, true, value );

	t.quiet--;
	t.atom_end = outside;
	holds = t.quiet_failures == failures && value.kind == operand_kind::CONSTANT && value.number != 0 && t.at == end;
	t.quiet_failures = failures;
	t.at = end;

	return holds;

}

bool code::concepts_check ( translation& t, const token_span& needs, int32_t bindings, int32_t parameters_first ) {

	replay_state before;

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return false;

	}

	int32_t failures = t.quiet_failures;

	templates_save ( t, before );

	t.current = bindings;
	t.discard = true;
	t.pattern = false;
	t.in_angle = false;
	t.quiet++;

	if ( parameters_first >= 0 )
		t.current = declarations_parameter_scope ( t, parameters_first );

	t.quiet--;
	t.at = needs.first;

	bool holds = t.quiet_failures == failures && concepts_any ( t, needs.end );

	t.quiet_failures = failures;

	templates_restore ( t, before );
	read_leave ( t );

	return holds;

}

bool code::concepts_complete ( translation& t, const template_argument* arguments, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const template_argument one = arguments [ i ];

		if ( one.kind == argument_kind::PACK && !concepts_complete ( t, t.types.arguments.data ( ) + one.first, one.count ) )
			return false;

		const type_entry type = types_at ( t.types, types_unqualified ( t.types, types_referred ( t.types, one.type ) ) );

		if ( one.kind == argument_kind::TYPE && type.kind == type_kind::RECORD && !t.records [ type.entity ].complete )
			return false;

	}

	return true;

}

bool code::concepts_satisfied ( translation& t, int32_t concept_index, const template_argument* arguments, int32_t count ) {

	if ( !t.templates [ concept_index ].is_concept )
		return false;

	bool open = instances_open ( t, arguments, count );
	uint64_t key = open ? 0 : static_cast < uint64_t > ( types_template_id ( t.types, concept_index, arguments, count ) );
	int32_t known = open ? -1 : stock::lookup_find ( t.satisfied, key );

	if ( known >= 0 )
		return known > 0;

	int32_t bindings = templates_bind ( t, concept_index, arguments, count );
	bool holds = concepts_check ( t, { t.templates [ concept_index ].first, t.templates [ concept_index ].end }, bindings, -1 );

	if ( !open && ( holds || concepts_complete ( t, arguments, count ) ) )
		stock::lookup_set ( t.satisfied, key, holds ? 1 : 0 );

	return holds;

}

bool code::concepts_template_holds ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	const stock::list < template_parameter > parameters = t.templates [ template_index ].parameters;
	const token_span needs = t.templates [ template_index ].needs;
	const token_span after = t.templates [ template_index ].needs_after;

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

				replay_state before;
				stock::list < template_argument > extra;

				templates_save ( t, before );
				t.current = templates_bind ( t, template_index, arguments, count );
				t.at = parameters [ i ].constraint_first;

				bool fine = templates_argument_list ( t, extra );

				templates_restore ( t, before );

				if ( !fine )
					return false;

				for ( const template_argument& one : extra )
					checked.push ( one );

			}

			stock::list < template_argument > whole;

			if ( !templates_normalize ( t, parameters [ i ].constraint, checked, whole, place ) || !concepts_satisfied ( t, parameters [ i ].constraint, whole.data ( ), whole.count ( ) ) )
				return false;

		}

	}

	if ( needs.first >= 0 && !concepts_check ( t, needs, templates_bind ( t, template_index, arguments, count ), -1 ) )
		return false;

	return after.first < 0 || concepts_check ( t, after, templates_bind ( t, template_index, arguments, count ), t.templates [ template_index ].parameters_first );

}

bool code::concepts_same ( const translation& t, const token_span& a, const token_span& b ) {

	if ( a.end - a.first != b.end - b.first )
		return false;

	for ( int32_t i = 0; i < a.end - a.first; i++ ) {

		const piece& one = t.tokens [ a.first + i ];
		const piece& other = t.tokens [ b.first + i ];

		if ( one.kind != other.kind || one.size != other.size || !stock::bytes_equal ( one.letters, other.letters, one.size ) )
			return false;

	}

	return true;

}

bool code::concepts_function_holds ( translation& t, int32_t function_index ) {

	const token_span needs = t.functions [ function_index ].needs;

	return needs.first < 0 || concepts_check ( t, needs, t.functions [ function_index ].context, t.functions [ function_index ].parameters_first );

}

bool code::concepts_type_holds ( translation& t, int32_t type ) {

	int32_t concept_index = concepts_find ( t, t.at, t.at );

	if ( concept_index < 0 )
		return false;

	stock::list < template_argument > given;
	stock::list < template_argument > whole;

	given.emplace ( ).type = type;

	return ( !read_mark ( t, "<" ) || templates_argument_list ( t, given ) ) && templates_normalize ( t, concept_index, given, whole, t.at ) && concepts_satisfied ( t, concept_index, whole.data ( ), whole.count ( ) );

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

		bool throws = false;
		operand value = throws_parse ( t, throws );

		holds = !expressions_is_bad ( value ) && t.at == close;
		t.at = close + 1;

		if ( read_take ( t, KEYWORD_NOEXCEPT ) )
			holds = holds && !throws;

		if ( holds && read_take_mark ( t, "->" ) ) {

			holds = concepts_type_holds ( t, expressions_value_type ( t, value ) );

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

	t.at++;

	if ( read_mark ( t, "(" ) ) {

		declarator named;
		stock::list < int32_t > types;
		bool variadic = false;

		declarations_parameters ( t, named, types, variadic );

		t.current = declarations_show_parameters ( t, named );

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