#include "code/compile/front/declarations/templated/templated.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/abbreviated/abbreviated.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/outside/outside.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statics/statics.h"

void code::templated_declaration ( translation& t ) {

	t.at++;

	if ( !read_expect ( t, "<" ) ) {

		read_skip_statement ( t );

		return;

	}

	if ( read_take_mark ( t, ">" ) ) {

		if ( templated_class_ahead ( t ) )
			templated_specialized_class ( t );
		else
			templated_specialization ( t );

		return;

	}

	stock::list < template_parameter > parameters;

	if ( !templates_parameters ( t, parameters ) ) {

		read_skip_statement ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_CONCEPT ) ) {

		concepts_define ( t, parameters );

		return;

	}

	if ( outside_member ( t, parameters ) )
		return;

	token_span needs;

	if ( read_take ( t, KEYWORD_REQUIRES ) ) {

		needs.first = t.at;
		needs.end = concepts_skip_constraint ( t, t.at );
		t.at = needs.end;

	}

	if ( !read_is ( t, KEYWORD_USING ) && outside_specialization ( t, parameters, needs ) )
		return;

	if ( read_is ( t, KEYWORD_FRIEND ) && templated_class_ahead ( t, 1 ) )
		templated_friend ( t );
	else if ( templated_class_ahead ( t ) )
		templated_class ( t, parameters, needs );
	else if ( read_is ( t, KEYWORD_USING ) )
		templated_alias ( t, parameters, needs );
	else {

		abbreviated_ahead ( t, parameters );

		if ( guides_named ( t ) >= 0 )
			guides_add ( t, parameters, needs );
		else
			templated_function ( t, parameters, needs );

	}

}

void code::templated_friend ( translation& t ) {

	class_head head;

	t.at++;

	if ( templated_class_head ( t, head ) )
		permission_befriend ( t, scopes_record_of ( t, t.current ), head.scope == t.current ? scopes_enclosing_namespace ( t, t.current ) : head.scope, head.name, 0, true );

	read_skip_statement ( t );

}

bool code::templated_class_ahead ( const translation& t, int32_t ahead ) {

	return read_is ( t, KEYWORD_STRUCT, ahead ) || read_is ( t, KEYWORD_CLASS, ahead ) || read_is ( t, KEYWORD_UNION, ahead );

}

bool code::templated_class_head ( translation& t, class_head& out ) {

	out.is_class = read_is ( t, KEYWORD_CLASS );
	out.is_union = read_is ( t, KEYWORD_UNION );
	t.at++;
	out.marks_first = t.at;
	out.tags = read_skip_attributes ( t ).tags;
	out.scope = t.current;
	out.place = t.at;

	if ( read_take_mark ( t, "::" ) )
		out.scope = ENTITIES_GLOBAL_SCOPE;

	out.name = read_name ( t );

	while ( out.name >= 0 && read_take_mark ( t, "::" ) ) {

		int32_t found = scopes_find ( t, out.scope, out.name );

		out.scope = found < 0 ? -1 : qualify_scope_of_symbol ( t, found );

		if ( out.scope < 0 )
			return false;

		out.name = read_name ( t );

	}

	return out.name >= 0;

}

bool code::templated_through ( translation& t, class_head& out ) {

	while ( out.name >= 0 && read_mark ( t, "<" ) && read_mark ( t, "::", read_angle_close ( t, t.at ) + 1 - t.at ) ) {

		int32_t outer = templated_named_class ( t, out.scope, out.name );
		stock::list < template_argument > raw;
		stock::list < template_argument > whole;

		if ( outer < 0 || !templates_argument_list ( t, raw ) || !templates_normalize ( t, outer, raw, whole, out.place ) )
			return false;

		int32_t type = instances_class ( t, outer, whole.data ( ), whole.count ( ), out.place );

		if ( !types_is_record ( t.types, type ) )
			return false;

		out.scope = t.records [ types_at ( t.types, type ).entity ].members;
		out.within = declarations_inside ( t, out.scope );
		t.at++;
		out.name = read_name ( t );

		while ( out.name >= 0 && read_take_mark ( t, "::" ) ) {

			int32_t found = scopes_find_here ( t, out.scope, out.name );

			out.scope = found < 0 ? -1 : qualify_scope_of_symbol ( t, found );

			if ( out.scope < 0 )
				return false;

			out.within = declarations_inside ( t, out.scope );
			out.name = read_name ( t );

		}

	}

	return out.name >= 0;

}

