#include "code/compile/link/layout/layout.h"
#include "code/compile/link/arm64/arm_reaches/arm_reaches.h"
#include "code/compile/link/pdb/database/database.h"
#include "code/compile/link/reaches/reaches.h"
#include "code/compile/link/unwinding/unwinding.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

int64_t code::layout_align ( int64_t value, int64_t align ) {

	return align <= 1 ? value : ( value + align - 1 ) / align * align;

}

int64_t code::layout_page ( const link_state& s ) {

	return link_is_arm_linux ( s ) ? LINK_LARGE_PAGE : LINK_SECTION_ALIGN;

}

int64_t code::layout_next ( const link_state& s, int64_t rva, int64_t file_at ) {

	int64_t page = layout_page ( s );

	return layout_align ( rva, page ) + file_at % page;

}

int32_t code::layout_output_of ( const coff_section& one ) {

	if ( one.flags & ( COFF_LINK_REMOVE | COFF_LINK_INFO ) )
		return -1;

	const char* dropped [ 9 ] = { COFF_NOTES, ".llvm_addrsig", ".llvm.", ".gfids", ".giats", ".gljmp", ".gehcont", ".sxdata", ".voltbl" };

	for ( const char* name : dropped )
		if ( one.name.starts ( name ) )
			return -1;

	if ( one.name.starts ( ".pdata" ) )
		return LINK_OUT_EXCEPTIONS;

	if ( one.name.starts ( ".tls" ) )
		return LINK_OUT_TLS;

	if ( one.name == ".fptable" )
		return LINK_OUT_LOCKED;

	if ( one.flags & ( COFF_CODE | COFF_EXECUTE ) )
		return LINK_OUT_TEXT;

	if ( one.flags & COFF_WRITE )
		return LINK_OUT_DATA;

	return LINK_OUT_READ_ONLY;

}

int32_t code::layout_made_piece ( link_state& s, int32_t made, int32_t output, int32_t priority, int64_t size, int32_t align, bool zero ) {

	link_piece& piece = s.pieces.emplace ( );

	piece.made = made;
	piece.output = output;
	piece.priority = priority;
	piece.size = size;
	piece.align = align;
	piece.zero = zero;
	piece.sequence = s.pieces.count ( ) - 1;

	if ( made >= 0 && made < LINK_MADE_COUNT )
		s.made [ made ] = s.pieces.count ( ) - 1;

	return s.pieces.count ( ) - 1;

}

void code::layout_live ( link_state& s ) {

	stock::list < int64_t > work;

	auto mark = [ & ] ( int32_t input, int32_t section ) {

		link_input& in = *s.inputs [ input ];

		if ( section < 0 || section >= in.kept.count ( ) || in.kept [ section ] != 1 )
			return;

		in.kept [ section ] = 2;
		work.push ( static_cast < int64_t > ( input ) << 32 | section );

	};

	auto mark_global = [ & ] ( int32_t g ) {

		for ( int32_t step = 0; g >= 0 && step < LINK_MOST_WEAK_STEPS; step++ ) {

			const link_global& one = s.globals [ g ];

			if ( one.input >= 0 ) {

				mark ( one.input, s.inputs [ one.input ]->object.symbols [ one.symbol ].section - 1 );

				return;

			}

			if ( link_defined ( one ) || one.weak_input < 0 )
				return;

			int32_t next = s.inputs [ one.weak_input ]->globals [ one.weak_symbol ];

			if ( next < 0 ) {

				mark ( one.weak_input, s.inputs [ one.weak_input ]->object.symbols [ one.weak_symbol ].section - 1 );

				return;

			}

			g = next;

		}

	};

	for ( int32_t i = 0; i < s.inputs.count ( ); i++ ) {

		link_input& in = *s.inputs [ i ];

		for ( int32_t k = 0; k < in.kept.count ( ); k++ )
			if ( in.kept [ k ] == 1 && !coff_is_note ( in.object.sections [ k ] ) && ( !s.options.collect || ( in.object.sections [ k ].flags & COFF_LINK_COMDAT ) == 0 ) )
				mark ( i, k );

	}

	for ( int32_t g = 0; g < s.globals.count ( ); g++ )
		if ( s.globals [ g ].wanted || s.globals [ g ].name == LINK_CONFIG_SYMBOL || s.globals [ g ].name == LINK_TLS_SYMBOL )
			mark_global ( g );

	for ( int64_t one : s.unwound_by )
		mark ( static_cast < int32_t > ( one >> 32 ), static_cast < int32_t > ( one & 0xFFFFFFFF ) );

	while ( !work.empty ( ) ) {

		int64_t top = work.back ( );

		work.pop ( );

		int32_t input = static_cast < int32_t > ( top >> 32 );
		int32_t section = static_cast < int32_t > ( top & 0xFFFFFFFF );
		link_input& in = *s.inputs [ input ];

		for ( const coff_relocation& moved : in.object.sections [ section ].relocations ) {

			int32_t g = in.globals [ moved.symbol ];

			if ( g >= 0 ) {

				mark_global ( g );

				continue;

			}

			const coff_symbol& target = in.object.symbols [ moved.symbol ];

			if ( target.section > 0 )
				mark ( input, target.section - 1 );

			if ( target.storage == COFF_STORAGE_WEAK_EXTERNAL && target.fallback >= 0 && in.object.symbols [ target.fallback ].section > 0 )
				mark ( input, in.object.symbols [ target.fallback ].section - 1 );

		}

		for ( int32_t follower : in.followers [ section ] )
			mark ( input, follower );

	}

}

