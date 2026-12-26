#include "code/compile/back/generate/generate.h"
#include "code/compile/middle/deciding/deciding.h"
#include "code/compile/middle/gathering/gathering.h"
#include "code/compile/middle/inlining/inlining.h"
#include "code/compile/middle/ssa/ssa.h"
#include "code/compile/middle/long_split/long_split.h"
#include "code/compile/middle/optimize/optimize.h"
#include "code/compile/middle/pairing/pairing.h"
#include "code/compile/middle/pinning/pinning.h"
#include "code/compile/back/guards/guards.h"
#include "code/compile/back/select/select.h"
#include "code/compile/back/registers/rounds/rounds.h"
#include "code/compile/back/landings/landings.h"
#include "code/compile/back/arranging/arranging.h"

int32_t code::generate_cookie ( ir_module& module ) {

	int32_t found = ir_symbol_find ( module, ASSEMBLE_COOKIE_SYMBOL, stock::length ( ASSEMBLE_COOKIE_SYMBOL ) );

	if ( found >= 0 )
		return found;

	int32_t made = ir_symbol_add ( module, ASSEMBLE_COOKIE_SYMBOL, stock::length ( ASSEMBLE_COOKIE_SYMBOL ), ir_symbol_kind::DATA );

	module.symbols [ made ].align = 8;
	module.symbols [ made ].size = 8;

	return made;

}

void code::generate_align_slots ( ir_function& into ) {

	int32_t count = into.values.count ( );
	stock::list < int32_t >& first = into.blocks [ into.entry ].code;

	for ( int32_t slot = 0; slot < count; slot++ ) {

		int64_t align = into.values [ slot ].extra;

		if ( into.values [ slot ].op != ir_op::SLOT || align <= MACHINE_STACK_ALIGN )
			continue;

		ir_instruction past;
		ir_instruction aligned;

		past.op = ir_op::ADD;
		past.type = ir_type::I64;
		past.a = ir_slot ( into, into.values [ slot ].number + align - MACHINE_STACK_ALIGN, MACHINE_STACK_ALIGN );
		past.b = ir_constant ( into, ir_type::I64, align - MACHINE_STACK_ALIGN );
		past.block = into.entry;
		aligned.op = ir_op::AND;
		aligned.type = ir_type::I64;
		aligned.a = into.values.count ( );
		aligned.b = aligned.a + 1;
		aligned.block = into.entry;
		into.values.push ( past );
		ir_constant ( into, ir_type::I64, -align );
		into.values [ slot ] = aligned;
		first.insert ( 0, slot );
		first.insert ( 0, aligned.a );

	}

}

bool code::generate_function ( ir_module& module, int32_t function_index, int32_t cookie_symbol, generated_function& out, stock::writer& why ) {

	machine_function machine;
	bool pinned = module.functions [ function_index ].pinned;
	bool optimize = module.optimize && !pinned;

	if ( optimize )
		inlining_prepare ( module, function_index, 0 );
	else
		long_split ( module, function_index );

	ir_function& from = module.functions [ function_index ];

	if ( module.in_memory || pinned )
		ssa_prune ( from );
	else if ( !optimize )
		ssa_promote ( from );

	if ( pinned )
		pinning_run ( from );

	generate_align_slots ( from );
	optimize_function ( from );

	ir_function whole;

	bool again = optimize && inlining_may_fit ( from );

	if ( again )
		whole = from;

	if ( optimize ) {

		while ( deciding_run ( from ) ) {

			optimize_function ( from );
			inlining_join ( from );

		}

		if ( deciding_reads ( from ) )
			optimize_function ( from );

		gathering_run ( from );
		pairing_run ( from );

	}

	if ( !ssa_check ( from, why ) )
		return false;

	if ( !select_function ( module, function_index, machine, why ) )
		return false;

	if ( again )
		from = stock::move ( whole );

	machine.guarded = from.guarded && cookie_symbol >= 0;
	machine.listings = from.listings.data ( );
	machine.saves_all = !from.guards.empty ( );
	machine.merges = optimize;

	if ( !rounds_run ( machine, !optimize, why ) )
		return false;

	out.symbol = from.symbol;

	if ( from.naked ) {

		assemble_naked ( machine, out.code );

		return true;

	}

	if ( optimize )
		arranging_run ( machine );

	if ( !assemble_function ( machine, cookie_symbol, out.code, why ) )
		return false;

	if ( !from.guards.empty ( ) )
		guards_write ( from, out.code );
	else if ( module.system == os::system_kind::WINDOWS )
		assemble_handler ( from, out.code );
	else if ( from.handler >= 0 && !out.code.landing.empty ( ) )
		landings_write ( from, out.code );

	return true;

}

bool code::generate_unit ( ir_module& module, generated_unit& out, stock::writer& why ) {

	bool guarded = false;

	for ( const ir_function& one : module.functions )
		guarded = guarded || ( one.guarded && module.system == os::system_kind::WINDOWS );

	out.cookie_symbol = guarded ? generate_cookie ( module ) : -1;
	out.functions.clear ( );

	stock::list < int32_t > reached;
	stock::list < uint8_t > seen;

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ )
		if ( generate_starts ( module.symbols [ s ] ) )
			generate_reach ( s, reached, seen );

	for ( int32_t i = 0; i < reached.count ( ); i++ ) {

		int32_t symbol = reached [ i ];
		int32_t function_index = module.symbols [ symbol ].function;

		generate_reach ( module.symbols [ symbol ].fallback, reached, seen );
		generate_reach ( module.symbols [ symbol ].follows, reached, seen );
		generate_reach ( module.symbols [ symbol ].alias, reached, seen );

		for ( const ir_relocation& moved : module.symbols [ symbol ].relocations )
			generate_reach ( moved.symbol, reached, seen );

		if ( function_index < 0 )
			continue;

		generated_function& made = out.functions.emplace ( );

		if ( !generate_function ( module, function_index, out.cookie_symbol, made, why ) ) {

			stock::writer joined;

			joined.add ( module.symbols [ symbol ].shown.empty ( ) ? module.symbols [ symbol ].name : module.symbols [ symbol ].shown ).add ( ": " ).add ( why.get ( ), why.size ( ) );
			why = joined;
			out.failed = symbol;

			return false;

		}

		generate_reach ( made.code.handler, reached, seen );

		for ( const assembled_relocation& moved : made.code.unwind_relocations )
			generate_reach ( moved.symbol, reached, seen );

		for ( const assembled_relocation& moved : made.code.relocations )
			generate_reach ( moved.symbol, reached, seen );

	}

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ )
		if ( module.symbols [ s ].kind != ir_symbol_kind::FUNCTION && ( s >= seen.count ( ) || !seen [ s ] ) )
			module.symbols [ s ].defined = false;

	return true;

}

bool code::generate_starts ( const ir_symbol& one ) {

	return one.defined && ( one.exported || one.kept || !one.section.empty ( ) || !( one.shared || one.local ) );

}

void code::generate_reach ( int32_t symbol, stock::list < int32_t >& reached, stock::list < uint8_t >& seen ) {

	while ( seen.count ( ) <= symbol )
		seen.push ( 0 );

	if ( symbol < 0 || seen [ symbol ] )
		return;

	seen [ symbol ] = 1;
	reached.push ( symbol );

}