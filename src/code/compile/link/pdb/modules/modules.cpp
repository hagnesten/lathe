#include "code/compile/link/pdb/modules/modules.h"
#include "code/compile/link/layout/layout.h"
#include "code/compile/link/reaches/reaches.h"

void code::modules_relocate ( const link_state& s, int32_t input, int32_t section, stock::list < uint8_t >& bytes ) {

	const link_input& in = *s.inputs [ input ];
	const reaches_kinds& kinds = reaches_kinds_of ( in.object.machine );

	for ( const coff_relocation& moved : in.object.sections [ section ].relocations ) {

		int64_t rva = 0;
		bool absolute = false;
		uint8_t* at = bytes.data ( ) + moved.offset;

		if ( !layout_address ( s, input, moved.symbol, rva, absolute, 0 ) || absolute )
			continue;

		int32_t output = layout_output_at ( s, rva );

		if ( output < 0 )
			continue;

		if ( moved.kind == kinds.section_relative )
			coff_put32 ( at, coff_get32 ( at ) + static_cast < uint32_t > ( rva - s.outputs [ output ].rva ) );
		else if ( moved.kind == kinds.section )
			coff_put16 ( at, static_cast < uint16_t > ( s.outputs [ output ].number ) );

	}

}

void code::modules_files ( pdb_writing& w, pdb_unit& u ) {

	pdb_reader names;
	pdb_reader files;
	pdb_module& module = w.modules [ u.module ];

	for ( const stock::list < uint8_t >& bytes : u.sections ) {

		pdb_reader r { bytes.data ( ), bytes.count ( ), 4 };

		while ( r.fine && r.at < r.size ) {

			uint32_t kind = pdb_read32 ( r );
			uint32_t size = pdb_read32 ( r );
			pdb_reader part { r.bytes + r.at, size };

			pdb_skip ( r, size );

			if ( r.fine && kind == CODEVIEW_NAMES && !names.bytes )
				names = part;

			if ( r.fine && kind == CODEVIEW_FILES && !files.bytes )
				files = part;

			r.at += -r.at & 3;

		}

	}

	if ( !names.bytes || !files.bytes )
		return;

	coff_push32 ( module.lines, CODEVIEW_FILES );
	coff_push32 ( module.lines, static_cast < uint32_t > ( files.size ) );

	int32_t start = module.lines.count ( );

	module.lines.add ( files.bytes, static_cast < int32_t > ( files.size ) );
	coff_push_zeros ( module.lines, -module.lines.count ( ) & 3 );

	while ( files.fine && files.size - files.at >= 6 ) {

		int64_t place = files.at;

		names.at = pdb_read32 ( files );
		names.fine = names.at < names.size;

		stock::text path ( pdb_read_text ( names ) );

		coff_put32 ( module.lines.data ( ) + start + place, hashes_name ( w.names, path ) );
		module.files.push ( path );
		pdb_skip ( files, files.bytes [ files.at ] + 2 );
		files.at += -files.at & 3;

	}

}