void code::layout_pieces ( link_state& s ) {

	for ( int32_t i = 0; i < s.inputs.count ( ); i++ ) {

		link_input& in = *s.inputs [ i ];

		for ( int32_t k = 0; k < in.object.sections.count ( ); k++ ) {

			const coff_section& one = in.object.sections [ k ];
			int32_t output = in.kept [ k ] == 2 ? layout_output_of ( one ) : -1;

			if ( output < 0 )
				continue;

			link_piece& piece = s.pieces.emplace ( );

			piece.input = i;
			piece.section = k;
			piece.output = output;
			piece.order = one.name;
			piece.size = one.size;
			piece.align = coff_alignment ( one.flags );
			piece.zero = ( one.flags & COFF_UNINITIALIZED ) != 0;
			piece.sequence = s.pieces.count ( ) - 1;
			in.pieces [ k ] = s.pieces.count ( ) - 1;

		}

	}

	for ( int32_t g = 0; g < s.globals.count ( ); g++ ) {

		link_global& one = s.globals [ g ];

		if ( link_defined ( one ) || one.common <= 0 )
			continue;

		int32_t align = 1;

		while ( align < 16 && align < one.common )
			align *= 2;

		one.piece = layout_made_piece ( s, LINK_MADE_COMMON, LINK_OUT_DATA, 1, one.common, align, true );

	}

	const int32_t* cookie = s.named.find ( stock::text ( LINK_COOKIE_SYMBOL ) );

	if ( cookie && !link_defined ( s.globals [ *cookie ] ) && ( s.globals [ *cookie ].user >= 0 || s.globals [ *cookie ].wanted ) ) {

		s.globals [ *cookie ].piece = layout_made_piece ( s, LINK_MADE_COOKIE, LINK_OUT_DATA, 0, 8, 8, false );

		int32_t config = link_global_of ( s, stock::text ( LINK_CONFIG_SYMBOL ) );

		if ( !link_defined ( s.globals [ config ] ) )
			s.globals [ config ].piece = layout_made_piece ( s, LINK_MADE_CONFIG, LINK_OUT_READ_ONLY, 2, LINK_CONFIG_SIZE, 8, false );

	}

	if ( !s.imports.empty ( ) )
		layout_import_sizes ( s );

	if ( s.options.notes )
		layout_made_piece ( s, LINK_MADE_NOTES, LINK_OUT_READ_ONLY, 2, database_entry_size ( s.options.notes_path ), 8, false );

	if ( !s.exports.empty ( ) )
		layout_export_sizes ( s );

	if ( !s.frames.empty ( ) )
		unwinding_sizes ( s );

}

void code::layout_import_sizes ( link_state& s ) {

	int64_t addresses = 0;
	int64_t tables = ( s.libraries.count ( ) + 1 ) * 20;
	int64_t thunks = 0;

	for ( link_library& library : s.libraries ) {

		library.addresses = addresses;

		for ( int32_t index : library.imports ) {

			s.imports [ index ].slot = addresses;
			addresses += 8;

		}

		addresses += 8;

	}

	for ( link_library& library : s.libraries ) {

		library.lookup = tables;
		tables += ( library.imports.count ( ) + 1 ) * 8;

	}

	for ( link_library& library : s.libraries ) {

		for ( int32_t index : library.imports ) {

			link_import& one = s.imports [ index ];

			if ( one.by_ordinal )
				continue;

			one.name_at = tables;
			tables = layout_align ( tables + 2 + one.name.size ( ) + 1, 2 );

		}

	}

	for ( link_library& library : s.libraries ) {

		library.name_at = tables;
		tables += library.name.size ( ) + 1;

	}

	for ( link_import& one : s.imports ) {

		if ( !one.code )
			continue;

		one.thunk = thunks;
		thunks += reaches_thunk_size ( s );

	}

	layout_made_piece ( s, LINK_MADE_ADDRESSES, LINK_OUT_READ_ONLY, 0, addresses, 8, false );
	layout_made_piece ( s, LINK_MADE_IMPORTS, LINK_OUT_READ_ONLY, 2, tables, 8, false );

	if ( thunks > 0 )
		layout_made_piece ( s, LINK_MADE_THUNKS, LINK_OUT_TEXT, 2, thunks, 16, false );

}

