#include "code/compile/front/expressions/lambdas/lambdas.h"
#include "code/compile/front/abbreviated/abbreviated.h"
#include "code/compile/front/captures/captures.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

void code::lambdas_captures ( translation& t, int32_t record_index, int32_t close, int32_t& capture_default ) {

	while ( t.at < close ) {

		bool alone = read_mark ( t, ",", 1 ) || t.at + 1 == close;

		if ( alone && ( read_mark ( t, "&" ) || read_mark ( t, "=" ) ) ) {

			capture_default = read_mark ( t, "&" ) ? 1 : 2;
			t.at++;

		} else if ( read_is ( t, KEYWORD_THIS ) || ( read_mark ( t, "*" ) && read_is ( t, KEYWORD_THIS, 1 ) ) ) {

			bool copies = read_take_mark ( t, "*" );

			if ( !captures_object ( t, record_index, t.emit, copies, t.at ) )
				read_problem ( t, t.at, "this can only be captured inside a member function" );

			t.at++;

		} else {

			bool reference = read_take_mark ( t, "&" );
			bool pack = read_take_mark ( t, "..." );
			int32_t place = t.at;
			int32_t name = read_name ( t );

			if ( name < 0 )
				break;

			if ( read_mark ( t, "=" ) || read_mark ( t, "(" ) || read_mark ( t, "{" ) )
				lambdas_started_capture ( t, record_index, name, reference, pack, place );
			else
				lambdas_named_capture ( t, record_index, name, reference, place );

		}

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	t.at = close + 1;

}

void code::lambdas_named_capture ( translation& t, int32_t record_index, int32_t name, bool reference, int32_t place ) {

	int32_t found = scopes_find ( t, t.current, name );
	symbol_kind kind = found < 0 ? symbol_kind::NONE : t.symbols [ found ].kind;

	if ( kind == symbol_kind::PARAMETER_PACK && read_take_mark ( t, "..." ) ) {

		const symbol pack = t.symbols [ found ];

		for ( int32_t i = 0; i < pack.count; i++ )
			captures_variable ( t, record_index, t.emit, t.pack_variables [ pack.first + i ], reference, place );

	} else if ( kind == symbol_kind::VARIABLE && t.variables [ t.symbols [ found ].entity ].storage != storage_kind::GLOBAL ) {

		captures_variable ( t, record_index, t.emit, t.symbols [ found ].entity, reference, place );

	} else {

		read_problem ( t, place, "a lambda captures only local variables" );

	}

}

void code::lambdas_started_capture ( translation& t, int32_t record_index, int32_t name, bool reference, bool pack, int32_t place ) {

	capture given;
	int32_t end = read_element_end ( t, t.at, false );

	given.name = name;
	given.starts_at = t.at;
	given.reference = reference;
	given.place = place;

	if ( !pack ) {

		lambdas_started_field ( t, record_index, given );
		t.at = end;

		return;

	}

	pack_expansion packs;

	if ( !templates_expansion ( t, t.at, end, end, packs ) )
		read_problem ( t, place, "... must come before a value that names a parameter pack" );

	given.element = 0;
	given.length = packs.length;

	if ( packs.length == 0 )
		t.records [ record_index ].captures.push ( given );

	for ( int32_t i = 0; i < packs.length; i++ ) {

		given.element = i;
		templates_element_begin ( t, packs, i );

		bool fine = lambdas_started_field ( t, record_index, given );

		templates_element_end ( t, packs );

		if ( !fine )
			break;

	}

	t.at = end;

}

bool code::lambdas_started_field ( translation& t, int32_t record_index, capture& given ) {

	int32_t wanted = types_auto ( t.types );

	t.at = given.starts_at;

	int32_t type = declarations_deduce ( t, given.reference ? types_reference ( t.types, wanted ) : wanted, false );

	if ( closures_has_auto ( t, type ) ) {

		read_problem ( t, given.place, "this capture needs one value to take its type from" );

		return false;

	}

	given.field = captures_field ( t, record_index, given.name, given.reference ? types_pointer ( t.types, types_referred ( t.types, type ) ) : type, given.place );
	t.records [ record_index ].captures.push ( given );

	return true;

}

bool code::lambdas_signature ( translation& t, specifiers& given, declarator& named ) {

	given.is_inline = true;
	given.is_constexpr = true;
	named.place = t.at;
	named.type = types_auto ( t.types );
	named.closure = true;
	declarations_suffixes ( t, named.type, named, 0 );
	named.name = names_intern ( t.names, "operator()" );
	given.is_static = named.is_static;

	if ( !named.changes && !named.is_static && ( named.object_flags & FUNCTION_SELF ) == 0 )
		named.object_flags |= FUNCTION_CONST;

	return types_kind ( t.types, named.type ) == type_kind::FUNCTION;

}

void code::lambdas_check ( translation& t, int32_t record_index, int32_t capture_default, const declarator& named ) {

	const stock::list < capture > captures = t.records [ record_index ].captures;
	int32_t place = t.records [ record_index ].place;
	int32_t scope = t.records [ record_index ].scope;

	while ( t.scopes [ scope ].kind == scope_kind::BINDINGS )
		scope = t.scopes [ scope ].parent;

	if ( capture_default != 0 && t.scopes [ scope ].kind == scope_kind::NAMESPACE )
		read_problem ( t, place, "a lambda outside functions has no locals to capture; write [ ]" );

	if ( named.is_static && ( capture_default != 0 || !captures.empty ( ) ) )
		read_problem ( t, place, "a static lambda cannot capture" );

	for ( int32_t i = 0; i < captures.count ( ); i++ ) {

		const capture& one = captures [ i ];
		const char* name = one.object ? "this" : names_letters ( t.names, one.name );
		bool twice = false;
		stock::writer message;

		for ( int32_t k = 0; k < i; k++ )
			twice = twice || ( captures [ k ].name == one.name && captures [ k ].place != one.place );

		message.add ( name );

		if ( twice )
			message.add ( " is captured twice" );
		else if ( !one.object && named.parameter_names.has ( one.name ) )
			message.add ( " is both captured and a parameter" );
		else if ( one.variable >= 0 && capture_default == ( one.reference ? 1 : 2 ) )
			message.add ( " is captured already by " ).add ( one.reference ? "[ & ]" : "[ = ]" );
		else
			continue;

		read_problem ( t, one.place, message );

	}

}

void code::lambdas_template ( translation& t, int32_t record_index, const stock::list < template_parameter >& parameters, const token_span& needs, int32_t capture_default ) {

	int32_t index = t.templates.count ( );
	template_entry& made = t.templates.emplace ( );
	replay_state before;
	specifiers given;
	declarator named;

	made.is_function = true;
	made.is_lambda = true;
	made.scope = t.records [ record_index ].members;
	made.record = record_index;
	made.parameters = parameters;
	made.needs = needs;
	made.first = t.at;
	made.place = t.records [ record_index ].place;

	templates_save ( t, before );
	t.current = templates_bind_placeholders ( t, index, nullptr, nullptr );
	t.at = before.at;
	t.packs = before.packs;
	t.pattern = true;
	t.discard = true;

	bool fine = lambdas_signature ( t, given, named );
	int32_t body = t.at;

	templates_restore ( t, before );
	t.at = body;

	if ( !fine || !read_mark ( t, "{" ) ) {

		read_expect ( t, "{" );

		return;

	}

	read_skip_balanced ( t );

	template_entry& entry = t.templates [ index ];

	named.place = t.records [ record_index ].place;
	lambdas_check ( t, record_index, capture_default, named );
	declarations_check_object ( t, given, named, record_index );
	entry.name = named.name;
	entry.needs_after = named.needs;
	entry.parameters_first = named.parameters_first;
	entry.end = t.at;
	entry.has_body = true;
	entry.object_flags = named.object_flags;
	t.records [ record_index ].call_template = index;

	int32_t declared = scopes_declare ( t, t.records [ record_index ].members, named.name, symbol_kind::TEMPLATE );

	t.symbols [ declared ].entity = index;

	if ( capture_default != 0 )
		captures_ahead ( t, record_index, body, t.at, capture_default, named );

}

void code::lambdas_plain ( translation& t, int32_t record_index, int32_t capture_default ) {

	specifiers given;
	declarator named;
	int32_t outside = t.current;
	int32_t instantiating = t.instantiating;
	bool replaces = t.replaces_member;

	t.current = t.records [ record_index ].members;
	t.instantiating = -1;
	t.replaces_member = false;

	bool fine = lambdas_signature ( t, given, named );

	named.place = t.records [ record_index ].place;
	lambdas_check ( t, record_index, capture_default, named );

	int32_t made = fine && read_mark ( t, "{" ) ? declarations_function ( t, given, named, record_index ) : -1;

	t.current = outside;
	t.instantiating = instantiating;
	t.replaces_member = replaces;

	if ( made < 0 ) {

		read_expect ( t, "{" );

		return;

	}

	t.functions [ made ].requested = true;
	t.records [ record_index ].call_operator = made;

	if ( !t.pattern )
		statements_lambda ( t, made, capture_default );

}

void code::lambdas_instance ( translation& t ) {

	specifiers given;
	declarator named;

	if ( !lambdas_signature ( t, given, named ) )
		return;

	named.place = t.templates [ t.instantiating ].place;
	declarations_function ( t, given, named, -1 );

}

void code::lambdas_complete ( translation& t, int32_t record_index ) {

	record& made = t.records [ record_index ];

	made.defining = false;
	made.complete = true;
	made.leads_zero = made.size == 0;
	made.ends_zero = made.size == 0;
	made.data_size = made.size;
	made.size = made.size == 0 ? 1 : ( made.size + made.align - 1 ) / made.align * made.align;
	made.nv_size = made.leads_zero ? 0 : t.module.system == os::system_kind::LINUX ? made.data_size : made.size;
	made.nv_align = made.align;

}

bool code::lambdas_same ( const translation& t, const previewed_lambda& seen, int32_t owner, int32_t place ) {

	int32_t walk = t.current;

	const stock::list < pack_index >& packs = t.records [ seen.record ].packs;

	if ( seen.place != place || ( owner >= 0 && seen.owner != owner ) || packs.count ( ) != t.packs.count ( ) )
		return false;

	for ( int32_t i = 0; i < packs.count ( ); i++ )
		if ( packs [ i ].symbol != t.packs [ i ].symbol || packs [ i ].index != t.packs [ i ].index )
			return false;

	if ( owner >= 0 )
		return true;

	for ( const capture& one : t.records [ seen.record ].captures )
		if ( seen.emission != t.emit && one.starts_at < 0 )
			return false;

	while ( walk >= 0 && walk != seen.scope )
		walk = t.scopes [ walk ].parent;

	return walk >= 0;

}

code::operand code::expressions_lambda ( translation& t ) {

	int32_t place = t.at;
	int32_t owner = linkage_owner ( t );
	int32_t failures = t.quiet_failures;

	for ( int32_t i = 0; i < t.previewed.count ( ); i++ )
		if ( lambdas_same ( t, t.previewed [ i ], owner, place ) )
			return expressions_previewed ( t, i );

	int32_t record_index = declarations_lambda_record ( t, owner );
	int32_t capture_default = 0;
	int32_t close = read_close_of ( t, place );
	stock::list < template_parameter > parameters;
	token_span needs;
	int32_t outside = t.current;

	t.records [ record_index ].packs = t.packs;
	t.at++;
	lambdas_captures ( t, record_index, close, capture_default );

	if ( read_take_mark ( t, "<" ) ) {

		if ( !templates_parameters ( t, parameters ) )
			return expressions_bad ( );

		if ( read_take ( t, KEYWORD_REQUIRES ) ) {

			needs.first = t.at;
			t.at = concepts_skip_constraint ( t, t.at );
			needs.end = t.at;

		}

	}

	if ( read_mark ( t, "[" ) )
		read_skip_attributes ( t );

	if ( read_mark ( t, "(" ) )
		abbreviated_parameters ( t, t.at, parameters );

	if ( parameters.empty ( ) )
		lambdas_plain ( t, record_index, capture_default );
	else
		lambdas_template ( t, record_index, parameters, needs, capture_default );

	t.current = outside;
	lambdas_complete ( t, record_index );

	if ( t.quiet > 0 && t.quiet_failures != failures )
		return expressions_bad ( );

	if ( ( t.previewing || owner >= 0 ) && t.quiet_failures == failures ) {

		previewed_lambda& seen = t.previewed.emplace ( );

		seen.place = place;
		seen.end = t.at;
		seen.scope = t.current;
		seen.emission = t.emit;
		seen.record = record_index;
		seen.owner = owner;

	}

	return captures_build ( t, record_index, place );

}

code::operand code::expressions_previewed ( translation& t, int32_t index ) {

	const previewed_lambda seen = t.previewed [ index ];

	t.at = seen.end;

	if ( !t.previewing && seen.owner < 0 )
		t.previewed.remove ( index );

	return captures_build ( t, seen.record, seen.place );

}