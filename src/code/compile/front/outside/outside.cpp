#include "code/compile/front/outside/outside.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"

int32_t code::outside_name ( const translation& t, int32_t from ) {

	int32_t name = -1;

	for ( int32_t at = from; at < t.token_count; at++ ) {

		const piece& one = t.tokens [ at ];
		bool joined = name >= 0 && piece_mark ( t.tokens [ at - 1 ], "::" );

		if ( one.kind == token_kind::NAME && one.name == KEYWORD_OPERATOR )
			return joined ? name : at;

		if ( one.kind == token_kind::NAME && one.name < KEYWORD_FINAL ) {

			if ( !joined )
				name = -1;

			if ( piece_mark ( t.tokens [ at + 1 ], "(" ) && !piece_mark ( t.tokens [ at + 2 ], "*" ) )
				at = read_close_of ( t, at + 1 );

			continue;

		}

		if ( one.kind == token_kind::NAME || piece_mark ( one, "::" ) ) {

			bool follows = one.kind != token_kind::NAME && at > from && ( t.tokens [ at - 1 ].kind == token_kind::NAME || piece_mark ( t.tokens [ at - 1 ], ">" ) || piece_mark ( t.tokens [ at - 1 ], ">>" ) );

			if ( !joined && !follows )
				name = at;

			if ( one.kind == token_kind::NAME && piece_mark ( t.tokens [ at + 1 ], "<" ) )
				at = read_angle_close ( t, at + 1 );

			continue;

		}

		if ( piece_mark ( one, "~" ) && joined )
			return name;

		if ( piece_mark ( one, "(" ) && ( piece_mark ( t.tokens [ at + 1 ], "*" ) || piece_mark ( t.tokens [ at + 1 ], "&" ) || piece_mark ( t.tokens [ at + 1 ], "&&" ) ) )
			continue;

		if ( piece_mark ( one, "[" ) && piece_mark ( t.tokens [ at + 1 ], "[" ) ) {

			at = read_close_of ( t, at );

			continue;

		}

		if ( !piece_mark ( one, "*" ) && !piece_mark ( one, "&" ) && !piece_mark ( one, "&&" ) )
			return name;

		name = -1;

	}

	return -1;

}

int32_t code::outside_skip_heads ( translation& t, int32_t from ) {

	int32_t at = from;

	while ( t.tokens [ at ].kind == token_kind::NAME && ( t.tokens [ at ].name == KEYWORD_TEMPLATE || t.tokens [ at ].name == KEYWORD_REQUIRES ) ) {

		if ( t.tokens [ at ].name == KEYWORD_REQUIRES )
			at = concepts_skip_constraint ( t, at + 1 );
		else
			at = read_angle_close ( t, at + 1 ) + 1;

	}

	return at;

}

int32_t code::outside_class ( translation& t, int32_t symbol, int32_t open ) {

	const code::symbol named = t.symbols [ symbol ];
	int32_t back = t.at;
	int32_t type = 0;
	int32_t index = -1;
	stock::list < template_argument > arguments;

	if ( named.kind == symbol_kind::TEMPLATE )
		index = named.entity;
	else if ( named.kind == symbol_kind::TYPE && types_is_record ( t.types, named.type ) )
		index = t.records [ types_at ( t.types, named.type ).entity ].template_index;

	if ( index < 0 || t.templates [ index ].is_function || t.templates [ index ].is_variable || t.templates [ index ].is_concept )
		return 0;

	t.at = open;

	if ( templates_arguments ( t, index, arguments ) )
		type = t.templates [ index ].is_alias ? instances_alias ( t, index, arguments.data ( ), arguments.count ( ), open ) : instances_class ( t, index, arguments.data ( ), arguments.count ( ), open );

	t.at = back;

	return type;

}

bool code::outside_mentions ( const translation& t, const stock::list < template_parameter >& parameters, int32_t from, int32_t end ) {

	for ( int32_t at = from; at < end; at++ )
		for ( const template_parameter& one : parameters )
			if ( one.name >= 0 && t.tokens [ at ].kind == token_kind::NAME && t.tokens [ at ].name == one.name )
				return true;

	return false;

}