void code::layout_export_sizes ( link_state& s ) {

	stock::sort_stable ( s.exports, [ ] ( const link_export& a, const link_export& b ) {

		return a.name < b.name;

	} );

	stock::list < uint8_t > used;
	int32_t next = 1;
	int32_t highest = 0;
	int32_t lowest = 65536;
	int64_t size = 40;
	int32_t names = 0;
	stock::text dll = s.options.output.empty ( ) ? stock::text ( "image.dll" ) : stock::path_name ( s.options.output );

	used.fill ( 65536, 0 );

	for ( link_export& one : s.exports ) {

		const int32_t* found = s.named.find ( one.target );

		if ( !found || !link_defined ( s.globals [ *found ] ) ) {

			link_problem ( s, stock::writer ( ).add ( "cannot export " ).add ( one.name ).add ( ": " ).add ( one.target ).add ( " is not defined" ) );

			continue;

		}

		one.global = *found;

		if ( one.ordinal > 0 ) {

			if ( used [ one.ordinal ] )
				link_problem ( s, stock::writer ( ).add ( "two exports ask for ordinal " ).number ( one.ordinal ) );

			used [ one.ordinal ] = 1;

		}

	}

	for ( link_export& one : s.exports ) {

		if ( one.global < 0 )
			continue;

		if ( one.ordinal == 0 ) {

			while ( next < 65535 && used [ next ] )
				next++;

			one.ordinal = next;
			used [ next ] = 1;

		}

		highest = one.ordinal > highest ? one.ordinal : highest;
		lowest = one.ordinal < lowest ? one.ordinal : lowest;

		if ( !one.nameless )
			names++;

	}

	if ( highest == 0 || s.options.system == os::system_kind::LINUX )
		return;

	size += ( highest - lowest + 1 ) * 4 + names * 6;
	size += dll.size ( ) + 1;

	for ( link_export& one : s.exports ) {

		if ( one.global < 0 || one.nameless )
			continue;

		one.name_at = size;
		size += one.name.size ( ) + 1;

	}

	int32_t piece = layout_made_piece ( s, LINK_MADE_EXPORTS, LINK_OUT_READ_ONLY, 2, size, 4, false );

	s.pieces [ piece ].sequence = piece;

}

