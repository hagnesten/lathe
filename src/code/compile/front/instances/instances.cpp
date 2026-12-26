#include "code/compile/front/instances/instances.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/expressions/lambdas/lambdas.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/outside/outside.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/templates/templates.h"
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
#include "code/compile/front/trail/trail.h"
#include "code/compile/front/system_names/linked/linked.h"
#include "code/compile/front/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

bool code::instances_open_argument ( const translation& t, const template_argument& one ) {

	return one.kind == argument_kind::VALUE_PARAM || one.kind == argument_kind::EXPRESSION || ( one.kind == argument_kind::TYPE && types_is_dependent ( t.types, one.type ) );

}

bool code::instances_open ( const translation& t, const template_argument* arguments, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		if ( arguments [ i ].kind == argument_kind::PACK ? instances_open ( t, t.types.arguments.data ( ) + arguments [ i ].first, arguments [ i ].count ) : instances_open_argument ( t, arguments [ i ] ) )
			return true;

	return false;

}

bool code::instances_allowed ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	const template_entry& one = t.templates [ template_index ];
	bool limited = one.needs.first >= 0;

	for ( const template_parameter& parameter : one.parameters )
		limited = limited || parameter.constraint >= 0;

	if ( !limited || instances_open ( t, arguments, count ) || concepts_template_holds ( t, template_index, arguments, count, place ) )
		return true;

	stock::writer message;

	message.add ( "the arguments of " ).add ( names_letters ( t.names, t.templates [ template_index ].name ) ).add ( " do not meet its constraints" );
	read_problem ( t, place, message );

	return false;

}

int32_t code::instances_class ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	if ( instances_open ( t, arguments, count ) )
		return types_template_id ( t.types, template_index, arguments, count );

	int32_t key = types_template_id ( t.types, template_index, arguments, count );
	int32_t found = stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

	if ( found >= 0 )
		return t.records [ found ].type;

	if ( !instances_allowed ( t, template_index, arguments, count, place ) )
		return 0;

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
	made.internal = linkage_internal_arguments ( t, arguments, count );
	made.place = place;
	made.type = types_record ( t.types, index );
	stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), index );

	int32_t bindings = templates_bind ( t, template_index, arguments, count );
	int32_t members = scopes_add ( t, scope_kind::RECORD, bindings, t.records [ index ].name, index );
	int32_t injected = scopes_declare ( t, members, t.records [ index ].name, symbol_kind::TYPE );
	t.symbols [ injected ].type = t.records [ index ].type;
	t.records [ index ].members = members;
	t.records [ index ].pending = true;

	return t.records [ index ].type;

}

void code::instances_finish ( translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::RECORD && one.entity >= 0 && t.records [ one.entity ].pending )
		instances_complete ( t, one.entity );
	else if ( one.kind == type_kind::MEMBER )
		instances_finish ( t, one.entity );

}

void code::instances_nested ( translation& t, int32_t record_index ) {

	replay_state before;
	quiet_state heard;
	specifiers given;
	int32_t emit = t.emit;
	int32_t instantiating = t.instantiating;

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return;

	}

	templates_save ( t, before );
	t.records [ record_index ].pending = false;
	t.pattern = false;
	t.discard = false;
	t.current = t.records [ record_index ].members;
	t.instantiating = -1;
	trail_enter ( t, record_index, -1, before.at );
	read_aloud ( t, heard );
	t.emit = -1;
	t.at = t.records [ record_index ].whole_first;
	declarations_record_whole ( t, given, record_index, t.records [ record_index ].marks_first );
	outside_nested ( t, record_index );
	read_quiet_again ( t, heard );
	trail_leave ( t );
	t.emit = emit;
	t.instantiating = instantiating;
	templates_restore ( t, before );
	read_leave ( t );

}

