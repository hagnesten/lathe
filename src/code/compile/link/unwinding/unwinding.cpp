#include "code/compile/link/unwinding/unwinding.h"
#include "code/compile/link/layout/layout.h"
#include "code/compile/link/reaches/reaches.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"

bool code::unwinding_wanted ( const link_state& s ) {

	if ( s.options.system != os::system_kind::LINUX || s.options.processor != os::processor_kind::ARM64 )
		return false;

	if ( !s.shared.empty ( ) )
		return true;

	for ( const link_input* in : s.inputs )
		for ( const coff_section& one : in->object.sections )
			if ( one.name.starts ( ".gcc_except_table" ) )
				return true;

	return false;

}

int32_t code::unwinding_relocation ( const coff_section& frames, int64_t from, int64_t end, int64_t exact ) {

	for ( int32_t i = 0; i < frames.relocations.count ( ); i++ ) {

		int64_t at = frames.relocations [ i ].offset;

		if ( at >= from && at < end && ( exact < 0 || at == exact ) )
			return i;

	}

	return -1;

}

bool code::unwinding_read ( link_state& s, int32_t input ) {

	link_input& in = *s.inputs [ input ];

	for ( int32_t k = 0; k < in.object.sections.count ( ); k++ ) {

		const coff_section& frames = in.object.sections [ k ];
		int64_t size = frames.bytes.count ( );
		int32_t next = 0;

		if ( frames.name != COFF_FRAMES )
			continue;

		for ( int64_t at = 0; at + 8 <= size; ) {

			int64_t length = coff_get32 ( frames.bytes.data ( ) + at );
			int64_t back = coff_get32 ( frames.bytes.data ( ) + at + 4 );
			int64_t end = at + 4 + length;

			if ( length == 0 ) {

				at += 4;

				continue;

			}

			if ( length < 4 || end > size || back > at + 4 )
				return false;

			while ( next < frames.relocations.count ( ) && frames.relocations [ next ].offset < at )
				next++;

			int32_t begins = back != 0 && next < frames.relocations.count ( ) && frames.relocations [ next ].offset == at + UNWINDING_BEGIN ? next : back != 0 ? unwinding_relocation ( frames, at, end, at + UNWINDING_BEGIN ) : -1;

			if ( begins >= 0 ) {

				const coff_symbol& named = in.object.symbols [ frames.relocations [ begins ].symbol ];

				if ( named.section > 0 && in.kept [ named.section - 1 ] != 0 ) {

					link_frame& made = s.frames.emplace ( );

					made.input = input;
					made.section = k;
					made.covers = named.section - 1;
					made.shared_at = at + 4 - back;
					made.at = at;
					made.size = end - at;
					made.begins = begins;

					for ( int32_t i = begins + 1; i < frames.relocations.count ( ) && frames.relocations [ i ].offset < end; i++ ) {

						const coff_symbol& used = in.object.symbols [ frames.relocations [ i ].symbol ];

						if ( used.section > 0 && in.globals [ frames.relocations [ i ].symbol ] < 0 )
							in.followers [ made.covers ].push ( used.section - 1 );

					}

				}

			}

			if ( back == 0 ) {

				int32_t person = unwinding_relocation ( frames, at, end, -1 );

				if ( person >= 0 ) {

					int32_t g = in.globals [ frames.relocations [ person ].symbol ];
					int32_t section = in.object.symbols [ frames.relocations [ person ].symbol ].section;

					if ( g >= 0 )
						s.globals [ g ].wanted = true;
					else if ( section > 0 )
						s.unwound_by.push ( static_cast < int64_t > ( input ) << 32 | ( section - 1 ) );

				}

			}

			at = end;

		}

	}

	return true;

}

void code::unwinding_find ( link_state& s ) {

	if ( !unwinding_wanted ( s ) )
		return;

	for ( int32_t i = 0; i < s.inputs.count ( ); i++ )
		if ( !unwinding_read ( s, i ) )
			link_problem ( s, stock::writer ( ).add ( s.inputs [ i ]->from ).add ( ": the unwind tables are damaged" ) );

}