int32_t code::templated_named_class ( translation& t, int32_t scope, int32_t name ) {

	int32_t found = scopes_find ( t, scope, name );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TEMPLATE || t.templates [ t.symbols [ found ].entity ].is_function )
		return -1;

	return t.symbols [ found ].entity;

}

void code::templated_specialized_class ( translation& t ) {

	class_head head;
	stock::list < template_argument > raw;
	int32_t first = t.at;
	int32_t primary = templated_class_head ( t, head ) ? templated_named_class ( t, head.scope, head.name ) : -1;
	int32_t outside = t.current;

	if ( primary < 0 || !read_mark ( t, "<" ) ) {

		read_problem ( t, head.place, "expected a class template and its arguments" );
		read_skip_statement ( t );

		return;

	}

	if ( read_mark ( t, "::", read_angle_close ( t, t.at ) + 1 - t.at ) ) {

		t.at = first;
		declarations_one ( t, false );

		return;

	}

	bool listed = templates_argument_list ( t, raw );

	t.current = head.scope;

	int32_t made = listed ? templates_specialize_record ( t, primary, raw, head.place ) : -1;

	if ( made >= 0 )
		templated_specialized_body ( t, head, made );
	else
		read_skip_statement ( t );

	t.current = outside;

}

void code::templated_specialized_body ( translation& t, const class_head& head, int32_t made ) {

	t.records [ made ].is_class = head.is_class;
	t.records [ made ].is_union = head.is_union;
	read_skip_attributes ( t );
	t.records [ made ].is_final = read_take ( t, KEYWORD_FINAL );

	if ( read_take_mark ( t, ";" ) )
		return;

	specifiers given;

	if ( declarations_record_whole ( t, given, made, head.marks_first ) == 0 )
		read_skip_statement ( t );

	read_expect ( t, ";" );

}

void code::templated_specialization ( translation& t ) {

	stock::list < template_parameter > none;
	bool replaces = t.replaces_member;

	if ( outside_specialization ( t, none, { } ) )
		return;

	t.replaces_member = true;
	declarations_one ( t, scopes_record_of ( t, t.current ) >= 0 );
	t.replaces_member = replaces;

}

void code::templated_partial ( translation& t, const class_head& head, const stock::list < template_parameter >& parameters ) {

	int32_t primary = templated_named_class ( t, t.current, head.name );

	if ( primary < 0 ) {

		read_problem ( t, head.place, "a partial specialization needs its primary template first" );
		read_skip_statement ( t );

		return;

	}

	int32_t index = t.templates.count ( );
	int32_t close = read_angle_close ( t, t.at );
	template_entry& made = t.templates.emplace ( );

	made.name = head.name;
	made.scope = t.current;
	made.is_class = head.is_class;
	made.is_union = head.is_union;
	made.parameters = parameters;
	made.primary = primary;
	made.pattern_first = t.at + 1;
	made.pattern_end = close;
	made.checks = outside_checks ( t, t.at + 1, close );
	made.needs = head.needs;
	made.place = head.place;
	made.marks_first = head.marks_first;
	made.within = head.within;
	made.record = scopes_record_of ( t, t.current );
	t.at = close + 1;
	read_skip_attributes ( t );
	made.is_final = read_take ( t, KEYWORD_FINAL );
	made.bases_first = templates_skip_bases ( t );
	made.has_body = read_mark ( t, "{" );
	made.first = t.at;

	if ( made.has_body )
		read_skip_balanced ( t );

	made.end = t.at;
	read_skip_attributes ( t );
	read_expect ( t, ";" );

	int32_t earlier = outside_partial ( t, primary, index );

	if ( earlier < 0 ) {

		t.templates [ primary ].partials.push ( index );

		return;

	}

	const template_entry whole = t.templates [ index ];

	if ( whole.has_body && t.templates [ earlier ].has_body )
		read_problem ( t, head.place, "this partial specialization is defined twice" );
	else if ( whole.has_body )
		t.templates [ earlier ] = whole;

}