void code::layout_place ( link_state& s ) {

	const char* names [ LINK_OUT_COUNT ] = { ".text", ".rdata", ".data", ".pdata", ".tls", ".fptable", ".reloc" };
	const uint32_t flags [ LINK_OUT_COUNT ] = {
		COFF_CODE | COFF_EXECUTE | COFF_READ,
		COFF_INITIALIZED | COFF_READ,
		COFF_INITIALIZED | COFF_READ | COFF_WRITE,
		COFF_INITIALIZED | COFF_READ,
		COFF_INITIALIZED | COFF_READ | COFF_WRITE,
		COFF_INITIALIZED | COFF_READ | COFF_WRITE,
		COFF_INITIALIZED | COFF_READ | COFF_DISCARDABLE
	};
	int32_t present = 0;

	for ( int32_t o = 0; o < LINK_OUT_COUNT; o++ ) {

		s.outputs [ o ].name = stock::text ( names [ o ] );
		s.outputs [ o ].flags = flags [ o ];
		s.outputs [ o ].pieces.clear ( );

	}

	for ( int32_t p = 0; p < s.pieces.count ( ); p++ )
		s.outputs [ s.pieces [ p ].output ].pieces.push ( p );

	for ( int32_t o = 0; o < LINK_OUT_RELOCATIONS; o++ )
		if ( !s.outputs [ o ].pieces.empty ( ) )
			present++;

	if ( s.options.dynamic_base )
		present++;

	s.headers = layout_align ( 0x80 + 4 + 20 + 240 + present * 40, LINK_FILE_ALIGN );

	int64_t file_at = LINK_SECTION_ALIGN;
	int64_t rva = layout_next ( s, layout_align ( s.headers, LINK_SECTION_ALIGN ), s.options.system == os::system_kind::LINUX ? file_at : 0 );
	int32_t number = 1;

	for ( int32_t o = 0; o < LINK_OUT_RELOCATIONS; o++ ) {

		link_output& out = s.outputs [ o ];

		if ( out.pieces.empty ( ) )
			continue;

		const link_state& state = s;

		stock::sort_stable ( out.pieces, [ & ] ( int32_t a, int32_t b ) {

			const link_piece& x = state.pieces [ a ];
			const link_piece& y = state.pieces [ b ];

			if ( x.zero != y.zero )
				return !x.zero;

			if ( x.priority != y.priority )
				return x.priority < y.priority;

			if ( x.order != y.order )
				return x.order < y.order;

			return x.sequence < y.sequence;

		} );

		int64_t offset = 0;
		int64_t filled = 0;

		for ( int32_t p : out.pieces ) {

			link_piece& piece = s.pieces [ p ];

			offset = layout_align ( offset, piece.align );
			piece.rva = rva + offset;
			offset += piece.size;

			if ( !piece.zero )
				filled = offset;

		}

		out.rva = rva;
		out.virtual_size = offset;
		out.raw_size = layout_align ( filled, LINK_FILE_ALIGN );
		out.number = number++;
		out.bytes.clear ( );
		out.bytes.fill ( static_cast < int32_t > ( filled ), o == LINK_OUT_TEXT ? 0xCC : 0 );
		file_at = layout_align ( file_at + filled, LINK_SECTION_ALIGN );
		rva = layout_next ( s, rva + ( offset > 0 ? offset : 1 ), file_at );

	}

	s.outputs [ LINK_OUT_RELOCATIONS ].rva = rva;
	s.outputs [ LINK_OUT_RELOCATIONS ].number = number;
	s.image_size = rva;

	if ( rva > LINK_MOST_IMAGE )
		link_problem ( s, stock::writer ( ).add ( "the image would be " ).bytes ( rva ).add ( ", more than the 2 GB an image may hold" ) );

}

void code::layout_fill ( link_state& s ) {

	for ( const link_piece& piece : s.pieces ) {

		if ( piece.input < 0 || piece.zero )
			continue;

		const coff_section& one = s.inputs [ piece.input ]->object.sections [ piece.section ];
		uint8_t* at = layout_bytes_at ( s, piece.rva, piece.size );

		if ( !at )
			continue;

		stock::bytes_fill ( at, 0, piece.size );
		stock::bytes_copy ( at, one.bytes.data ( ), one.bytes.count ( ) < piece.size ? one.bytes.count ( ) : piece.size );

	}

}

int32_t code::layout_output_at ( const link_state& s, int64_t rva ) {

	for ( int32_t o = 0; o < LINK_OUT_COUNT; o++ ) {

		const link_output& out = s.outputs [ o ];

		if ( ( !out.pieces.empty ( ) || !out.bytes.empty ( ) ) && rva >= out.rva && rva < out.rva + ( out.virtual_size > 0 ? out.virtual_size : 1 ) )
			return o;

	}

	return -1;

}

uint8_t* code::layout_bytes_at ( link_state& s, int64_t rva, int64_t size ) {

	int32_t o = layout_output_at ( s, rva );

	if ( o < 0 )
		return nullptr;

	link_output& out = s.outputs [ o ];
	int64_t offset = rva - out.rva;

	if ( offset < 0 || offset + size > out.bytes.count ( ) )
		return nullptr;

	return out.bytes.data ( ) + offset;

}

bool code::layout_global_address ( const link_state& s, int32_t global, int64_t& rva, bool& absolute, int32_t depth ) {

	if ( global < 0 || depth > LINK_MOST_WEAK_STEPS )
		return false;

	const link_global& one = s.globals [ global ];

	absolute = false;

	if ( one.input >= 0 )
		return layout_address ( s, one.input, one.symbol, rva, absolute, depth + 1 );

	if ( one.import >= 0 ) {

		const link_import& imported = s.imports [ one.import ];
		int32_t piece = one.thunk ? s.made [ LINK_MADE_THUNKS ] : s.made [ LINK_MADE_ADDRESSES ];

		if ( piece < 0 || ( one.thunk && imported.thunk < 0 ) )
			return false;

		rva = s.pieces [ piece ].rva + ( one.thunk ? imported.thunk : imported.slot );

		return true;

	}

	if ( one.piece >= 0 ) {

		rva = s.pieces [ one.piece ].rva + one.offset;

		return true;

	}

	if ( one.absolute ) {

		rva = one.value;
		absolute = true;

		return true;

	}

	if ( one.image_base ) {

		rva = 0;

		return true;

	}

	if ( one.weak_input >= 0 )
		return layout_address ( s, one.weak_input, one.weak_symbol, rva, absolute, depth + 1 );

	return false;

}

