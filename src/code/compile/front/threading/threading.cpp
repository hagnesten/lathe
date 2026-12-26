#include "code/compile/front/threading/threading.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

bool code::threading_is ( const translation& t, int32_t symbol ) {

	return t.module.symbols [ symbol ].kind == ir_symbol_kind::THREAD;

}

int32_t code::threading_address ( translation& t, int32_t symbol ) {

	return threading_is ( t, symbol ) ? lower_thread_address ( t, symbol, statics_thread_support ( t ) ) : lower_symbol ( t, symbol );

}

int32_t code::threading_guard ( translation& t, const stock::writer& name, int32_t owner ) {

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol < 0 ) {

		symbol = statics_data ( t, name, STATICS_GUARD_SIZE, STATICS_GUARD_SIZE, owner );
		statics_make_thread ( t, symbol );

	}

	return symbol;

}

int32_t code::threading_variable_guard ( translation& t, int32_t symbol ) {

	stock::writer name;

	statics_guard_name ( t, symbol, name );

	return threading_guard ( t, name, symbol );

}

int32_t code::threading_entry ( translation& t, int32_t variable_index ) {

	int32_t symbol = t.variables [ variable_index ].symbol;
	stock::writer name;

	if ( t.module.system == os::system_kind::LINUX && !t.module.symbols [ symbol ].local )
		statics_special_name ( t, symbol, "_ZTH", name );
	else
		name.add ( t.module.symbols [ symbol ].name ).add ( "@thread start" );

	int32_t made = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	return made >= 0 ? made : ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::FUNCTION );

}

int32_t code::threading_unit ( translation& t ) {

	if ( t.threading >= 0 )
		return t.threading;

	t.threading = t.functions.count ( );

	function& one = t.functions.emplace ( );

	one.name = names_intern ( t.names, THREADING_START );
	one.scope = ENTITIES_GLOBAL_SCOPE;
	one.context = ENTITIES_GLOBAL_SCOPE;
	one.type = types_function ( t.types, types_builtin ( type_kind::VOID ), nullptr, 0, false );
	one.flags = FUNCTION_INTERNAL;
	one.label = THREADING_START;
	one.made = function_made::THREAD_START;

	return t.threading;

}

void code::threading_list ( translation& t, int32_t variable_index, int32_t starter ) {

	int32_t unit = threading_unit ( t );
	int32_t entry = threading_entry ( t, variable_index );
	int32_t aimed = calls_symbol ( t, unit );
	bool local = t.module.symbols [ t.variables [ variable_index ].symbol ].local;

	t.thread_starters.push ( calls_symbol ( t, starter ) );
	t.functions [ unit ].place = t.functions [ starter ].place;
	t.module.symbols [ entry ].local = local;
	t.module.symbols [ entry ].alias = aimed;
	t.variables [ variable_index ].thread_start = aimed;
	t.variables [ variable_index ].thread_guard = threading_guard ( t, stock::writer ( ).add ( THREADING_STARTED ), aimed );
	calls_request ( t, unit, t.functions [ starter ].place );

	if ( local )
		return;

	t.module.symbols [ aimed ].kept = true;

	if ( t.module.system != os::system_kind::WINDOWS || ir_symbol_find ( t.module, THREADING_START "@starter", stock::length ( THREADING_START "@starter" ) ) >= 0 )
		return;

	ir_relocation moved;

	moved.symbol = aimed;

	ir_symbol& made = t.module.symbols [ statics_data ( t, stock::writer ( ).add ( THREADING_START "@starter" ), 8, 8, aimed ) ];

	made.relocations.push ( moved );
	made.section = THREADING_SECTION;
	made.kind = ir_symbol_kind::READ_ONLY;
	made.firm = true;
	made.local = true;

}

void code::threading_alone ( translation& t, int32_t variable_index, int32_t starter ) {

	int32_t symbol = t.variables [ variable_index ].symbol;

	t.functions [ starter ].label = t.module.symbols [ threading_entry ( t, variable_index ) ].name;
	t.variables [ variable_index ].thread_guard = threading_variable_guard ( t, symbol );
	t.variables [ variable_index ].thread_start = calls_symbol ( t, starter );
	calls_request ( t, starter, t.functions [ starter ].place );

	const variable one = t.variables [ variable_index ];
	int32_t holder = scopes_record_of ( t, one.scope );

	if ( one.instance != 0 || ( holder >= 0 && scopes_templated ( t, holder ) ) )
		return;

	int32_t unit = threading_unit ( t );

	t.thread_starters.push ( one.thread_start );
	t.functions [ unit ].place = t.functions [ starter ].place;
	t.variables [ variable_index ].thread_start = calls_symbol ( t, unit );
	t.variables [ variable_index ].thread_guard = threading_guard ( t, stock::writer ( ).add ( THREADING_STARTED ), t.functions [ unit ].symbol );
	calls_request ( t, unit, t.functions [ starter ].place );

}