void code::templated_class ( translation& t, stock::list < template_parameter >& parameters, const token_span& needs ) {

	class_head head;

	head.needs = needs;

	if ( !templated_class_head ( t, head ) || !templated_through ( t, head ) ) {

		read_skip_statement ( t );

		return;

	}

	int32_t outside = t.current;

	t.current = head.scope;

	if ( read_mark ( t, "<" ) )
		templated_partial ( t, head, parameters );
	else
		templated_primary ( t, head, parameters );

	t.current = outside;

}

void code::templated_primary ( translation& t, const class_head& head, stock::list < template_parameter >& parameters ) {

	int32_t existing = scopes_find_here ( t, t.current, head.name );
	int32_t primary = existing >= 0 && t.symbols [ existing ].kind == symbol_kind::TEMPLATE ? t.symbols [ existing ].entity : -1;

	if ( primary < 0 ) {

		primary = t.templates.count ( );

		template_entry& made = t.templates.emplace ( );

		made.name = head.name;
		made.scope = t.current;
		made.is_class = head.is_class;
		made.is_union = head.is_union;
		made.place = head.place;
		made.tags = head.tags;
		made.record = scopes_record_of ( t, t.current );

		int32_t declared = scopes_declare ( t, t.current, head.name, symbol_kind::TEMPLATE );

		t.symbols [ declared ].entity = primary;

	}

	read_skip_attributes ( t );

	bool is_final = read_take ( t, KEYWORD_FINAL );

	if ( t.templates [ primary ].has_body && read_mark ( t, ";" ) ) {

		stock::list < template_parameter > defined = t.templates [ primary ].parameters;
		int32_t later = t.templates.count ( );
		template_entry& made = t.templates.emplace ( );

		made.scope = t.current;
		made.parameters = parameters;
		templates_keep_defaults ( t, later, defined );
		t.templates [ primary ].parameters = defined;

	} else {

		const stock::list < template_parameter >& earlier = t.templates [ primary ].parameters;

		for ( int32_t i = 0; i < earlier.count ( ) && i < parameters.count ( ); i++ )
			t.templates [ primary ].renamed = t.templates [ primary ].renamed || earlier [ i ].name != parameters [ i ].name;

		templates_keep_defaults ( t, primary, parameters );
		t.templates [ primary ].needs = head.needs;
		t.templates [ primary ].parameters = parameters;

	}

	if ( read_take_mark ( t, ";" ) )
		return;

	int32_t bases_first = templates_skip_bases ( t );

	if ( !read_mark ( t, "{" ) ) {

		read_expect ( t, "{" );
		read_skip_statement ( t );

		return;

	}

	template_entry& made = t.templates [ primary ];

	bool replaces = head.within >= 0 && head.within == head.scope;

	if ( made.has_body && !replaces )
		read_problem ( t, head.place, "this class template is defined twice" );
	else if ( replaces )
		made.outsides.clear ( );

	made.first = t.at;
	made.is_class = head.is_class;
	made.is_final = is_final;
	made.bases_first = bases_first;
	made.marks_first = head.marks_first;
	made.within = replaces ? -1 : head.within;
	read_skip_balanced ( t );
	made.end = t.at;
	made.has_body = true;
	read_skip_attributes ( t );
	read_expect ( t, ";" );

}