int32_t code::layout_import ( const link_state& s, int32_t input, int32_t symbol ) {

	int32_t g = s.inputs [ input ]->globals [ symbol ];

	for ( int32_t step = 0; g >= 0 && step < LINK_MOST_WEAK_STEPS; step++ ) {

		const link_global& one = s.globals [ g ];

		if ( one.input >= 0 || one.name.starts ( "__imp_" ) )
			return -1;

		if ( one.import >= 0 || one.weak_input < 0 )
			return one.import;

		g = s.inputs [ one.weak_input ]->globals [ one.weak_symbol ];

	}

	return -1;

}

bool code::layout_address ( const link_state& s, int32_t input, int32_t symbol, int64_t& rva, bool& absolute, int32_t depth ) {

	if ( depth > LINK_MOST_WEAK_STEPS )
		return false;

	const link_input& in = *s.inputs [ input ];
	const coff_symbol& one = in.object.symbols [ symbol ];
	int32_t g = in.globals [ symbol ];

	absolute = false;

	if ( g >= 0 && !( s.globals [ g ].input == input && s.globals [ g ].symbol == symbol ) )
		return layout_global_address ( s, g, rva, absolute, depth + 1 );

	if ( one.section > 0 ) {

		int32_t piece = in.pieces [ one.section - 1 ];

		if ( piece < 0 )
			return false;

		rva = s.pieces [ piece ].rva + one.value;

		return true;

	}

	if ( one.section == COFF_ABSOLUTE ) {

		rva = one.value;
		absolute = true;

		return true;

	}

	if ( one.storage == COFF_STORAGE_WEAK_EXTERNAL && one.fallback >= 0 )
		return layout_address ( s, input, one.fallback, rva, absolute, depth + 1 );

	return false;

}

bool code::layout_relocate ( link_state& s ) {

	for ( const link_piece& piece : s.pieces ) {

		if ( piece.input < 0 || piece.zero )
			continue;

		const link_input& in = *s.inputs [ piece.input ];
		const coff_section& one = in.object.sections [ piece.section ];
		uint8_t* bytes = layout_bytes_at ( s, piece.rva, piece.size );

		if ( !bytes )
			continue;

		for ( const coff_relocation& moved : one.relocations ) {

			if ( moved.kind == COFF_NOTHING )
				continue;

			int64_t target = 0;
			bool absolute = false;
			uint8_t* at = bytes + moved.offset;
			int64_t place = piece.rva + moved.offset;
			const coff_symbol& named = in.object.symbols [ moved.symbol ];

			if ( !layout_address ( s, piece.input, moved.symbol, target, absolute, 0 ) ) {

				link_problem ( s, stock::writer ( ).add ( in.from ).add ( ": section " ).add ( one.name ).add ( " refers to " ).add ( named.name ).add ( ", which is not in the image" ) );

				continue;

			}

			int32_t import = link_is_arm_linux ( s ) ? layout_import ( s, piece.input, moved.symbol ) : -1;
			layout_reach reach = import >= 0 ? arm_reaches_import ( s, moved, at, place, target, import ) : reaches_apply ( s, moved, at, place, target, absolute );

			if ( reach == layout_reach::TOO_FAR )
				link_problem ( s, stock::writer ( ).add ( in.from ).add ( ": the reference to " ).add ( named.name ).add ( " in " ).add ( one.name ).add ( " does not fit its relocation" ) );
			else if ( reach == layout_reach::OUTSIDE )
				link_problem ( s, stock::writer ( ).add ( in.from ).add ( ": " ).add ( one.name ).add ( " reaches " ).add ( named.name ).add ( " of a shared library directly; build the object with -fPIE" ) );
			else if ( reach == layout_reach::UNKNOWN )
				link_problem ( s, stock::writer ( ).add ( in.from ).add ( ": section " ).add ( one.name ).add ( " uses relocation kind " ).number ( moved.kind ).add ( ", which this linker does not apply" ) );

		}

	}

	return s.errors == 0;

}

