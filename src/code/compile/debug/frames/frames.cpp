#include "code/compile/debug/frames/frames.h"
#include "code/compile/debug/dwarf/dwarf.h"
#include "code/compile/link/objects/objects.h"
#include "code/compile/link/reaches/reaches.h"
#include "code/compile/back/arm64/arm_rules/arm_rules.h"
#include "code/compile/back/x64/x64_rules/x64_rules.h"

constinit const code::frames_facts code::frames_known [ 2 ] = {
	{ 7, 16, 8 },
	{ 31, 30, 0 }
};

const code::frames_facts& code::frames_facts_of ( uint16_t machine ) {

	return frames_known [ machine == COFF_MACHINE_ARM64 ? 1 : 0 ];

}

int32_t code::frames_register ( uint16_t machine, int32_t reg ) {

	return machine == COFF_MACHINE_ARM64 ? arm_rules_note_register ( reg ) : x64_rules_note_register ( reg );

}

int32_t code::frames_code ( const frames_writing& w, int32_t symbol ) {

	int32_t made = ( *w.placed ) [ symbol ];
	int32_t section = w.out->symbols [ made ].section;

	while ( !w.out->symbols [ made ].definition || w.out->symbols [ made ].section != section )
		made--;

	return made;

}

void code::frames_distance ( const coff_object& out, coff_section& into, int32_t symbol ) {

	dwarf_moved ( into.relocations, into.bytes.count ( ), symbol, reaches_kinds_of ( out.machine ).distance );
	coff_push32 ( into.bytes, 4 );

}

void code::frames_end ( coff_section& into, int32_t start ) {

	coff_push_zeros ( into.bytes, ( start - into.bytes.count ( ) ) & 7 );
	dwarf_size ( into, start );

}

void code::frames_moves ( uint16_t machine, const stock::list < encoded_move >& moves, stock::list < uint8_t >& out ) {

	int32_t reached = 0;
	bool based = false;
	bool leaving = false;

	for ( const encoded_move& move : moves ) {

		int32_t step = move.offset - reached;

		if ( step >= 64 ) {

			out.push ( FRAMES_ADVANCE_FAR );
			coff_push32 ( out, static_cast < uint32_t > ( step ) );

		} else if ( step > 0 ) {

			out.push ( static_cast < uint8_t > ( FRAMES_ADVANCE | step ) );

		}

		reached = move.offset;

		if ( move.move == frame_move::LEAVING || move.move == frame_move::LEFT ) {

			leaving = move.move == frame_move::LEAVING;
			out.push ( leaving ? FRAMES_REMEMBER : FRAMES_RECALL );

			continue;

		}

		if ( move.move == frame_move::BASED ) {

			based = true;
			out.push ( FRAMES_MEASURE_FROM );
			out.push ( static_cast < uint8_t > ( frames_register ( machine, move.reg ) ) );

			continue;

		}

		if ( move.move == frame_move::SAVED || move.move == frame_move::RESTORED ) {

			frames_kept ( frames_register ( machine, move.reg ), move.move == frame_move::SAVED ? move.depth : 0, out );

			continue;

		}

		if ( based && leaving ) {

			leaving = false;
			out.push ( FRAMES_MEASURE );
			out.push ( frames_facts_of ( machine ).stack );

		} else {

			out.push ( FRAMES_DEPTH );

		}

		coff_push_natural ( out, static_cast < uint64_t > ( move.depth ) );

		if ( move.move == frame_move::PUSHED ) {

			out.push ( static_cast < uint8_t > ( FRAMES_SAVED | frames_register ( machine, move.reg ) ) );
			coff_push_natural ( out, static_cast < uint64_t > ( move.depth / 8 ) );

		}

		if ( move.move == frame_move::POPPED )
			out.push ( static_cast < uint8_t > ( FRAMES_RESTORED | frames_register ( machine, move.reg ) ) );

	}

}

void code::frames_kept ( int32_t reg, int64_t depth, stock::list < uint8_t >& out ) {

	uint8_t known = depth > 0 ? FRAMES_SAVED : FRAMES_RESTORED;

	if ( reg < 64 ) {

		out.push ( static_cast < uint8_t > ( known | reg ) );

	} else {

		out.push ( depth > 0 ? FRAMES_SAVED_FAR : FRAMES_RESTORED_FAR );
		coff_push_natural ( out, static_cast < uint64_t > ( reg ) );

	}

	if ( depth > 0 )
		coff_push_natural ( out, static_cast < uint64_t > ( depth / 8 ) );

}