void code::templated_alias ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs ) {

	t.at++;

	int32_t place = t.at;
	int32_t name = read_name ( t );

	read_skip_attributes ( t );

	if ( name < 0 || !read_expect ( t, "=" ) ) {

		read_skip_statement ( t );

		return;

	}

	int32_t index = t.templates.count ( );
	template_entry& made = t.templates.emplace ( );

	made.is_alias = true;
	made.name = name;
	made.scope = t.current;
	made.parameters = parameters;
	made.first = t.at;
	made.end = templates_statement_end ( t, t.at );
	made.needs = needs;
	made.place = place;
	made.has_body = true;
	made.record = scopes_record_of ( t, t.current );
	t.at = made.end;

	int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::TEMPLATE );

	t.symbols [ declared ].entity = index;
	read_expect ( t, ";" );

}

void code::templated_variable ( translation& t, int32_t index, const declarator& named, int32_t after ) {

	template_entry& made = t.templates [ index ];

	made.is_function = false;
	made.is_variable = true;
	made.name = named.name;
	made.end = templates_statement_end ( t, after );
	made.has_body = true;
	made.place = named.place;
	t.at = made.end;

	int32_t declared = scopes_declare ( t, t.current, named.name, symbol_kind::TEMPLATE );

	t.symbols [ declared ].entity = index;
	read_expect ( t, ";" );

}

void code::templated_function ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs ) {

	int32_t index = t.templates.count ( );
	template_entry& made = t.templates.emplace ( );
	replay_state before;
	specifiers given;
	declarator named;

	made.is_function = true;
	made.scope = t.current;
	made.parameters = parameters;
	made.needs = needs;
	made.first = t.at;
	made.place = t.at;
	made.record = scopes_record_of ( t, t.current );
	made.access = made.record >= 0 ? t.records [ made.record ].access : ENTITIES_PUBLIC;

	templates_save ( t, before );
	t.current = templates_bind_placeholders ( t, index, nullptr, nullptr );
	t.pattern = true;
	t.discard = true;
	t.at = before.at;

	bool fine = declarations_signature ( t, given, named ) && named.name >= 0;
	int32_t after = t.at;
	bool function = fine && types_kind ( t.types, named.type ) == type_kind::FUNCTION;

	templates_restore ( t, before );

	if ( fine && !function && named.scope < 0 ) {

		templated_variable ( t, index, named, after );

		return;

	}

	t.at = after;

	if ( !function ) {

		if ( fine )
			read_problem ( t, named.place, "this variable template was not declared in that scope" );

		read_skip_statement ( t );

		return;

	}

	read_take ( t, KEYWORD_TRY );

	bool body = read_mark ( t, "{" );

	if ( body )
		read_skip_body ( t );
	else
		read_skip_statement ( t );

	template_entry& entry = t.templates [ index ];

	entry.needs_after = named.needs;
	entry.parameters_first = named.parameters_first;
	entry.name = named.name;
	entry.end = t.at;
	entry.has_body = body;
	entry.place = named.place;
	entry.object_flags = named.object_flags;
	templated_declare ( t, index, given, named );

}