void code::instances_complete ( translation& t, int32_t record_index ) {

	int32_t template_index = t.records [ record_index ].template_index;

	if ( template_index < 0 ) {

		instances_nested ( t, record_index );

		return;

	}

	int32_t count = t.records [ record_index ].arguments_count;
	int32_t members = t.records [ record_index ].members;
	stock::list < template_argument > arguments;
	stock::list < template_argument > bound;
	arguments.add ( t.types.arguments.data ( ) + t.records [ record_index ].arguments_first, count );
	int32_t chosen = deduction_choose_partial ( t, template_index, arguments.data ( ), count, bound );
	int32_t source = chosen >= 0 ? chosen : template_index;

	if ( !t.templates [ source ].has_body )
		return;

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return;

	}

	if ( chosen >= 0 )
		t.scopes [ members ].parent = templates_bind ( t, chosen, bound.data ( ), bound.count ( ) );
	else if ( t.templates [ template_index ].renamed )
		t.scopes [ members ].parent = templates_bind ( t, template_index, arguments.data ( ), count );

	if ( t.templates [ source ].within >= 0 ) {

		int32_t inner = chosen >= 0 ? t.scopes [ members ].parent : templates_bind ( t, template_index, arguments.data ( ), count );

		t.scopes [ inner ].parent = t.templates [ source ].within;
		t.scopes [ members ].parent = inner;

	}

	replay_state before;
	quiet_state heard;
	int32_t emit = t.emit;
	int32_t instantiating = t.instantiating;
	templates_save ( t, before );
	t.records [ record_index ].pending = false;
	t.records [ record_index ].is_class = t.templates [ source ].is_class;
	t.records [ record_index ].is_union = t.templates [ source ].is_union;
	t.records [ record_index ].is_final = t.templates [ source ].is_final;
	t.records [ record_index ].marks_first = t.templates [ source ].marks_first;
	t.pattern = false;
	t.discard = false;
	t.current = members;
	t.instantiating = -1;
	trail_enter ( t, record_index, template_index, before.at );
	read_aloud ( t, heard );
	t.emit = -1;

	if ( t.templates [ source ].bases_first >= 0 ) {

		t.at = t.templates [ source ].bases_first;
		declarations_each ( t, record_index, declarations_base );

	}

	t.at = t.templates [ source ].first;
	declarations_record_body ( t, record_index );
	t.templates [ source ].records.push ( record_index );
	t.records [ record_index ].source = source;

	for ( int32_t i = 0; i < t.templates [ source ].outsides.count ( ); i++ )
		if ( !outside_waits ( t, t.templates [ source ].outsides [ i ], record_index ) )
			outside_apply ( t, t.templates [ source ].outsides [ i ], record_index );

	read_quiet_again ( t, heard );
	trail_leave ( t );

	t.emit = emit;
	t.instantiating = instantiating;
	templates_restore ( t, before );
	read_leave ( t );

}

int32_t code::instances_alias ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	replay_state before;

	if ( t.templates [ template_index ].parameter >= 0 )
		return types_template_id ( t.types, template_index, arguments, count );

	if ( !instances_allowed ( t, template_index, arguments, count, place ) )
		return 0;

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return 0;

	}

	templates_save ( t, before );
	t.current = templates_bind ( t, template_index, arguments, count );
	t.at = t.templates [ template_index ].place + 1;
	t.in_angle = false;

	attribute_set marks = read_attributes ( t );

	t.at = t.templates [ template_index ].first;

	int32_t type = declarations_type_id ( t );

	if ( type != 0 && marks.vector != 0 )
		type = vectors_of ( t, type, marks.vector, place );

	if ( type != 0 && t.at != t.templates [ template_index ].end ) {

		read_problem ( t, t.at, "expected ; after the type of an alias template" );
		type = 0;

	}

	templates_restore ( t, before );
	read_leave ( t );

	if ( type == 0 )
		read_note ( t, place, "while using this alias template" );

	return type;

}

