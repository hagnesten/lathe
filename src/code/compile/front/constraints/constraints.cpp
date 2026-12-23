#include "code/compile/front/constraints/constraints.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

void code::constraints_nothing ( constraint_form& out ) {

	out.any.clear ( );
	out.all.clear ( );
	out.any.emplace ( );

}

void code::constraints_product ( stock::list < stock::list < uint64_t > >& into, const stock::list < stock::list < uint64_t > >& other ) {

	stock::list < stock::list < uint64_t > > made;

	if ( into.count ( ) * other.count ( ) > CONSTRAINTS_MOST_CLAUSES ) {

		into.clear ( );
		into.emplace ( );

		return;

	}

	for ( const stock::list < uint64_t >& left : into ) {

		for ( const stock::list < uint64_t >& right : other ) {

			stock::list < uint64_t >& clause = made.emplace ( );

			clause.add ( left.data ( ), left.count ( ) );
			clause.add ( right.data ( ), right.count ( ) );

		}

	}

	into = stock::move ( made );

}

void code::constraints_join ( constraint_form& into, const constraint_form& other, bool both ) {

	constraints_product ( both ? into.any : into.all, both ? other.any : other.all );

	for ( const stock::list < uint64_t >& clause : both ? other.all : other.any )
		( both ? into.all : into.any ).push ( clause );

}

bool code::constraints_names_template ( const translation& t, int32_t at ) {

	int32_t first = at;

	while ( piece_mark ( t.tokens [ first - 1 ], "::" ) && t.tokens [ first - 2 ].kind == token_kind::NAME )
		first -= 2;

	if ( t.tokens [ first - 1 ].kind == token_kind::NAME && t.tokens [ first - 1 ].name == KEYWORD_TEMPLATE )
		return true;

	bool qualified = piece_mark ( t.tokens [ first - 1 ], "::" );

	if ( qualified && piece_mark ( t.tokens [ first - 2 ], ">" ) )
		return true;

	int32_t found = qualified ? scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, t.tokens [ first ].name ) : scopes_find ( t, t.current, t.tokens [ first ].name );

	for ( int32_t step = first; step < at && found >= 0; step += 2 ) {

		const symbol& holder = t.symbols [ found ];
		int32_t scope = holder.kind == symbol_kind::NAMESPACE ? holder.entity : holder.kind == symbol_kind::TYPE && types_is_record ( t.types, holder.type ) ? t.records [ types_at ( t.types, holder.type ).entity ].members : -1;

		found = scopes_find_here ( t, scope, t.tokens [ step + 2 ].name );

	}

	return found >= 0 && t.symbols [ found ].kind == symbol_kind::TEMPLATE;

}

int32_t code::constraints_after ( const translation& t, int32_t at ) {

	const piece& one = t.tokens [ at ];

	if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) )
		return read_close_of ( t, at ) + 1;

	if ( one.kind == token_kind::NAME && piece_mark ( t.tokens [ at + 1 ], "<" ) && constraints_names_template ( t, at ) )
		return read_angle_close ( t, at + 1 ) + 1;

	return at + 1;

}

bool code::constraints_chooses ( const translation& t, int32_t end ) {

	for ( int32_t at = t.at; at < end; at = constraints_after ( t, at ) )
		if ( piece_mark ( t.tokens [ at ], "?" ) )
			return true;

	return false;

}

int32_t code::constraints_atom_end ( const translation& t, int32_t end ) {

	int32_t at = t.at;

	if ( constraints_chooses ( t, end ) )
		return end;

	while ( at < end && !piece_mark ( t.tokens [ at ], "&&" ) && !piece_mark ( t.tokens [ at ], "||" ) )
		at = constraints_after ( t, at );

	return at < end ? at : end;

}

void code::constraints_read ( translation& t, int32_t end, constraint_form& out ) {

	constraints_read_both ( t, end, out );

	while ( t.at < end && read_take_mark ( t, "||" ) ) {

		constraint_form next;

		constraints_read_both ( t, end, next );
		constraints_join ( out, next, false );

	}

}

void code::constraints_read_both ( translation& t, int32_t end, constraint_form& out ) {

	constraints_read_one ( t, end, out );

	while ( t.at < end && read_take_mark ( t, "&&" ) ) {

		constraint_form next;

		constraints_read_one ( t, end, next );
		constraints_join ( out, next, true );

	}

}