void code::threading_start ( translation& t, int32_t variable_index, int32_t starter ) {

	if ( t.module.symbols [ t.variables [ variable_index ].symbol ].shared )
		threading_alone ( t, variable_index, starter );
	else
		threading_list ( t, variable_index, starter );

}

void code::threading_run ( translation& t, int32_t guard, int32_t symbol ) {

	int32_t start = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t started = lower_load ( t, ir_type::I8, threading_address ( t, guard ) );

	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, started, lower_constant ( t, ir_type::I8, 0 ) ), start, done );
	lower_enter ( t, start );
	pads_guard ( t, lower_call ( t, ir_type::NONE, -1, symbol, nullptr, 0 ) );
	lower_jump ( t, done );
	lower_enter ( t, done );

}

void code::threading_ready ( translation& t, int32_t variable_index ) {

	const variable one = t.variables [ variable_index ];

	if ( one.thread_start >= 0 )
		return threading_run ( t, one.thread_guard, one.thread_start );

	if ( !one.thread_unsure )
		return;

	int32_t entry = threading_entry ( t, variable_index );

	if ( t.module.system == os::system_kind::WINDOWS ) {

		int32_t nothing = statics_nothing ( t );

		t.module.symbols [ entry ].fallback = nothing;
		lower_call ( t, ir_type::NONE, -1, entry, nullptr, 0 );

		return;

	}

	int32_t start = lower_block ( t );
	int32_t done = lower_block ( t );

	t.module.symbols [ entry ].weak = true;

	int32_t address = calls_imported ( t, entry );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, address, lower_constant ( t, ir_type::I64, 0 ) ), start, done );
	lower_enter ( t, start );
	pads_guard ( t, lower_call ( t, ir_type::NONE, address, -1, nullptr, 0 ) );
	lower_jump ( t, done );
	lower_enter ( t, done );

}

void code::threading_local ( translation& t, int32_t variable_index, int32_t type, bool has_initializer, int32_t place ) {

	int32_t symbol = t.variables [ variable_index ].symbol;

	statics_make_thread ( t, symbol );

	if ( !lower_live ( t ) )
		return statics_skip_initializer ( t );

	int32_t guard = threading_variable_guard ( t, symbol );
	int32_t build = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t started = lower_load ( t, ir_type::I8, threading_address ( t, guard ) );

	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, started, lower_constant ( t, ir_type::I8, 0 ) ), build, done );
	lower_enter ( t, build );
	statics_build ( t, variable_index, symbol, type, has_initializer, place );
	lower_store ( t, threading_address ( t, guard ), lower_constant ( t, ir_type::I8, 1 ) );
	lower_jump ( t, done );
	lower_enter ( t, done );

}

void code::threading_leave ( translation& t, int32_t destroyer ) {

	bool linux = t.module.system == os::system_kind::LINUX;
	const char* name = linux ? THREADING_LEAVE_LINUX : THREADING_LEAVE_WINDOWS;
	int32_t pointer = lower_symbol ( t, destroyer );
	int32_t given [ 3 ] = { pointer, lower_constant ( t, ir_type::I64, 0 ), pointer };
	int32_t nothing = statics_nothing ( t );
	int32_t symbol = images_outside ( t, name, ir_symbol_kind::FUNCTION );

	t.module.symbols [ symbol ].fallback = nothing;
	lower_call ( t, ir_type::I32, -1, symbol, given, linux ? 3 : 1 );

	if ( !linux && !t.thread_leaves )
		t.source.directives.add ( " /INCLUDE:\"" STATICS_TLS_USED "\"" );

	t.thread_leaves = true;

}

void code::threading_emit ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );

	int32_t guard = threading_guard ( t, stock::writer ( ).add ( THREADING_STARTED ), t.functions [ function_index ].symbol );
	int32_t build = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t started = lower_load ( t, ir_type::I8, threading_address ( t, guard ) );

	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, started, lower_constant ( t, ir_type::I8, 0 ) ), build, done );
	lower_enter ( t, done );
	lower_return ( t, -1 );
	lower_enter ( t, build );
	lower_store ( t, threading_address ( t, guard ), lower_constant ( t, ir_type::I8, 1 ) );

	for ( int32_t starter : t.thread_starters )
		lower_call ( t, ir_type::NONE, -1, starter, nullptr, 0 );

	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}