void code::unwinding_sizes ( link_state& s ) {

	int64_t size = 0;
	int64_t count = 0;
	int32_t last_input = -1;
	int32_t last_section = -1;
	stock::table < int64_t, int64_t > placed;

	for ( link_frame& one : s.frames ) {

		if ( s.inputs [ one.input ]->pieces [ one.covers ] < 0 )
			continue;

		if ( one.input != last_input || one.section != last_section )
			placed.clear ( );

		last_input = one.input;
		last_section = one.section;

		const int64_t* known = placed.find ( one.shared_at );

		if ( !known ) {

			one.first = true;
			one.shared_to = size;
			placed.set ( one.shared_at, size );
			size += 4 + coff_get32 ( s.inputs [ one.input ]->object.sections [ one.section ].bytes.data ( ) + one.shared_at );

		} else {

			one.shared_to = *known;

		}

		one.to = size;
		size += one.size;
		count++;

	}

	if ( count == 0 )
		return;

	layout_made_piece ( s, LINK_MADE_FRAMES, LINK_OUT_READ_ONLY, 2, size + 4, 8, false );
	layout_made_piece ( s, LINK_MADE_FRAMES_TABLE, LINK_OUT_READ_ONLY, 2, UNWINDING_TABLE_HEADER + count * UNWINDING_TABLE_ENTRY, 4, false );

}

void code::unwinding_copy ( link_state& s, const link_frame& one, int64_t from, int64_t size, int64_t to ) {

	const link_input& in = *s.inputs [ one.input ];
	const coff_section& frames = in.object.sections [ one.section ];
	uint8_t* bytes = layout_bytes_at ( s, to, size );

	stock::bytes_copy ( bytes, frames.bytes.data ( ) + from, size );

	for ( const coff_relocation& moved : frames.relocations ) {

		int64_t target = 0;
		bool absolute = false;
		int64_t inside = moved.offset - from;

		if ( inside < 0 || inside >= size || moved.kind == COFF_NOTHING )
			continue;

		if ( !layout_address ( s, one.input, moved.symbol, target, absolute, 0 ) || reaches_apply ( s, moved, bytes + inside, to + inside, target, absolute ) != layout_reach::DONE )
			link_problem ( s, stock::writer ( ).add ( in.from ).add ( ": the unwind tables refer to " ).add ( in.object.symbols [ moved.symbol ].name ).add ( ", which they do not reach" ) );

	}

}

void code::unwinding_write ( link_state& s ) {

	if ( s.made [ LINK_MADE_FRAMES ] < 0 )
		return;

	int64_t start = s.pieces [ s.made [ LINK_MADE_FRAMES ] ].rva;
	int64_t table = s.pieces [ s.made [ LINK_MADE_FRAMES_TABLE ] ].rva;
	stock::list < unwinding_place > places;

	for ( const link_frame& one : s.frames ) {

		const link_input& in = *s.inputs [ one.input ];

		if ( in.pieces [ one.covers ] < 0 )
			continue;

		const coff_section& frames = in.object.sections [ one.section ];

		if ( one.first )
			unwinding_copy ( s, one, one.shared_at, 4 + coff_get32 ( frames.bytes.data ( ) + one.shared_at ), start + one.shared_to );

		unwinding_copy ( s, one, one.at, one.size, start + one.to );

		uint8_t* at = layout_bytes_at ( s, start + one.to, one.size );
		unwinding_place& made = places.emplace ( );

		coff_put32 ( at + 4, static_cast < uint32_t > ( one.to + 4 - one.shared_to ) );
		made.at = start + one.to;
		made.begin = made.at + UNWINDING_BEGIN + static_cast < int32_t > ( coff_get32 ( at + UNWINDING_BEGIN ) );

	}

	stock::sort_stable ( places, [ ] ( const unwinding_place& a, const unwinding_place& b ) {

		return a.begin < b.begin;

	} );

	uint8_t* header = layout_bytes_at ( s, table, UNWINDING_TABLE_HEADER + places.count ( ) * UNWINDING_TABLE_ENTRY );

	coff_put32 ( header, UNWINDING_FORMS );
	coff_put32 ( header + 4, static_cast < uint32_t > ( start - ( table + 4 ) ) );
	coff_put32 ( header + 8, static_cast < uint32_t > ( places.count ( ) ) );

	for ( int32_t i = 0; i < places.count ( ); i++ ) {

		coff_put32 ( header + UNWINDING_TABLE_HEADER + i * UNWINDING_TABLE_ENTRY, static_cast < uint32_t > ( places [ i ].begin - table ) );
		coff_put32 ( header + UNWINDING_TABLE_HEADER + i * UNWINDING_TABLE_ENTRY + 4, static_cast < uint32_t > ( places [ i ].at - table ) );

	}

}