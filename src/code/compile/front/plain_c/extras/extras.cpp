#include "code/compile/front/plain_c/extras/extras.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/types/types.h"

void code::extras_function ( translation& t, int32_t function_index, const attribute_set& marks ) {

	if ( t.pattern || ( !marks.weak && marks.alias.empty ( ) && marks.starts < 0 && marks.ends < 0 && marks.align <= 16 ) )
		return;

	int32_t place = t.functions [ function_index ].place;

	if ( marks.weak )
		t.functions [ function_index ].apart = true;

	int32_t symbol = calls_symbol ( t, function_index );

	extras_symbol ( t, symbol, marks, place );
	t.module.symbols [ symbol ].align = stock::max ( t.module.symbols [ symbol ].align, marks.align );

	if ( marks.starts >= 0 || marks.ends >= 0 )
		calls_request ( t, function_index, place );

	if ( marks.starts >= 0 )
		extras_starter ( t, symbol, marks.starts, place );

	if ( marks.ends >= 0 )
		extras_starter ( t, extras_leaver ( t, symbol ), marks.ends, place );

}

void code::extras_symbol ( translation& t, int32_t symbol, const attribute_set& marks, int32_t place ) {

	if ( marks.weak )
		t.module.symbols [ symbol ].weak = true;

	if ( marks.alias.empty ( ) )
		return;

	symbol_alias& made = t.aliases.emplace ( );

	made.symbol = symbol;
	made.name = marks.alias;
	made.place = place;

	int32_t target = extras_target ( t, marks.alias );

	if ( target >= 0 )
		t.module.symbols [ target ].kept = true;

}

int32_t code::extras_target ( translation& t, const stock::text& name ) {

	int32_t found = scopes_head ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, name.get ( ), name.size ( ) ) );

	if ( found < 0 || t.unit_c_year == 0 )
		return ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	int32_t entity = t.symbols [ found ].entity;

	if ( t.symbols [ found ].kind == symbol_kind::VARIABLE )
		return t.variables [ entity ].symbol;

	if ( t.symbols [ found ].kind != symbol_kind::FUNCTION )
		return -1;

	calls_request ( t, entity, t.functions [ entity ].place );

	return calls_symbol ( t, entity );

}

void code::extras_close ( translation& t ) {

	for ( const symbol_alias& one : t.aliases ) {

		int32_t target = extras_target ( t, one.name );

		if ( target < 0 || target == one.symbol ) {

			read_problem ( t, one.place, stock::writer ( ).add ( "alias names " ).add ( one.name ).add ( ", which this unit does not define" ) );

			continue;

		}

		t.module.symbols [ target ].kept = true;
		t.module.symbols [ one.symbol ].alias = target;

	}

}

void code::extras_starter ( translation& t, int32_t aimed, int32_t order, int32_t place ) {

	stock::writer name;
	stock::writer section;
	ir_relocation moved;

	name.add ( t.module.symbols [ aimed ].name ).add ( "@starter" );

	if ( ir_symbol_find ( t.module, name.get ( ), name.size ( ) ) >= 0 )
		return;

	moved.symbol = aimed;

	ir_symbol& made = t.module.symbols [ statics_data ( t, name, 8, 8, aimed ) ];

	made.relocations.push ( moved );
	made.kind = ir_symbol_kind::READ_ONLY;
	made.firm = true;
	made.local = true;
	made.shared = false;
	made.section = STATICS_START_SECTION;
	made.file = t.tokens [ place ].file;
	made.line = t.tokens [ place ].line;

	if ( order >= READ_LAST_ORDER )
		return;

	section.add ( EXTRAS_ORDERED );

	for ( int32_t place_value = 10000; place_value > 0; place_value /= 10 )
		section.number ( order / place_value % 10 );

	made.section = section.take ( );

}

int32_t code::extras_leaver ( translation& t, int32_t aimed ) {

	const char* name = "atexit";
	stock::writer label;
	int32_t ir = t.module.functions.count ( );

	label.add ( t.module.symbols [ aimed ].name ).add ( "@leaver" );

	int32_t known = ir_symbol_find ( t.module, label.get ( ), label.size ( ) );

	if ( known >= 0 )
		return known;

	t.module.functions.emplace ( );

	int32_t symbol = ir_symbol_add ( t.module, label.get ( ), label.size ( ), ir_symbol_kind::FUNCTION );
	int32_t nothing = statics_nothing ( t );
	int32_t leaving = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( leaving < 0 )
		leaving = ir_symbol_add ( t.module, name, stock::length ( name ), ir_symbol_kind::FUNCTION );

	ir_function& made = t.module.functions [ ir ];

	t.module.symbols [ leaving ].fallback = nothing;
	t.module.symbols [ symbol ].function = ir;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].local = true;
	t.module.symbols [ symbol ].firm = true;
	made.symbol = symbol;
	made.entry = ir_block_add ( made );
	ir_block_enter ( made, made.entry );

	int32_t given = ir_symbol_address ( made, aimed );

	ir_call ( made, ir_type::I32, -1, leaving, &given, 1 );
	ir_return ( made, -1 );

	return symbol;

}

void code::extras_cleanup ( translation& t, int32_t variable_index, int32_t token, int32_t place ) {

	const piece& one = t.tokens [ token ];
	int32_t found = one.kind == token_kind::NAME ? scopes_find ( t, t.current, one.name ) : -1;

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::FUNCTION ) {

		read_problem ( t, place, "cleanup needs the name of a function" );

		return;

	}

	int32_t address = t.variables [ variable_index ].address;

	if ( t.emit < 0 || address < 0 || !lower_live ( t ) )
		return;

	cleanup_entry& made = t.emissions [ t.emit ].cleanups.emplace ( );

	made.kind = cleanup_kind::ASKED;
	made.address = address;
	made.type = t.variables [ variable_index ].type;
	made.scope = t.current;
	made.extra = t.symbols [ found ].entity;

}

void code::extras_run ( translation& t, const cleanup_entry& one, int32_t place ) {

	stock::list < operand > given;
	operand& made = given.emplace ( );

	made.kind = operand_kind::VALUE;
	made.type = types_pointer ( t.types, one.type );
	made.value = one.address;
	calls_function ( t, one.extra, -1, 0, given, place );

}

bool code::extras_may_lack ( const translation& t, int32_t symbol ) {

	const ir_symbol& one = t.module.symbols [ symbol ];

	if ( !one.weak || one.defined )
		return false;

	int32_t function = symbol < t.symbol_functions.count ( ) ? t.symbol_functions [ symbol ] : -1;

	return function < 0 || !calls_has_body ( t, function );

}

int32_t code::extras_slot ( translation& t, int32_t symbol ) {

	stock::writer name;
	ir_relocation aimed;

	name.add ( t.module.symbols [ symbol ].name ).add ( "@slot" );

	int32_t known = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( known >= 0 )
		return known;

	int32_t made = statics_data ( t, name, 8, 8, symbol );

	aimed.symbol = symbol;
	t.module.symbols [ made ].relocations.push ( aimed );
	t.module.symbols [ made ].local = true;
	t.module.symbols [ made ].shared = false;

	return made;

}