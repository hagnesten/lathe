#include "code/compile/link/notes/notes.h"
#include "code/compile/link/reaches/reaches.h"
#include "code/compile/link/layout/layout.h"

void code::notes_place ( const link_input& from, stock::list < link_note >& out, stock::list < note_place >& places ) {

	places.resize ( from.object.sections.count ( ) );

	for ( int32_t k = 0; k < from.object.sections.count ( ); k++ ) {

		const coff_section& one = from.object.sections [ k ];
		int32_t note = 0;

		if ( !coff_is_note ( one ) || from.kept [ k ] == 0 )
			continue;

		while ( note < out.count ( ) && out [ note ].name != one.name )
			note++;

		if ( note == out.count ( ) )
			out.emplace ( ).name = one.name;

		stock::list < uint8_t >& bytes = out [ note ].bytes;

		coff_push_zeros ( bytes, layout_align ( bytes.count ( ), coff_alignment ( one.flags ) ) - bytes.count ( ) );
		places [ k ] = { note, bytes.count ( ) };
		bytes.add ( one.bytes.data ( ), one.bytes.count ( ) );

	}

}

void code::notes_relocate ( const link_state& s, int32_t input, const stock::list < note_place >& places, stock::list < link_note >& out ) {

	const link_input& in = *s.inputs [ input ];
	const reaches_kinds& kinds = reaches_kinds_of ( in.object.machine );

	for ( int32_t k = 0; k < places.count ( ); k++ ) {

		if ( places [ k ].note < 0 )
			continue;

		uint8_t* bytes = out [ places [ k ].note ].bytes.data ( ) + places [ k ].offset;

		for ( const coff_relocation& moved : in.object.sections [ k ].relocations ) {

			const coff_symbol& named = in.object.symbols [ moved.symbol ];
			uint8_t* at = bytes + moved.offset;
			bool elsewhere = named.section <= 0;
			bool noted = !elsewhere && places [ named.section - 1 ].note >= 0;
			bool absolute = false;
			int64_t target = 0;

			if ( moved.kind == kinds.section_relative && noted )
				coff_put32 ( at, static_cast < uint32_t > ( coff_get32 ( at ) + named.value + places [ named.section - 1 ].offset ) );
			else if ( moved.kind == kinds.address && ( elsewhere || in.pieces [ named.section - 1 ] >= 0 ) && layout_address ( s, input, moved.symbol, target, absolute, 0 ) )
				coff_put64 ( at, coff_get64 ( at ) + static_cast < uint64_t > ( target ) + ( absolute ? 0 : s.base ) );
			else if ( moved.kind == kinds.address )
				coff_put64 ( at, 0 );

		}

	}

}

void code::notes_gather ( const link_state& s, stock::list < link_note >& out ) {

	stock::list < stock::list < note_place > > places;

	places.resize ( s.inputs.count ( ) );

	for ( int32_t i = 0; i < s.inputs.count ( ); i++ )
		notes_place ( *s.inputs [ i ], out, places [ i ] );

	for ( int32_t i = 0; i < s.inputs.count ( ); i++ )
		notes_relocate ( s, i, places [ i ], out );

}