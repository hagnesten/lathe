#include "code/compile/back/landings/landings.h"
#include "code/compile/link/coff/coff.h"

int32_t code::landings_actions ( const ir_function& from, const ir_pad& pad, int32_t ends, stock::list < uint8_t >& out ) {

	int32_t start = out.count ( );
	bool everything = false;

	if ( pad.count == 0 )
		return 0;

	for ( int32_t i = 0; i < pad.count && !everything; i++ ) {

		const ir_catch& one = from.catches [ pad.first + i ];

		everything = one.flags & ( IR_CATCH_ENDS | IR_CATCH_ANY );
		coff_push_signed ( out, one.flags & IR_CATCH_ENDS ? ends : one.choice );
		out.push ( everything ? 0 : 1 );

	}

	if ( !everything ) {

		out.push ( 0 );
		out.push ( 0 );

	}

	return start + 1;

}

void code::landings_calls ( const assembled_function& from, const stock::list < int32_t >& actions, stock::list < uint8_t >& out ) {

	int32_t reached = 0;

	auto add = [ & ] ( int32_t end, int32_t block, int32_t action ) {

		if ( end == reached )
			return;

		coff_push_natural ( out, static_cast < uint64_t > ( reached ) );
		coff_push_natural ( out, static_cast < uint64_t > ( end - reached ) );
		coff_push_natural ( out, static_cast < uint64_t > ( block ) );
		coff_push_natural ( out, static_cast < uint64_t > ( action ) );
		reached = end;

	};

	for ( int32_t i = 0; i < from.landing.count ( ); i += 3 ) {

		add ( from.landing [ i ] - 1, 0, 0 );
		add ( from.landing [ i ], from.landing [ i + 1 ], actions [ from.landing [ i + 2 ] ] );

	}

	add ( from.bytes.count ( ), 0, 0 );

}

void code::landings_types ( const ir_function& from, int32_t count, assembled_function& out ) {

	stock::list < int32_t > symbols;

	symbols.fill ( count + 1, -1 );

	for ( const ir_catch& one : from.catches )
		if ( ( one.flags & IR_CATCH_ENDS ) == 0 )
			symbols [ one.choice ] = one.symbol;

	for ( int32_t i = count; i > 0; i-- ) {

		if ( symbols [ i ] >= 0 )
			out.unwind_relocations.push ( { out.unwind.count ( ), symbols [ i ] } );

		assemble_push32 ( out.unwind, symbols [ i ] >= 0 ? 4 : 0 );

	}

}

void code::landings_write ( const ir_function& from, assembled_function& out ) {

	stock::list < int32_t > actions;
	stock::list < uint8_t > steps;
	stock::list < uint8_t > calls;
	stock::list < uint8_t > inside;
	int32_t types = 0;
	bool ends = false;

	for ( const ir_catch& one : from.catches ) {

		types = one.choice > types ? one.choice : types;
		ends = ends || ( one.flags & IR_CATCH_ENDS );

	}

	types += ends ? 1 : 0;

	for ( const ir_pad& pad : from.pads )
		actions.push ( landings_actions ( from, pad, types, steps ) );

	landings_calls ( out, actions, calls );
	inside.push ( LANDINGS_NUMBERS );
	coff_push_natural ( inside, static_cast < uint64_t > ( calls.count ( ) ) );
	inside.add ( calls.data ( ), calls.count ( ) );
	inside.add ( steps.data ( ), steps.count ( ) );
	out.handler = from.handler;
	out.unwind.clear ( );
	out.unwind.push ( LANDINGS_LEFT_OUT );
	out.unwind.push ( types > 0 ? LANDINGS_DISTANCE_HELD : LANDINGS_LEFT_OUT );

	if ( types > 0 )
		coff_push_natural ( out.unwind, static_cast < uint64_t > ( inside.count ( ) + 4 * types ) );

	out.unwind.add ( inside.data ( ), inside.count ( ) );
	landings_types ( from, types, out );

}