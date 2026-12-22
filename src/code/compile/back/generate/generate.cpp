#include "code/compile/back/generate/generate.h"
#include "code/compile/middle/ssa/ssa.h"
#include "code/compile/middle/wide/wide.h"
#include "code/compile/middle/optimize/optimize.h"
#include "code/compile/back/select/select.h"
#include "code/compile/back/allocate/allocate.h"

int32_t code::generate_cookie ( ir_module& module ) {

	int32_t found = ir_symbol_find ( module, ASSEMBLE_COOKIE_SYMBOL, stock::length ( ASSEMBLE_COOKIE_SYMBOL ) );

	if ( found >= 0 )
		return found;

	int32_t made = ir_symbol_add ( module, ASSEMBLE_COOKIE_SYMBOL, stock::length ( ASSEMBLE_COOKIE_SYMBOL ), ir_symbol_kind::DATA );

	module.symbols [ made ].align = 8;
	module.symbols [ made ].size = 8;

	return made;

}

bool code::generate_function ( ir_module& module, int32_t function_index, int32_t cookie_symbol, generated_function& out, stock::writer& why ) {

	wide_split ( module, function_index );

	ir_function& from = module.functions [ function_index ];
	machine_function machine;

	ssa_promote ( from );
	optimize_function ( module, from );

	if ( !ssa_check ( from, why ) )
		return false;

	if ( !select_function ( module, function_index, machine, why ) )
		return false;

	machine.guarded = from.guarded && cookie_symbol >= 0;

	if ( !allocate_function ( machine, why ) )
		return false;

	out.symbol = from.symbol;

	if ( from.naked ) {

		assemble_naked ( machine, out.code );

		return true;

	}

	if ( !assemble_function ( machine, cookie_symbol, out.code, why ) )
		return false;

	assemble_handler ( out.code, from.handler );

	return true;

}

bool code::generate_unit ( ir_module& module, generated_unit& out, stock::writer& why ) {

	bool guarded = false;

	for ( const ir_function& one : module.functions )
		guarded = guarded || one.guarded;

	out.cookie_symbol = guarded ? generate_cookie ( module ) : -1;
	out.functions.clear ( );

	for ( int32_t f = 0; f < module.functions.count ( ); f++ ) {

		if ( module.functions [ f ].symbol < 0 )
			continue;

		generated_function& made = out.functions.emplace ( );

		if ( !generate_function ( module, f, out.cookie_symbol, made, why ) ) {

			stock::writer joined;

			joined.add ( module.symbols [ module.functions [ f ].symbol ].name ).add ( ": " ).add ( why.get ( ), why.size ( ) );
			why = joined;

			return false;

		}

	}

	return true;

}