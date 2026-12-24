#include "code/compile/front/starting/starting.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

bool code::starting_importable ( const translation& t ) {

	const expand_module& one = t.source.modules [ 0 ];

	return one.purview >= 0 && ( one.interface || one.name.find ( ":" ) >= 0 );

}

void code::starting_name ( const stock::text& module, stock::writer& out ) {

	int32_t first = 0;

	out.add ( "_ZGIW" );

	for ( int32_t i = 0; i <= module.size ( ); i++ ) {

		if ( i < module.size ( ) && module [ i ] != '.' && module [ i ] != ':' )
			continue;

		out.number ( i - first ).add ( module.get ( ) + first, i - first );
		first = i + 1;

		if ( i < module.size ( ) )
			out.add ( module [ i ] == ':' ? "WP" : "W" );

	}

}

void code::starting_begin ( translation& t ) {

	bool importable = starting_importable ( t );

	if ( t.module.system != os::system_kind::LINUX || ( !importable && t.source.modules [ 0 ].given.empty ( ) ) )
		return;

	stock::writer label;
	ir_relocation aimed;
	int32_t index = t.functions.count ( );

	if ( importable )
		starting_name ( t.source.modules [ 0 ].name, label );
	else
		label.add ( "(start modules)" );

	function& one = t.functions.emplace ( );

	one.name = names_intern ( t.names, "(start modules)" );
	one.scope = ENTITIES_GLOBAL_SCOPE;
	one.context = ENTITIES_GLOBAL_SCOPE;
	one.type = types_function ( t.types, types_builtin ( type_kind::VOID ), nullptr, 0, false );
	one.flags = importable ? 0u : FUNCTION_INTERNAL;
	one.label = label.take ( );
	one.made = function_made::MODULE_START;
	t.starting = index;
	aimed.symbol = calls_symbol ( t, index );

	ir_symbol& made = t.module.symbols [ statics_data ( t, stock::writer ( ).add ( "(start modules)@starter" ), 8, 8, aimed.symbol ) ];

	made.relocations.push ( aimed );
	made.section = STATICS_START_SECTION;
	made.kind = ir_symbol_kind::READ_ONLY;
	made.firm = true;
	made.local = true;

}

bool code::starting_takes ( translation& t, int32_t function_index ) {

	if ( t.starting < 0 || !starting_importable ( t ) )
		return false;

	t.starters.push ( calls_symbol ( t, function_index ) );

	return true;

}

void code::starting_emit ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );

	int32_t flag = statics_data ( t, stock::writer ( ).add ( "(start modules)@started" ), 1, 1, t.functions [ function_index ].symbol );

	t.module.symbols [ flag ].local = true;

	int32_t guard = lower_symbol ( t, flag );
	int32_t build = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, lower_load ( t, ir_type::I8, guard ), lower_constant ( t, ir_type::I8, 0 ) ), build, done );
	lower_enter ( t, done );
	lower_return ( t, -1 );
	lower_enter ( t, build );
	lower_store ( t, guard, lower_constant ( t, ir_type::I8, 1 ) );

	for ( int32_t given : t.source.modules [ 0 ].given ) {

		stock::writer name;

		starting_name ( t.source.modules [ given ].name, name );
		lower_call ( t, ir_type::NONE, -1, images_outside ( t, name.get ( ), ir_symbol_kind::FUNCTION ), nullptr, 0 );

	}

	for ( int32_t starter : t.starters )
		lower_call ( t, ir_type::NONE, -1, starter, nullptr, 0 );

	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}