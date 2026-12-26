#include "code/compile/back/assemble/assemble.h"
#include "code/compile/back/arm64/arm_assemble/arm_assemble.h"
#include "code/compile/back/x64/x64_assemble/x64_assemble.h"

void code::assemble_guarded ( encode_output& out, int32_t start, int32_t guard ) {

	int32_t end = out.bytes.count ( );

	if ( !out.guards.empty ( ) && out.guards.back ( ).guard == guard && out.guards.back ( ).end == start )
		out.guards.back ( ).end = end;
	else if ( end > start )
		out.guards.push ( { start, end, guard } );

}

void code::assemble_listing ( encode_output& out, const ir_listing& listing ) {

	for ( const ir_relocation& one : listing.relocations ) {

		encode_fixup& made = out.fixups.emplace ( );

		made.offset = out.bytes.count ( ) + static_cast < int32_t > ( one.offset );
		made.symbol = one.symbol;
		made.addend = one.addend;
		made.kind = one.kind;

	}

	out.bytes.add ( listing.bytes.data ( ), listing.bytes.count ( ) );

}

void code::assemble_naked ( const machine_function& from, assembled_function& out ) {

	encode_output encoded;

	for ( const machine_block& block : from.blocks )
		for ( const machine_instruction& one : block.code )
			if ( one.op == machine_op::RAW )
				assemble_listing ( encoded, from.listings [ one.target ] );

	assemble_relocate ( from.rules, encoded, out );
	out.homes.fill ( from.homes.count ( ), -1 );

}

void code::assemble_push32 ( stock::list < uint8_t >& out, uint32_t value ) {

	for ( int32_t k = 0; k < 4; k++ )
		out.push ( static_cast < uint8_t > ( ( value >> ( k * 8 ) ) & 0xFF ) );

}

void code::assemble_handler ( const ir_function& from, assembled_function& out ) {

	if ( from.handler < 0 || out.landing.empty ( ) )
		return;

	assemble_name_handler ( from, out );
	assemble_push32 ( out.unwind, static_cast < uint32_t > ( out.exception_offset ) );
	assemble_push32 ( out.unwind, static_cast < uint32_t > ( out.outgoing ) );
	assemble_push32 ( out.unwind, static_cast < uint32_t > ( out.landing.count ( ) / 3 ) );

	for ( int32_t i = 0; i < out.landing.count ( ); i += 3 ) {

		const ir_pad& pad = from.pads [ out.landing [ i + 2 ] ];

		assemble_push32 ( out.unwind, static_cast < uint32_t > ( out.landing [ i ] ) );
		assemble_push32 ( out.unwind, static_cast < uint32_t > ( out.landing [ i + 1 ] ) );
		assemble_push32 ( out.unwind, static_cast < uint32_t > ( pad.first ) );
		assemble_push32 ( out.unwind, static_cast < uint32_t > ( pad.count ) );

	}

	for ( const ir_catch& one : from.catches ) {

		if ( one.symbol >= 0 )
			out.unwind_relocations.push ( { out.unwind.count ( ), one.symbol } );

		assemble_push32 ( out.unwind, 0 );
		assemble_push32 ( out.unwind, static_cast < uint32_t > ( one.flags ) );
		assemble_push32 ( out.unwind, static_cast < uint32_t > ( one.choice ) );

	}

}

bool code::assemble_function ( machine_function& from, int32_t cookie_symbol, assembled_function& out, stock::writer& why ) {

	return from.rules.processor == os::processor_kind::ARM64 ? arm_assemble_function ( from, cookie_symbol, out, why ) : x64_assemble_function ( from, cookie_symbol, out, why );

}

void code::assemble_relocate ( const machine_rules& rules, const encode_output& encoded, assembled_function& out ) {

	if ( rules.processor == os::processor_kind::ARM64 )
		arm_assemble_relocate ( encoded, out );
	else
		x64_assemble_relocate ( encoded, out );

}

void code::assemble_name_handler ( const ir_function& from, assembled_function& out ) {

	if ( out.above > 0 )
		arm_assemble_name_handler ( from, out );
	else
		x64_assemble_name_handler ( from, out );

}