code::pdb_shape code::modules_shape ( uint16_t kind ) {

	pdb_shape made;

	made.known = true;

	switch ( kind ) {

		case PDB_SYMBOL_END:
		case PDB_SYMBOL_INLINED_END:
		case CODEVIEW_FUNCTION_END:

			made.closes = true;
			break;

		case CODEVIEW_GLOBAL_FUNCTION:
		case CODEVIEW_LOCAL_FUNCTION:
		case PDB_SYMBOL_GLOBAL_FUNCTION:
		case PDB_SYMBOL_LOCAL_FUNCTION:

			made.type_at = 28;
			made.place_at = 36;
			made.name_at = 39;
			made.opens = true;
			break;

		case CODEVIEW_BLOCK:
		case PDB_SYMBOL_THUNK:

			made.place_at = 20;
			made.opens = true;
			break;

		case PDB_SYMBOL_APART:

			made.opens = true;
			break;

		case PDB_SYMBOL_INLINED:

			made.type_at = 12;
			made.opens = true;
			break;

		case PDB_SYMBOL_LABEL:

			made.place_at = 8;
			break;

		case CODEVIEW_GLOBAL_DATA:
		case CODEVIEW_GLOBAL_THREAD:
		case CODEVIEW_LOCAL_DATA:
		case CODEVIEW_LOCAL_THREAD:

			made.type_at = 4;
			made.place_at = 12;
			made.name_at = 14;
			made.whole = true;
			made.shared = kind == CODEVIEW_LOCAL_DATA || kind == CODEVIEW_LOCAL_THREAD;
			break;

		case PDB_SYMBOL_NAMED_TYPE:
		case PDB_SYMBOL_CONSTANT:

			made.type_at = 4;
			made.name_at = 8;
			made.whole = true;
			break;

		case CODEVIEW_LOCAL:
		case PDB_SYMBOL_REGISTER:
		case CODEVIEW_BUILD_INFO:

			made.type_at = 4;
			break;

		case CODEVIEW_FROM_REGISTER:
		case PDB_SYMBOL_FROM_FRAME:

			made.type_at = 8;
			break;

		case PDB_SYMBOL_CALL:
		case PDB_SYMBOL_ALLOCATION:

			made.type_at = 12;
			break;

		case PDB_SYMBOL_CALLEES:
		case PDB_SYMBOL_CALLERS:
		case PDB_SYMBOL_INLINEES:

			made.lists = true;
			break;

		case CODEVIEW_FRAME:
		case CODEVIEW_OBJECT_NAME:
		case CODEVIEW_COMPILER:
		case PDB_SYMBOL_ANNOTATION:
		case PDB_SYMBOL_OLDER_COMPILER:
		case PDB_SYMBOL_SPACE:
		case PDB_SYMBOL_COOKIE:
		case PDB_SYMBOL_ENVIRONMENT:

			break;

		default:

			made.known = kind >= PDB_SYMBOL_RANGE && kind <= PDB_SYMBOL_LAST_RANGE;
			break;

	}

	return made;

}

bool code::modules_named ( const pdb_shape& shape, const uint8_t* record, int32_t size ) {

	if ( shape.name_at < 0 )
		return true;

	return shape.name_at < size && record [ size - 1 ] == 0;

}

void code::modules_global ( pdb_globals& globals, const stock::list < uint8_t >& record, int32_t name_at ) {

	stock::text key ( reinterpret_cast < const char* > ( record.data ( ) ), record.count ( ) );

	if ( globals.known.has ( key ) )
		return;

	globals.known.set ( key, globals.records.count ( ) );
	globals.names.push ( static_cast < uint32_t > ( globals.records.count ( ) ) );
	globals.names.push ( static_cast < uint32_t > ( globals.records.count ( ) + name_at ) );
	globals.records.add ( record.data ( ), record.count ( ) );

}

void code::modules_refer ( pdb_writing& w, const pdb_unit& u, uint16_t kind, uint32_t at, const char* name ) {

	stock::list < uint8_t > made;

	codeview_begin ( made, kind );
	coff_push32 ( made, 0 );
	coff_push32 ( made, at );
	coff_push16 ( made, static_cast < uint16_t > ( u.module + 1 ) );
	codeview_text ( made, name );
	codeview_end ( made, 0 );
	modules_global ( w.globals, made, 14 );

}

uint16_t code::modules_plain_function ( const pdb_writing& w, stock::list < uint8_t >& record, uint16_t kind ) {

	uint32_t number = coff_get32 ( record.data ( ) + 28 ) - CODEVIEW_FIRST_TYPE;
	bool known = number < static_cast < uint32_t > ( w.ids.starts.count ( ) );
	uint16_t made = kind == CODEVIEW_GLOBAL_FUNCTION ? PDB_SYMBOL_GLOBAL_FUNCTION : PDB_SYMBOL_LOCAL_FUNCTION;

	coff_put16 ( record.data ( ) + 2, made );
	coff_put32 ( record.data ( ) + 28, known ? coff_get32 ( w.ids.records.data ( ) + w.ids.starts [ static_cast < int32_t > ( number ) ] + 8 ) : 0 );
	return made;

}