void code::templated_declare ( translation& t, int32_t index, const specifiers& given, const declarator& named ) {

	int32_t holder = t.templates [ index ].record;

	t.templates [ index ].is_static = given.is_static && holder >= 0;

	if ( named.special == FUNCTION_CONVERSION && named.scope < 0 )
		t.records [ holder ].conversion_templates.push ( index );

	if ( named.special == FUNCTION_CONSTRUCTOR && named.scope < 0 ) {

		t.records [ holder ].user_constructor = true;
		t.records [ holder ].provided_constructor = true;

	}

	if ( given.is_friend )
		permission_befriend ( t, scopes_record_of ( t, t.current ), named.scope >= 0 ? named.scope : scopes_enclosing_namespace ( t, t.current ), named.name, 0, false );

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

int32_t code::templated_matching ( translation& t, const declarator& named ) {

	int32_t scope = named.scope >= 0 ? named.scope : t.current;
	operand callee;
	stock::list < operand > arguments;

	if ( named.has_arguments ) {

		callee.explicit_first = types_store_arguments ( t.types, named.arguments.data ( ), named.arguments.count ( ) );
		callee.explicit_count = named.arguments.count ( );

	}

	calls_parameters ( t, named.type, arguments );

	for ( int32_t walk = scopes_head ( t, scope, named.name ); walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol one = t.symbols [ walk ];

		if ( one.kind != symbol_kind::TEMPLATE || one.scope != scope || !t.templates [ one.entity ].is_function )
			continue;

		int32_t made = overloads_from_template ( t, one.entity, callee, arguments.data ( ), arguments.count ( ), named.place );

		if ( made < 0 )
			made = deduction_by_type ( t, one.entity, named.arguments.data ( ), callee.explicit_count, arguments.data ( ), arguments.count ( ), named.type, named.place );

		if ( made >= 0 && t.functions [ made ].type == named.type && ( t.functions [ made ].flags & FUNCTION_OBJECT ) == named.object_flags )
			return made;

	}

	return -1;

}

void code::templated_instantiate_class ( translation& t, int32_t record_index ) {

	int32_t functions = t.functions.count ( );
	int32_t variables = t.variables.count ( );

	for ( int32_t i = 0; i < functions; i++ )
		if ( t.functions [ i ].record == record_index && t.functions [ i ].body_first >= 0 && ( t.functions [ i ].flags & FUNCTION_DELETED ) == 0 )
			t.module.symbols [ calls_symbol ( t, i ) ].kept = true;

	for ( int32_t i = 0; i < variables; i++ )
		if ( t.variables [ i ].scope == t.records [ record_index ].members )
			templated_keep_variable ( t, i );

	for ( int32_t i = 0; i < t.records.count ( ); i++ ) {

		if ( t.records [ i ].scope != t.records [ record_index ].members || t.records [ i ].template_index >= 0 || t.records [ i ].is_lambda )
			continue;

		instances_finish ( t, t.records [ i ].type );
		templated_instantiate_class ( t, i );

	}

}

void code::templated_keep_variable ( translation& t, int32_t variable_index ) {

	int32_t symbol = t.variables [ variable_index ].symbol;

	if ( symbol >= 0 )
		t.module.symbols [ symbol ].kept = true;

	statics_start ( t, variable_index );

}

void code::templated_instantiate_variable ( translation& t, const declarator& named ) {

	int32_t found = named.scope >= 0 ? scopes_find_here ( t, named.scope, named.name ) : -1;

	if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::VARIABLE )
		templated_keep_variable ( t, t.symbols [ found ].entity );

}

void code::templated_instantiation ( translation& t ) {

	bool declares = read_take ( t, KEYWORD_EXTERN );

	t.at++;

	if ( templated_class_ahead ( t ) ) {

		t.at++;
		read_skip_attributes ( t );

		int32_t place = t.at;
		resolved named;

		if ( !qualify_parse ( t, named, false ) || named.kind != symbol_kind::TYPE || !types_is_record ( t.types, named.type ) ) {

			read_problem ( t, place, "expected a class template and its arguments" );
			read_skip_statement ( t );

			return;

		}

		if ( !declares && scopes_complete ( t, named.type, place ) )
			templated_instantiate_class ( t, types_at ( t.types, named.type ).entity );

		read_expect ( t, ";" );

		return;

	}

	specifiers given;
	declarator named;

	if ( !declarations_signature ( t, given, named ) || named.name < 0 ) {

		read_skip_statement ( t );

		return;

	}

	if ( types_kind ( t.types, named.type ) != type_kind::FUNCTION ) {

		if ( !declares )
			templated_instantiate_variable ( t, named );

		read_skip_statement ( t );

		return;

	}

	int32_t made = named.scope >= 0 && !named.has_arguments ? declarations_find_function ( t, named.scope, named.name, named.type, named.object_flags, named.needs ) : -1;

	if ( made < 0 )
		made = templated_matching ( t, named );

	if ( made < 0 )
		read_problem ( t, named.place, "no function template makes this function" );
	else if ( !declares )
		t.module.symbols [ calls_symbol ( t, made ) ].kept = true;

	read_expect ( t, ";" );

}