code::outside_owner code::outside_find ( translation& t, const stock::list < template_parameter >& parameters, int32_t from ) {

	outside_owner none;
	int32_t scope = -1;
	int32_t at = from;

	if ( at < 0 )
		return none;

	if ( piece_mark ( t.tokens [ at ], "::" ) ) {

		scope = ENTITIES_GLOBAL_SCOPE;
		at++;

	}

	while ( t.tokens [ at ].kind == token_kind::NAME ) {

		int32_t name = t.tokens [ at ].name;
		int32_t found = scope < 0 ? scopes_find_holder ( t, t.current, name ) : scopes_find_here ( t, scope, name );
		int32_t open = at + 1;
		bool angled = piece_mark ( t.tokens [ open ], "<" );
		int32_t after = angled ? read_angle_close ( t, open ) + 1 : open;

		if ( found < 0 || !piece_mark ( t.tokens [ after ], "::" ) )
			return none;

		if ( angled && t.symbols [ found ].kind == symbol_kind::TEMPLATE && outside_mentions ( t, parameters, open + 1, after - 1 ) ) {

			outside_owner owner;
			owner.template_index = t.symbols [ found ].entity;
			owner.pattern_first = open + 1;
			owner.pattern_end = after - 1;

			if ( piece_mark ( t.tokens [ after + 2 ], "::" ) )
				owner.nested = t.tokens [ after + 1 ].name;

			return owner;

		}

		scope = angled ? qualify_scope_of_type ( t, outside_class ( t, found, open ) ) : qualify_scope_of_symbol ( t, found );

		if ( scope < 0 )
			return none;

		at = after + 1;

	}

	return none;

}

bool code::outside_checks ( const translation& t, int32_t from, int32_t end ) {

	for ( int32_t at = from; at < end; at++ ) {

		if ( piece_mark ( t.tokens [ at ], "::" ) || piece_mark ( t.tokens [ at ], "(" ) )
			return true;

		int32_t found = t.tokens [ at ].kind == token_kind::NAME ? scopes_find ( t, t.current, t.tokens [ at ].name ) : -1;

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TEMPLATE && ( t.templates [ t.symbols [ found ].entity ].is_alias || t.templates [ t.symbols [ found ].entity ].is_variable || t.templates [ t.symbols [ found ].entity ].is_concept ) )
			return true;

	}

	return false;

}

void code::outside_skip ( translation& t ) {

	while ( !read_end ( t ) && !read_take_mark ( t, ";" ) ) {

		if ( read_mark ( t, "{" ) ) {

			read_skip_body ( t );
			read_take_mark ( t, ";" );

			return;

		}

		if ( read_take ( t, KEYWORD_OPERATOR ) ) {

			t.at++;

		} else if ( read_mark ( t, "=" ) ) {

			t.at = templates_statement_end ( t, t.at );

		} else if ( read_mark ( t, ":" ) && ( piece_mark ( t.tokens [ t.at - 1 ], ")" ) || t.tokens [ t.at - 1 ].name == KEYWORD_TRY ) ) {

			t.at++;
			declarations_skip_initializers ( t );

		} else if ( read_mark ( t, "(" ) || read_mark ( t, "[" ) ) {

			read_skip_balanced ( t );

		} else if ( read_is ( t, KEYWORD_REQUIRES ) ) {

			t.at = concepts_skip_constraint ( t, t.at + 1 );

		} else {

			t.at++;

		}

	}

}

bool code::outside_member ( translation& t, const stock::list < template_parameter >& parameters ) {

	token_span needs;

	if ( read_is ( t, KEYWORD_REQUIRES ) )
		needs = { t.at + 1, concepts_skip_constraint ( t, t.at + 1 ) };

	int32_t begins = t.at;
	int32_t first = needs.first < 0 ? begins : needs.end;
	int32_t at = outside_skip_heads ( t, first );

	if ( t.tokens [ at ].kind == token_kind::NAME && ( t.tokens [ at ].name == KEYWORD_STRUCT || t.tokens [ at ].name == KEYWORD_CLASS || t.tokens [ at ].name == KEYWORD_UNION ) ) {

		t.at = at + 1;
		read_skip_attributes ( t );
		at = t.at;
		t.at = begins;

	}

	outside_owner owner = outside_find ( t, parameters, outside_name ( t, at ) );

	if ( owner.template_index < 0 )
		return false;

	int32_t index = t.templates.count ( );
	template_entry& made = t.templates.emplace ( );
	made.name = t.templates [ owner.template_index ].name;
	made.scope = t.current;
	made.parameters = parameters;
	made.primary = owner.template_index;
	made.pattern_first = owner.pattern_first;
	made.pattern_end = owner.pattern_end;
	made.nested = owner.nested;
	made.first = first;
	made.place = at;
	made.needs = needs;
	t.at = first;
	outside_skip ( t );
	t.templates [ index ].end = t.at;

	int32_t partial = outside_partial ( t, owner.template_index, index );
	int32_t target = partial >= 0 ? partial : owner.template_index;

	t.templates [ target ].outsides.push ( index );

	for ( int32_t i = 0; i < t.templates [ target ].records.count ( ); i++ )
		if ( !outside_waits ( t, index, t.templates [ target ].records [ i ] ) )
			outside_apply ( t, index, t.templates [ target ].records [ i ] );

	return true;

}