void code::layout_write_imports ( link_state& s ) {

	if ( s.imports.empty ( ) )
		return;

	int64_t addresses = s.pieces [ s.made [ LINK_MADE_ADDRESSES ] ].rva;
	int64_t tables = s.pieces [ s.made [ LINK_MADE_IMPORTS ] ].rva;

	for ( int32_t l = 0; l < s.libraries.count ( ); l++ ) {

		const link_library& library = s.libraries [ l ];
		uint8_t* descriptor = layout_bytes_at ( s, tables + l * 20, 20 );
		uint8_t* name = layout_bytes_at ( s, tables + library.name_at, library.name.size ( ) + 1 );

		if ( !descriptor || !name )
			continue;

		coff_put32 ( descriptor, static_cast < uint32_t > ( tables + library.lookup ) );
		coff_put32 ( descriptor + 12, static_cast < uint32_t > ( tables + library.name_at ) );
		coff_put32 ( descriptor + 16, static_cast < uint32_t > ( addresses + library.addresses ) );
		stock::bytes_copy ( name, library.name.get ( ), library.name.size ( ) );

		for ( int32_t j = 0; j < library.imports.count ( ); j++ ) {

			const link_import& one = s.imports [ library.imports [ j ] ];
			uint64_t value = one.by_ordinal ? 0x8000000000000000ull | one.hint : static_cast < uint64_t > ( tables + one.name_at );
			uint8_t* slot = layout_bytes_at ( s, addresses + library.addresses + j * 8, 8 );
			uint8_t* lookup = layout_bytes_at ( s, tables + library.lookup + j * 8, 8 );

			if ( slot )
				coff_put64 ( slot, value );

			if ( lookup )
				coff_put64 ( lookup, value );

			if ( one.by_ordinal )
				continue;

			uint8_t* hint = layout_bytes_at ( s, tables + one.name_at, 2 + one.name.size ( ) + 1 );

			if ( hint ) {

				coff_put16 ( hint, one.hint );
				stock::bytes_copy ( hint + 2, one.name.get ( ), one.name.size ( ) );

			}

		}

	}

	if ( s.made [ LINK_MADE_THUNKS ] >= 0 ) {

		int64_t thunks = s.pieces [ s.made [ LINK_MADE_THUNKS ] ].rva;
		int64_t size = reaches_thunk_size ( s );

		for ( const link_import& one : s.imports ) {

			if ( one.thunk < 0 )
				continue;

			uint8_t* at = layout_bytes_at ( s, thunks + one.thunk, size );

			if ( !at )
				continue;

			reaches_thunk ( s, at, thunks + one.thunk, addresses + one.slot );

		}

	}

	s.directories [ LINK_DIRECTORY_IMPORT * 2 ] = tables;
	s.directories [ LINK_DIRECTORY_IMPORT * 2 + 1 ] = ( s.libraries.count ( ) + 1 ) * 20;
	s.directories [ LINK_DIRECTORY_ADDRESSES * 2 ] = addresses;
	s.directories [ LINK_DIRECTORY_ADDRESSES * 2 + 1 ] = s.pieces [ s.made [ LINK_MADE_ADDRESSES ] ].size;

}