void code::frames_start ( frames_writing& w ) {

	const frames_facts& facts = frames_facts_of ( w.out->machine );
	coff_section& out = w.out->sections [ w.section - 1 ];

	coff_push32 ( out.bytes, 0 );
	coff_push32 ( out.bytes, w.loaded ? 0 : FRAMES_UNIT );
	out.bytes.push ( w.loaded ? FRAMES_LOADED_VERSION : FRAMES_NOTE_VERSION );
	dwarf_text ( out.bytes, !w.loaded ? "" : w.handler >= 0 ? "zPLR" : "zR" );

	if ( !w.loaded ) {

		out.bytes.push ( 8 );
		out.bytes.push ( 0 );

	}

	out.bytes.push ( 1 );
	coff_push_signed ( out.bytes, -8 );
	out.bytes.push ( facts.returned );

	if ( w.handler >= 0 ) {

		out.bytes.push ( 7 );
		out.bytes.push ( FRAMES_DISTANCE_HELD );
		frames_distance ( *w.out, out, w.handler );
		out.bytes.push ( FRAMES_DISTANCE );
		out.bytes.push ( FRAMES_DISTANCE );

	} else if ( w.loaded ) {

		out.bytes.push ( 1 );
		out.bytes.push ( FRAMES_DISTANCE );

	}

	out.bytes.push ( FRAMES_MEASURE );
	out.bytes.push ( facts.stack );
	out.bytes.push ( facts.depth );

	if ( facts.depth > 0 ) {

		out.bytes.push ( static_cast < uint8_t > ( FRAMES_SAVED | facts.returned ) );
		out.bytes.push ( 1 );

	}

	frames_end ( out, 0 );

}

void code::frames_function ( frames_writing& w, const generated_function& one, int32_t landings ) {

	coff_section& out = w.out->sections [ w.section - 1 ];
	int32_t start = out.bytes.count ( );

	coff_push32 ( out.bytes, 0 );

	if ( w.loaded ) {

		coff_push32 ( out.bytes, static_cast < uint32_t > ( out.bytes.count ( ) ) );
		frames_distance ( *w.out, out, frames_code ( w, one.symbol ) );
		coff_push32 ( out.bytes, static_cast < uint32_t > ( one.code.bytes.count ( ) ) );
		out.bytes.push ( w.handler >= 0 ? 4 : 0 );

		if ( landings >= 0 )
			frames_distance ( *w.out, out, landings );
		else if ( w.handler >= 0 )
			coff_push32 ( out.bytes, 0 );

	} else {

		dwarf_moved ( out.relocations, out.bytes.count ( ), w.symbol, reaches_kinds_of ( w.out->machine ).section_relative );
		coff_push32 ( out.bytes, 0 );
		dwarf_address ( out, w.out->machine, ( *w.placed ) [ one.symbol ] );
		coff_push64 ( out.bytes, static_cast < uint64_t > ( one.code.bytes.count ( ) ) );

	}

	frames_moves ( w.out->machine, one.code.moves, out.bytes );
	frames_end ( out, start );

}

void code::frames_write ( frames_writing& w, const generated_unit& code, const stock::list < int32_t >& landings ) {

	w.symbol = objects_section_symbol ( *w.out, w.section );
	frames_start ( w );

	for ( int32_t f = 0; f < code.functions.count ( ); f++ )
		frames_function ( w, code.functions [ f ], landings.empty ( ) ? -1 : landings [ f ] );

}

void code::frames_note ( const generated_unit& code, const stock::list < int32_t >& placed, coff_object& out ) {

	frames_writing w;

	w.placed = &placed;
	w.out = &out;
	w.section = dwarf_section ( out, FRAMES_NOTE );
	frames_write ( w, code, { } );

}

int32_t code::frames_landings ( const generated_function& one, const stock::list < int32_t >& placed, coff_object& out ) {

	int32_t owner = out.symbols [ placed [ one.symbol ] ].section;
	uint32_t shared = out.sections [ owner - 1 ].flags & COFF_LINK_COMDAT;
	int32_t section = coff_add_section ( out, FRAMES_LANDINGS, COFF_INITIALIZED | COFF_READ | shared, 4 );
	coff_section& made = out.sections [ section - 1 ];

	made.bytes = one.code.unwind;
	made.size = made.bytes.count ( );

	if ( shared != 0 ) {

		made.pick = COFF_PICK_ASSOCIATIVE;
		made.associate = owner;

	}

	for ( const assembled_relocation& moved : one.code.unwind_relocations )
		dwarf_moved ( made.relocations, moved.offset, placed [ moved.symbol ], reaches_kinds_of ( out.machine ).distance );

	return objects_section_symbol ( out, section );

}

void code::frames_load ( const generated_unit& code, const stock::list < int32_t >& placed, coff_object& out ) {

	frames_writing w;
	stock::list < int32_t > landings;

	if ( code.functions.empty ( ) )
		return;

	w.placed = &placed;
	w.out = &out;
	w.loaded = true;

	for ( const generated_function& one : code.functions ) {

		bool lands = one.code.handler >= 0;

		landings.push ( lands ? frames_landings ( one, placed, out ) : -1 );
		w.handler = lands ? placed [ one.code.handler ] : w.handler;

	}

	w.section = coff_add_section ( out, COFF_FRAMES, COFF_INITIALIZED | COFF_READ, 8 );
	frames_write ( w, code, landings );
	out.sections [ w.section - 1 ].size = out.sections [ w.section - 1 ].bytes.count ( );

}