int32_t code::outside_partial ( translation& t, int32_t primary, int32_t index ) {

	stock::list < template_argument > pattern;

	if ( !deduction_pattern ( t, index, pattern ) )
		return -1;

	for ( int32_t partial : t.templates [ primary ].partials ) {

		stock::list < template_argument > other;

		if ( deduction_pattern ( t, partial, other ) && types_same_arguments ( t.types, pattern.data ( ), pattern.count ( ), other.data ( ), other.count ( ) ) && templates_same_constraints ( t, partial, index ) )
			return partial;

	}

	return -1;

}

bool code::outside_waits ( const translation& t, int32_t outside_index, int32_t record_index ) {

	int32_t name = t.templates [ outside_index ].nested;
	int32_t found = name >= 0 ? scopes_find_here ( t, t.records [ record_index ].members, name ) : -1;

	return found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_is_record ( t.types, t.symbols [ found ].type ) && t.records [ types_at ( t.types, t.symbols [ found ].type ).entity ].pending;

}

void code::outside_nested ( translation& t, int32_t record_index ) {

	int32_t holder = scopes_record_of ( t, t.records [ record_index ].scope );
	int32_t source = holder >= 0 ? t.records [ holder ].source : -1;

	for ( int32_t i = 0; source >= 0 && i < t.templates [ source ].outsides.count ( ); i++ )
		if ( t.templates [ t.templates [ source ].outsides [ i ] ].nested == t.records [ record_index ].name )
			outside_apply ( t, t.templates [ source ].outsides [ i ], holder );

}

void code::outside_apply ( translation& t, int32_t outside_index, int32_t record_index ) {

	replay_state before;
	stock::list < template_argument > pattern;
	stock::list < template_argument > arguments;
	stock::list < template_argument > bound;
	stock::list < uint8_t > known;
	int32_t wanted = t.templates [ outside_index ].parameters.count ( );
	bound.resize ( wanted );
	known.fill ( wanted, 0 );
	arguments.add ( t.types.arguments.data ( ) + t.records [ record_index ].arguments_first, t.records [ record_index ].arguments_count );

	if ( !deduction_pattern ( t, outside_index, pattern ) || !deduction_arguments ( t, pattern.data ( ), pattern.count ( ), arguments.data ( ), arguments.count ( ), bound, known ) || !deduction_settle ( t, outside_index, bound ) )
		return;

	int32_t emit = t.emit;
	int32_t instantiating = t.instantiating;
	templates_save ( t, before );
	t.current = templates_bind ( t, outside_index, bound.data ( ), wanted );
	t.at = t.templates [ outside_index ].first;
	t.pattern = false;
	t.discard = false;
	t.emit = -1;
	t.instantiating = -1;
	declarations_one ( t, false );
	t.emit = emit;
	t.instantiating = instantiating;
	templates_restore ( t, before );

}

bool code::outside_specialization ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs ) {

	int32_t name_at = outside_name ( t, t.at );
	int32_t name = name_at >= 0 && t.tokens [ name_at ].kind == token_kind::NAME ? t.tokens [ name_at ].name : -1;
	int32_t found = name >= 0 ? scopes_find ( t, t.current, name ) : -1;

	while ( found >= 0 && t.symbols [ found ].kind == symbol_kind::NAMESPACE && piece_mark ( t.tokens [ name_at + 1 ], "::" ) ) {

		name_at += 2;
		name = t.tokens [ name_at ].name;
		found = scopes_find_here ( t, t.symbols [ found ].entity, name );

	}

	if ( found < 0 || !piece_mark ( t.tokens [ name_at + 1 ], "<" ) || t.symbols [ found ].kind != symbol_kind::TEMPLATE || !t.templates [ t.symbols [ found ].entity ].is_variable )
		return false;

	int32_t primary = t.symbols [ found ].entity;
	int32_t index = t.templates.count ( );
	int32_t close = read_angle_close ( t, name_at + 1 );
	template_entry& made = t.templates.emplace ( );
	made.is_variable = true;
	made.name = name;
	made.scope = t.current;
	made.parameters = parameters;
	made.primary = primary;
	made.pattern_first = name_at + 2;
	made.pattern_end = close;
	made.first = t.at;
	made.place = name_at;
	made.has_body = true;
	made.checks = outside_checks ( t, name_at + 2, close );
	made.needs = needs;
	t.at = templates_statement_end ( t, close );
	t.templates [ index ].end = t.at;
	t.templates [ primary ].partials.push ( index );
	read_expect ( t, ";" );

	return true;

}