void code::modules_symbol ( pdb_writing& w, pdb_unit& u, stock::list < uint8_t >& record ) {

	stock::list < uint8_t >& out = w.modules [ u.module ].symbols;
	uint16_t kind = coff_get16 ( record.data ( ) + 2 );
	pdb_shape shape = modules_shape ( kind );
	uint32_t at = static_cast < uint32_t > ( out.count ( ) );
	bool outside = u.opened.empty ( );

	if ( shape.type_at >= 0 )
		coff_put32 ( record.data ( ) + shape.type_at, pdb_moved ( u.map, coff_get32 ( record.data ( ) + shape.type_at ) ) );

	for ( int32_t at_type = 8; shape.lists && at_type + 4 <= record.count ( ); at_type += 4 )
		coff_put32 ( record.data ( ) + at_type, pdb_moved ( u.map, coff_get32 ( record.data ( ) + at_type ) ) );

	if ( kind == CODEVIEW_GLOBAL_FUNCTION || kind == CODEVIEW_LOCAL_FUNCTION )
		kind = modules_plain_function ( w, record, kind );

	if ( kind == CODEVIEW_FUNCTION_END )
		coff_put16 ( record.data ( ) + 2, PDB_SYMBOL_END );

	if ( kind == PDB_SYMBOL_CONSTANT ) {

		pdb_reader number { record.data ( ), record.count ( ) - 1, shape.name_at };

		pdb_skip_number ( number );
		shape.name_at = static_cast < int32_t > ( number.at );

	}

	if ( shape.whole && outside )
		modules_global ( w.globals, record, shape.name_at );

	if ( shape.whole && outside && !shape.shared )
		return;

	if ( kind == PDB_SYMBOL_GLOBAL_FUNCTION || kind == PDB_SYMBOL_LOCAL_FUNCTION )
		modules_refer ( w, u, kind == PDB_SYMBOL_GLOBAL_FUNCTION ? PDB_SYMBOL_GLOBAL_REFERENCE : PDB_SYMBOL_LOCAL_REFERENCE, at, reinterpret_cast < const char* > ( record.data ( ) ) + shape.name_at );

	if ( shape.opens ) {

		coff_put32 ( record.data ( ) + 4, outside ? 0 : u.opened.back ( ) );
		coff_put32 ( record.data ( ) + 8, 0 );
		u.opened.push ( at );

	}

	if ( shape.closes && !outside ) {

		coff_put32 ( out.data ( ) + u.opened.back ( ) + 8, at );
		u.opened.pop ( );

	}

	out.add ( record.data ( ), record.count ( ) );

}

void code::modules_symbols ( pdb_writing& w, pdb_unit& u, const uint8_t* bytes, int32_t size ) {

	pdb_reader r { bytes, size };
	int32_t left_out = 0;

	while ( r.fine && r.at < r.size ) {

		int64_t start = r.at;
		int32_t whole = pdb_read16 ( r ) + 2;
		pdb_shape shape = modules_shape ( pdb_read16 ( r ) );
		int32_t least = stock::max ( stock::max ( shape.type_at + 4, shape.place_at + 2 ), shape.opens ? 12 : 4 );

		pdb_skip ( r, whole - 4 );

		if ( !r.fine )
			return;

		if ( left_out > 0 ) {

			left_out += shape.opens ? 1 : shape.closes ? -1 : 0;
			continue;

		}

		if ( !shape.known || whole < least || ( shape.closes && u.opened.empty ( ) ) )
			continue;

		if ( ( shape.place_at >= 0 && coff_get16 ( bytes + start + shape.place_at ) == 0 ) || !modules_named ( shape, bytes + start, whole ) ) {

			left_out = shape.opens ? 1 : 0;
			continue;

		}

		stock::list < uint8_t > record;

		record.add ( bytes + start, whole );
		codeview_end ( record, 0 );
		modules_symbol ( w, u, record );

	}

}