void code::layout_write_exports ( link_state& s ) {

	if ( s.made [ LINK_MADE_EXPORTS ] < 0 )
		return;

	const link_piece& piece = s.pieces [ s.made [ LINK_MADE_EXPORTS ] ];
	uint8_t* table = layout_bytes_at ( s, piece.rva, piece.size );
	int32_t lowest = 65536;
	int32_t highest = 0;
	int32_t names = 0;
	stock::text dll = s.options.output.empty ( ) ? stock::text ( "image.dll" ) : stock::path_name ( s.options.output );

	if ( !table )
		return;

	for ( const link_export& one : s.exports ) {

		if ( one.global < 0 )
			continue;

		lowest = one.ordinal < lowest ? one.ordinal : lowest;
		highest = one.ordinal > highest ? one.ordinal : highest;
		names += one.nameless ? 0 : 1;

	}

	int64_t functions = 40;
	int64_t pointers = functions + ( highest - lowest + 1 ) * 4;
	int64_t ordinals = pointers + names * 4;
	int64_t dll_at = ordinals + names * 2;

	coff_put32 ( table + 12, static_cast < uint32_t > ( piece.rva + dll_at ) );
	coff_put32 ( table + 16, static_cast < uint32_t > ( lowest ) );
	coff_put32 ( table + 20, static_cast < uint32_t > ( highest - lowest + 1 ) );
	coff_put32 ( table + 24, static_cast < uint32_t > ( names ) );
	coff_put32 ( table + 28, static_cast < uint32_t > ( piece.rva + functions ) );
	coff_put32 ( table + 32, static_cast < uint32_t > ( piece.rva + pointers ) );
	coff_put32 ( table + 36, static_cast < uint32_t > ( piece.rva + ordinals ) );
	stock::bytes_copy ( table + dll_at, dll.get ( ), dll.size ( ) );

	int32_t named = 0;

	for ( const link_export& one : s.exports ) {

		if ( one.global < 0 )
			continue;

		int64_t target = 0;
		bool absolute = false;

		if ( !layout_global_address ( s, one.global, target, absolute, 0 ) ) {

			link_problem ( s, stock::writer ( ).add ( "cannot export " ).add ( one.name ).add ( ": it is not in the image" ) );

			continue;

		}

		coff_put32 ( table + functions + ( one.ordinal - lowest ) * 4, static_cast < uint32_t > ( target ) );

		if ( one.nameless )
			continue;

		coff_put32 ( table + pointers + named * 4, static_cast < uint32_t > ( piece.rva + one.name_at ) );
		coff_put16 ( table + ordinals + named * 2, static_cast < uint16_t > ( one.ordinal - lowest ) );
		stock::bytes_copy ( table + one.name_at, one.name.get ( ), one.name.size ( ) );
		named++;

	}

	s.directories [ LINK_DIRECTORY_EXPORT * 2 ] = piece.rva;
	s.directories [ LINK_DIRECTORY_EXPORT * 2 + 1 ] = piece.size;

}

void code::layout_write_config ( link_state& s ) {

	const int32_t* config = s.named.find ( stock::text ( LINK_CONFIG_SYMBOL ) );
	const int32_t* tls = s.named.find ( stock::text ( LINK_TLS_SYMBOL ) );
	int64_t rva = 0;
	bool absolute = false;

	if ( s.made [ LINK_MADE_CONFIG ] >= 0 ) {

		const int32_t* cookie = s.named.find ( stock::text ( LINK_COOKIE_SYMBOL ) );
		int64_t where = s.pieces [ s.made [ LINK_MADE_CONFIG ] ].rva;
		uint8_t* at = layout_bytes_at ( s, where, LINK_CONFIG_SIZE );
		int64_t cookie_rva = 0;

		if ( at && cookie && layout_global_address ( s, *cookie, cookie_rva, absolute, 0 ) ) {

			coff_put32 ( at, LINK_CONFIG_SIZE );
			coff_put64 ( at + LINK_CONFIG_COOKIE, s.base + static_cast < uint64_t > ( cookie_rva ) );
			s.fixups.push ( where + LINK_CONFIG_COOKIE );

		}

		s.directories [ LINK_DIRECTORY_CONFIG * 2 ] = where;
		s.directories [ LINK_DIRECTORY_CONFIG * 2 + 1 ] = LINK_CONFIG_SIZE;

	} else if ( config && link_defined ( s.globals [ *config ] ) && layout_global_address ( s, *config, rva, absolute, 0 ) && !absolute ) {

		uint8_t* at = layout_bytes_at ( s, rva, 4 );

		s.directories [ LINK_DIRECTORY_CONFIG * 2 ] = rva;
		s.directories [ LINK_DIRECTORY_CONFIG * 2 + 1 ] = at ? coff_get32 ( at ) : LINK_CONFIG_SIZE;

	}

	if ( s.made [ LINK_MADE_COOKIE ] >= 0 ) {

		uint8_t* at = layout_bytes_at ( s, s.pieces [ s.made [ LINK_MADE_COOKIE ] ].rva, 8 );

		if ( at )
			coff_put64 ( at, LINK_COOKIE_DEFAULT );

	}

	if ( tls && layout_global_address ( s, *tls, rva, absolute, 0 ) && !absolute ) {

		uint8_t* at = layout_bytes_at ( s, rva, LINK_TLS_SIZE );
		int32_t align = 1;

		for ( int32_t p : s.outputs [ LINK_OUT_TLS ].pieces )
			align = stock::max ( align, s.pieces [ p ].align );

		if ( at )
			coff_put32 ( at + LINK_TLS_ALIGN, coff_alignment_flags ( align ) );

		s.directories [ LINK_DIRECTORY_TLS * 2 ] = rva;
		s.directories [ LINK_DIRECTORY_TLS * 2 + 1 ] = LINK_TLS_SIZE;

	}

}