int32_t code::instances_variable ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

	int32_t key = types_template_id ( t.types, template_index, arguments, count );
	int32_t found = stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

	if ( found >= 0 )
		return found;

	if ( !instances_allowed ( t, template_index, arguments, count, place ) )
		return -1;

	replay_state before;
	quiet_state heard;
	specifiers given;
	declarator named;
	int32_t emit = t.emit;
	int32_t bare = t.bare_name_at;
	stock::list < template_argument > bound;
	int32_t chosen = deduction_choose_partial ( t, template_index, arguments, count, bound );
	int32_t source = chosen >= 0 ? chosen : template_index;
	templates_save ( t, before );
	int32_t bindings = chosen >= 0 ? templates_bind ( t, chosen, bound.data ( ), bound.count ( ) ) : templates_bind ( t, template_index, arguments, count );
	t.current = bindings;
	t.at = t.templates [ source ].first;
	t.bare_name_at = t.templates [ source ].place;
	t.pattern = false;
	t.discard = false;
	trail_enter ( t, -1, template_index, before.at );
	read_aloud ( t, heard );
	t.emit = -1;

	int32_t made = -1;

	if ( declarations_specifiers ( t, given ) && declarations_declarator ( t, given.type, named, false ) ) {

		int32_t type = named.type;

		if ( !given.is_static || t.templates [ template_index ].record >= 0 ) {

			t.owner.kind = owner_kind::VARIABLE;
			t.owner.scope = t.templates [ template_index ].scope;
			t.owner.name = named.name;
			t.owner.instance = key;

		}

		if ( closures_has_auto ( t, type ) )
			type = declarations_deduce ( t, type, given.is_constexpr );
		else if ( given.is_constexpr && !types_is_reference ( t.types, type ) )
			type = declarations_constant_type ( t, type );

		if ( types_kind ( t.types, type ) == type_kind::ARRAY && types_at ( t.types, type ).length < 0 ) {

			int64_t length = initialize_unsized_length ( t, type );

			if ( length > 0 )
				type = types_array ( t.types, types_at ( t.types, type ).base, length );

		}

		stock::writer spelled;
		int32_t scope = t.templates [ template_index ].scope;

		if ( scope > 0 ) {

			scopes_write_name ( t, scope, spelled );
			spelled.add ( "::" );

		}

		spelled.add ( names_letters ( t.names, named.name ) ).letter ( '<' );
		scopes_write_arguments ( t, arguments, count, spelled );
		spelled.letter ( '>' );

		bool internal = given.is_static || linkage_internal_scope ( t, scope ) || linkage_internal_type ( t, type ) || linkage_internal_arguments ( t, arguments, count );
		stock::writer linked;
		int32_t index = t.variables.count ( );
		variable& one = t.variables.emplace ( );

		one.name = named.name;
		one.type = type;
		one.storage = storage_kind::GLOBAL;
		one.place = named.place;
		one.instance = key;

		if ( internal )
			linked.add ( spelled.get ( ), spelled.size ( ) ).letter ( '@' ).number ( t.strings++ );
		else if ( t.module.system == os::system_kind::LINUX )
			linked_variable ( t, index, "_Z", linked );
		else
			mangle_variable_template ( t, template_index, arguments, count, type, linked );

		if ( !internal && t.module.system == os::system_kind::WINDOWS )
			attached_ending ( t, attached_module ( t, t.templates [ template_index ].place ), linked );

		int32_t symbol = ir_symbol_find ( t.module, linked.get ( ), linked.size ( ) );

		if ( symbol < 0 ) {

			symbol = ir_symbol_add ( t.module, linked.get ( ), linked.size ( ), ir_symbol_kind::DATA );
			t.module.symbols [ symbol ].shown = stock::text ( spelled.get ( ), spelled.size ( ) );

		}

		t.module.symbols [ symbol ].local = internal;
		t.module.symbols [ symbol ].shared = !internal;
		t.module.symbols [ symbol ].file = t.tokens [ named.place ].file;
		t.module.symbols [ symbol ].line = t.tokens [ named.place ].line;

		t.variables [ index ].symbol = symbol;
		made = scopes_declare ( t, scopes_add ( t, scope_kind::BINDINGS, bindings, -1, template_index ), named.name, symbol_kind::VARIABLE );
		t.symbols [ made ].entity = index;
		t.symbols [ made ].type = type;
		stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), made );

		if ( given.is_thread_local )
			t.module.symbols [ symbol ].kind = ir_symbol_kind::THREAD;

		declarations_learn ( t, index, given.is_constexpr );

		bool has_initializer = read_mark ( t, "=" ) || read_mark ( t, "{" ) || read_mark ( t, "(" );
		bool starts = t.starts_globals && !given.is_constexpr && !given.is_constinit;

		if ( scopes_complete ( t, type, named.place ) && starts )
			statics_global ( t, index, type, has_initializer, named.place );
		else if ( scopes_size ( t, type ) >= 0 )
			initialize_global ( t, symbol, type, named.place );

		if ( given.is_thread_local )
			statics_make_thread ( t, symbol );

	}

	read_quiet_again ( t, heard );
	trail_leave ( t );
	t.emit = emit;
	t.bare_name_at = bare;
	templates_restore ( t, before );

	return made;

}

int32_t code::instances_function ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place ) {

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
	int32_t made = instances_replay ( t, template_index, template_index, arguments, count, -1 );

	if ( made < 0 )
		return -1;

	stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), made );

	if ( definition >= 0 )
		instances_replay ( t, definition, template_index, arguments, count, made );
	else if ( !t.templates [ template_index ].has_body ) {

		template_instance& waiting = t.templates [ template_index ].instances.emplace ( );

		waiting.key = key;
		waiting.entity = made;

	}

	return made;

}

int32_t code::instances_replay ( translation& t, int32_t from, int32_t template_index, const template_argument* arguments, int32_t count, int32_t known ) {

	replay_state before;
	int32_t saved_instantiating = t.instantiating;
	int32_t saved_instantiated = t.instantiated;
	int32_t saved_first = t.instantiating_first;
	int32_t saved_count = t.instantiating_count;
	int32_t emit = t.emit;

	templates_save ( t, before );
	t.current = templates_bind ( t, from, arguments, count );
	t.at = t.templates [ from ].first;
	t.pattern = false;
	t.discard = false;
	t.instantiating = template_index;
	t.instantiating_first = types_store_arguments ( t.types, arguments, count );
	t.instantiating_count = count;
	t.instantiated = known;
	trail_enter ( t, -1, template_index, before.at );
	t.emit = -1;

	bool entered = read_enter ( t );

	if ( entered && t.templates [ template_index ].is_lambda ) {

		t.packs = t.records [ t.templates [ template_index ].record ].packs;
		lambdas_instance ( t );

	} else if ( entered ) {

		declarations_one ( t, t.templates [ template_index ].record >= 0 );

	}

	read_leave ( t );

	int32_t made = t.instantiated;

	trail_leave ( t );
	t.emit = emit;
	t.instantiating = saved_instantiating;
	t.instantiated = saved_instantiated;
	t.instantiating_first = saved_first;
	t.instantiating_count = saved_count;
	templates_restore ( t, before );

	return made;

}