void code::modules_lines ( pdb_writing& w, pdb_unit& u, uint32_t kind, const uint8_t* bytes, int32_t size ) {

	stock::list < uint8_t >& out = w.modules [ u.module ].lines;
	pdb_reader r { bytes, size };

	if ( out.empty ( ) || ( kind == CODEVIEW_LINES && ( size < 12 || coff_get16 ( bytes + 4 ) == 0 ) ) )
		return;

	coff_push32 ( out, kind );
	coff_push32 ( out, static_cast < uint32_t > ( size ) );

	int32_t start = out.count ( );

	out.add ( bytes, size );
	coff_push_zeros ( out, -out.count ( ) & 3 );

	if ( kind != PDB_INLINED_LINES )
		return;

	bool more = pdb_read32 ( r ) != 0;

	while ( r.fine && r.at < r.size ) {

		int64_t place = r.at;
		uint32_t function = pdb_moved ( u.map, pdb_read32 ( r ) );

		pdb_skip ( r, 8 );

		if ( r.fine )
			coff_put32 ( out.data ( ) + start + place, function );

		if ( more )
			pdb_skip ( r, static_cast < int64_t > ( pdb_read32 ( r ) ) * 4 );

	}

}

void code::modules_section ( pdb_writing& w, pdb_unit& u, const stock::list < uint8_t >& bytes ) {

	pdb_reader r { bytes.data ( ), bytes.count ( ), 4 };

	while ( r.fine && r.at < r.size ) {

		uint32_t kind = pdb_read32 ( r );
		uint32_t size = pdb_read32 ( r );
		const uint8_t* part = r.bytes + r.at;

		pdb_skip ( r, size );
		r.at += -r.at & 3;

		if ( !r.fine )
			return;

		if ( kind == CODEVIEW_SYMBOLS )
			modules_symbols ( w, u, part, static_cast < int32_t > ( size ) );
		else if ( kind == CODEVIEW_LINES || kind == PDB_INLINED_LINES )
			modules_lines ( w, u, kind, part, static_cast < int32_t > ( size ) );

	}

}

void code::modules_take ( pdb_writing& w, int32_t input ) {

	const link_input& in = *w.s->inputs [ input ];
	pdb_module& made = w.modules.emplace ( );
	pdb_unit u;

	made.name = in.object.path;
	made.from = in.from;
	coff_push32 ( made.symbols, CODEVIEW_VERSION );
	u.module = w.modules.count ( ) - 1;
	pdb_merge_types ( in.object, w.types, w.ids, u.map );

	for ( int32_t k = 0; k < in.object.sections.count ( ); k++ ) {

		const coff_section& one = in.object.sections [ k ];

		if ( one.name != ".debug$S" || in.kept [ k ] == 0 || one.bytes.count ( ) < 4 || coff_get32 ( one.bytes.data ( ) ) != CODEVIEW_VERSION )
			continue;

		stock::list < uint8_t >& bytes = u.sections.emplace ( );

		bytes = one.bytes;
		modules_relocate ( *w.s, input, k, bytes );

	}

	modules_files ( w, u );

	for ( const stock::list < uint8_t >& bytes : u.sections )
		modules_section ( w, u, bytes );

	while ( !u.opened.empty ( ) ) {

		stock::list < uint8_t > end;

		codeview_begin ( end, PDB_SYMBOL_END );
		codeview_end ( end, 0 );
		modules_symbol ( w, u, end );

	}

}