void code::constraints_read_one ( translation& t, int32_t end, constraint_form& out ) {

	int32_t start = t.at;
	int32_t stop = constraints_atom_end ( t, end );

	if ( read_mark ( t, "(" ) && read_close_of ( t, start ) + 1 == stop && expressions_fold_dots ( t, start, stop - 1 ) < 0 && read_enter ( t ) ) {

		t.at++;
		constraints_read ( t, stop - 1, out );
		read_leave ( t );
		t.at = stop;

		return;

	}

	int32_t after = start;
	int32_t concept_index = concepts_find ( t, start, after );
	stock::list < template_argument > arguments;

	t.at = after;

	if ( concept_index >= 0 && templates_arguments ( t, concept_index, arguments ) && t.at == stop ) {

		constraints_read_concept ( t, concept_index, arguments, out );
		t.at = stop;

		return;

	}

	uint64_t atom = static_cast < uint64_t > ( templates_expression_key ( t, start, stop ) ) ^ ( static_cast < uint64_t > ( start ) * 0x9E3779B97F4A7C15ull );

	t.at = stop;
	out.any.clear ( );
	out.all.clear ( );
	out.any.emplace ( ).push ( atom );
	out.all.emplace ( ).push ( atom );

}

void code::constraints_read_concept ( translation& t, int32_t concept_index, const stock::list < template_argument >& arguments, constraint_form& out ) {

	int32_t saved = t.current;

	constraints_nothing ( out );

	if ( read_enter ( t ) ) {

		t.current = templates_bind ( t, concept_index, arguments.data ( ), arguments.count ( ) );
		t.at = t.templates [ concept_index ].first;
		constraints_read ( t, t.templates [ concept_index ].end, out );
		t.current = saved;

	}

	read_leave ( t );

}

void code::constraints_read_parameter ( translation& t, const template_parameter& parameter, int32_t index, constraint_form& out ) {

	stock::list < template_argument > given;
	stock::list < template_argument > arguments;
	constraint_form made;

	given.emplace ( ).type = types_param ( t.types, index, parameter.pack );
	t.at = parameter.constraint_first;

	if ( parameter.constraint_first >= 0 && !templates_argument_list ( t, given ) )
		return;

	if ( !templates_normalize ( t, parameter.constraint, given, arguments, parameter.constraint_first ) )
		return;

	constraints_read_concept ( t, parameter.constraint, arguments, made );
	constraints_join ( out, made, true );

}

void code::constraints_of_template ( translation& t, int32_t template_index, constraint_form& out ) {

	const stock::list < template_parameter > parameters = t.templates [ template_index ].parameters;
	const token_span needs [ 2 ] = { t.templates [ template_index ].needs, t.templates [ template_index ].needs_after };
	int32_t failures = t.quiet_failures;
	replay_state before;

	constraints_nothing ( out );
	templates_save ( t, before );
	t.current = templates_bind_placeholders ( t, template_index, nullptr, nullptr );
	t.pattern = true;
	t.discard = true;
	t.quiet++;

	for ( int32_t i = 0; i < parameters.count ( ); i++ )
		if ( parameters [ i ].constraint >= 0 )
			constraints_read_parameter ( t, parameters [ i ], i, out );

	for ( const token_span& one : needs ) {

		if ( one.first < 0 )
			continue;

		constraint_form made;

		t.at = one.first;
		constraints_read ( t, one.end, made );
		constraints_join ( out, made, true );

	}

	t.quiet--;
	t.quiet_failures = failures;
	templates_restore ( t, before );

}

void code::constraints_of_function ( translation& t, int32_t function_index, constraint_form& out ) {

	const token_span needs = t.functions [ function_index ].needs;
	int32_t failures = t.quiet_failures;
	replay_state before;

	constraints_nothing ( out );

	if ( needs.first < 0 )
		return;

	templates_save ( t, before );
	t.current = t.functions [ function_index ].context;
	t.at = needs.first;
	t.discard = true;
	t.quiet++;
	constraints_read ( t, needs.end, out );
	t.quiet--;
	t.quiet_failures = failures;
	templates_restore ( t, before );

}

bool code::constraints_implies ( const constraint_form& left, const constraint_form& right ) {

	for ( const stock::list < uint64_t >& given : left.any ) {

		for ( const stock::list < uint64_t >& asked : right.all ) {

			bool shared = false;

			for ( uint64_t atom : asked )
				shared = shared || given.has ( atom );

			if ( !shared )
				return false;

		}

	}

	return true;

}

int32_t code::constraints_order ( const constraint_form& left, const constraint_form& right ) {

	bool left_implies = constraints_implies ( left, right );

	return left_implies == constraints_implies ( right, left ) ? 0 : left_implies ? 1 : -1;

}

int32_t code::constraints_order_templates ( translation& t, int32_t a, int32_t b ) {

	constraint_form left;
	constraint_form right;

	constraints_of_template ( t, a, left );
	constraints_of_template ( t, b, right );

	return constraints_order ( left, right );

}

int32_t code::constraints_order_functions ( translation& t, int32_t a, int32_t b ) {

	constraint_form left;
	constraint_form right;

	constraints_of_function ( t, a, left );
	constraints_of_function ( t, b, right );

	return constraints_order ( left, right );

}