void code::layout_sort_exceptions ( link_state& s ) {

	link_output& out = s.outputs [ LINK_OUT_EXCEPTIONS ];

	if ( out.bytes.empty ( ) )
		return;

	stock::list < link_function_entry > entries;
	bool arm = s.options.processor == os::processor_kind::ARM64;
	int32_t size = arm ? REACHES_ARM_ENTRY : REACHES_X64_ENTRY;
	int32_t count = out.bytes.count ( ) / size;

	for ( int32_t i = 0; i < count; i++ ) {

		link_function_entry& one = entries.emplace ( );

		one.begin = coff_get32 ( out.bytes.data ( ) + i * size );
		one.end = coff_get32 ( out.bytes.data ( ) + i * size + 4 );
		one.unwind = arm ? 0u : coff_get32 ( out.bytes.data ( ) + i * size + 8 );

	}

	stock::sort_stable ( entries, [ ] ( const link_function_entry& a, const link_function_entry& b ) {

		return a.begin < b.begin;

	} );

	for ( int32_t i = 0; i < count; i++ ) {

		coff_put32 ( out.bytes.data ( ) + i * size, entries [ i ].begin );
		coff_put32 ( out.bytes.data ( ) + i * size + 4, entries [ i ].end );

		if ( !arm )
			coff_put32 ( out.bytes.data ( ) + i * size + 8, entries [ i ].unwind );

	}

	s.directories [ LINK_DIRECTORY_EXCEPTION * 2 ] = out.rva;
	s.directories [ LINK_DIRECTORY_EXCEPTION * 2 + 1 ] = count * size;

}

void code::layout_base_relocations ( link_state& s ) {

	link_output& out = s.outputs [ LINK_OUT_RELOCATIONS ];

	out.bytes.clear ( );
	out.pieces.clear ( );

	if ( !s.options.dynamic_base || s.fixups.empty ( ) )
		return;

	stock::sort_stable ( s.fixups, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

	int32_t at = 0;

	while ( at < s.fixups.count ( ) ) {

		int64_t page = s.fixups [ at ] & ~0xFFFll;
		int32_t start = out.bytes.count ( );
		int32_t entries = 0;

		coff_push32 ( out.bytes, static_cast < uint32_t > ( page ) );
		coff_push32 ( out.bytes, 0 );

		while ( at < s.fixups.count ( ) && ( s.fixups [ at ] & ~0xFFFll ) == page ) {

			if ( at == 0 || s.fixups [ at ] != s.fixups [ at - 1 ] ) {

				coff_push16 ( out.bytes, static_cast < uint16_t > ( 0xA000 | ( s.fixups [ at ] & 0xFFF ) ) );
				entries++;

			}

			at++;

		}

		if ( entries % 2 == 1 )
			coff_push16 ( out.bytes, 0 );

		coff_put32 ( out.bytes.data ( ) + start + 4, static_cast < uint32_t > ( out.bytes.count ( ) - start ) );

	}

	out.virtual_size = out.bytes.count ( );
	out.raw_size = layout_align ( out.bytes.count ( ), LINK_FILE_ALIGN );
	s.directories [ LINK_DIRECTORY_RELOCATIONS * 2 ] = out.rva;
	s.directories [ LINK_DIRECTORY_RELOCATIONS * 2 + 1 ] = out.bytes.count ( );
	s.image_size = layout_align ( out.rva + out.virtual_size, LINK_SECTION_ALIGN );

}

bool code::layout_find_start ( link_state& s, const stock::text& name, int64_t& rva ) {

	if ( name.empty ( ) )
		return true;

	const int32_t* found = s.named.find ( name );
	bool absolute = false;

	if ( found && layout_global_address ( s, *found, rva, absolute, 0 ) && !absolute )
		return true;

	link_problem ( s, stock::writer ( ).add ( "the entry point " ).add ( name ).add ( " is not defined" ) );

	return false;

}

bool code::layout_run ( link_state& s ) {

	unwinding_find ( s );
	layout_live ( s );
	layout_pieces ( s );

	if ( s.errors > 0 )
		return false;

	layout_place ( s );

	if ( s.errors > 0 )
		return false;

	layout_fill ( s );

	if ( !layout_relocate ( s ) )
		return false;

	unwinding_write ( s );
	layout_write_imports ( s );
	layout_write_exports ( s );
	layout_write_config ( s );
	layout_sort_exceptions ( s );

	if ( s.options.system == os::system_kind::WINDOWS )
		layout_base_relocations ( s );

	return layout_find_start ( s, s.options.entry, s.entry ) && layout_find_start ( s, s.options.end, s.end ) && s.errors == 0;

}