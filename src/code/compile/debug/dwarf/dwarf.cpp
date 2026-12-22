#include "code/compile/debug/dwarf/dwarf.h"
#include "code/compile/link/objects/objects.h"

int32_t code::dwarf_section ( coff_object& out, const char* name ) {

	return coff_add_section ( out, name, COFF_INITIALIZED | COFF_DISCARDABLE | COFF_READ, 1 );

}

void code::dwarf_natural ( stock::list < uint8_t >& out, uint64_t value ) {

	for ( ; value >= 0x80; value >>= 7 )
		out.push ( static_cast < uint8_t > ( value | 0x80 ) );

	out.push ( static_cast < uint8_t > ( value ) );

}

void code::dwarf_signed ( stock::list < uint8_t >& out, int64_t value ) {

	for ( ; value < -64 || value > 63; value >>= 7 )
		out.push ( static_cast < uint8_t > ( value | 0x80 ) );

	out.push ( static_cast < uint8_t > ( value & 0x7F ) );

}

void code::dwarf_text ( stock::list < uint8_t >& out, const char* letters ) {

	out.add ( reinterpret_cast < const uint8_t* > ( letters ), stock::length ( letters ) + 1 );

}

void code::dwarf_moved ( stock::list < coff_relocation >& into, int32_t offset, int32_t symbol, uint16_t kind ) {

	coff_relocation& made = into.emplace ( );

	made.offset = static_cast < uint32_t > ( offset );
	made.symbol = symbol;
	made.kind = kind;

}

void code::dwarf_address ( coff_section& into, int32_t symbol ) {

	dwarf_moved ( into.relocations, into.bytes.count ( ), symbol, COFF_AMD64_ADDR64 );
	coff_push64 ( into.bytes, 0 );

}

void code::dwarf_size ( coff_section& into, int32_t start ) {

	coff_put32 ( into.bytes.data ( ) + start, static_cast < uint32_t > ( into.bytes.count ( ) - start - 4 ) );

}

void code::dwarf_open ( dwarf_writing& w, uint8_t tag, bool children ) {

	w.shape.clear ( );
	w.values.clear ( );
	w.moved.clear ( );
	w.pending.clear ( );
	w.shape.push ( tag );
	w.shape.push ( children ? 1 : 0 );

}

void code::dwarf_close ( dwarf_writing& w ) {

	stock::list < uint8_t >& out = w.out->sections [ w.info - 1 ].bytes;
	stock::text shape ( reinterpret_cast < const char* > ( w.shape.data ( ) ), w.shape.count ( ) );
	int32_t number = w.known.find ( shape );

	if ( number < 0 ) {

		number = w.known.count ( );
		w.known.push ( shape );

	}

	dwarf_natural ( out, static_cast < uint64_t > ( number ) + 1 );

	for ( const coff_relocation& one : w.moved )
		dwarf_moved ( w.out->sections [ w.info - 1 ].relocations, static_cast < int32_t > ( one.offset ) + out.count ( ), one.symbol, one.kind );

	for ( const dwarf_awaited& one : w.pending )
		w.awaited.push ( { one.at + out.count ( ), one.type } );

	out.add ( w.values.data ( ), w.values.count ( ) );

}

void code::dwarf_part ( dwarf_writing& w, uint8_t attribute, uint8_t form ) {

	w.shape.push ( attribute );
	w.shape.push ( form );

}

void code::dwarf_end ( dwarf_writing& w ) {

	w.out->sections [ w.info - 1 ].bytes.push ( 0 );

}

int32_t code::dwarf_reached ( const dwarf_writing& w ) {

	return w.out->sections [ w.info - 1 ].bytes.count ( );

}

void code::dwarf_name ( dwarf_writing& w, uint8_t attribute, const stock::text& name ) {

	if ( name.empty ( ) )
		return;

	dwarf_part ( w, attribute, DWARF_FORM_TEXT );
	dwarf_text ( w.values, name.get ( ) );

}

void code::dwarf_number ( dwarf_writing& w, uint8_t attribute, uint64_t value ) {

	dwarf_part ( w, attribute, DWARF_FORM_NATURAL );
	dwarf_natural ( w.values, value );

}

void code::dwarf_flag ( dwarf_writing& w, uint8_t attribute ) {

	dwarf_part ( w, attribute, DWARF_FORM_PRESENT );

}

void code::dwarf_typed ( dwarf_writing& w, int32_t type ) {

	if ( w.facts->types [ type ].kind == fact_kind::NOTHING )
		return;

	dwarf_part ( w, DWARF_TYPE, DWARF_FORM_IN_UNIT );
	w.pending.push ( { w.values.count ( ), type } );
	coff_push32 ( w.values, 0 );

}

void code::dwarf_within ( dwarf_writing& w, uint8_t attribute, int32_t section ) {

	dwarf_part ( w, attribute, DWARF_FORM_IN_SECTION );
	dwarf_moved ( w.moved, w.values.count ( ), section, COFF_AMD64_SECREL );
	coff_push32 ( w.values, 0 );

}

void code::dwarf_span ( dwarf_writing& w, int32_t symbol, int32_t first, int32_t end ) {

	dwarf_part ( w, DWARF_START, DWARF_FORM_ADDRESS );
	dwarf_moved ( w.moved, w.values.count ( ), symbol, COFF_AMD64_ADDR64 );
	coff_push64 ( w.values, static_cast < uint64_t > ( first ) );
	dwarf_part ( w, DWARF_LENGTH, DWARF_FORM_WORD );
	coff_push32 ( w.values, static_cast < uint32_t > ( end - first ) );

}

void code::dwarf_steps ( dwarf_writing& w, const stock::list < uint8_t >& steps ) {

	dwarf_part ( w, DWARF_LOCATION, DWARF_FORM_STEPS );
	dwarf_natural ( w.values, static_cast < uint64_t > ( steps.count ( ) ) );
	w.values.add ( steps.data ( ), steps.count ( ) );

}

void code::dwarf_place ( dwarf_writing& w, int32_t file, int32_t line ) {

	dwarf_number ( w, DWARF_FILE, static_cast < uint64_t > ( file ) );
	dwarf_number ( w, DWARF_LINE, static_cast < uint64_t > ( line ) );

}

void code::dwarf_members ( dwarf_writing& w, const fact_type& one ) {

	for ( const fact_member& member : one.members ) {

		const uint8_t tags [ 7 ] = { DWARF_TAG_MEMBER, DWARF_TAG_MEMBER, DWARF_TAG_BASE_CLASS, DWARF_TAG_BASE_CLASS, DWARF_TAG_BASE_CLASS, DWARF_TAG_NAMED_VALUE, DWARF_TAG_PARAMETER };

		dwarf_open ( w, tags [ static_cast < int32_t > ( member.role ) ], false );
		dwarf_name ( w, DWARF_NAME, member.name );

		if ( member.role == fact_role::NAMED_VALUE ) {

			dwarf_part ( w, DWARF_VALUE, DWARF_FORM_SIGNED );
			dwarf_signed ( w.values, member.value );

		} else {

			dwarf_typed ( w, member.type );

		}

		if ( member.bits > 0 ) {

			dwarf_number ( w, DWARF_BIT_AT, static_cast < uint64_t > ( member.offset * 8 + member.bit ) );
			dwarf_number ( w, DWARF_BIT_SIZE, static_cast < uint64_t > ( member.bits ) );

		} else if ( member.role != fact_role::NAMED_VALUE && member.role != fact_role::PARAMETER ) {

			dwarf_number ( w, DWARF_MEMBER_AT, static_cast < uint64_t > ( member.offset ) );

		}

		dwarf_close ( w );

	}

	if ( one.variadic ) {

		dwarf_open ( w, DWARF_TAG_MORE_PARAMETERS, false );
		dwarf_close ( w );

	}

}

void code::dwarf_type ( dwarf_writing& w, int32_t index ) {

	const fact_type& one = w.facts->types [ index ];

	if ( one.kind == fact_kind::NOTHING )
		return;

	w.type_at [ index ] = dwarf_reached ( w );

	switch ( one.kind ) {

		case fact_kind::POINTER:
		case fact_kind::REFERENCE:
		case fact_kind::RVALUE:
			dwarf_open ( w, one.kind == fact_kind::POINTER ? DWARF_TAG_POINTER : one.kind == fact_kind::REFERENCE ? DWARF_TAG_REFERENCE : DWARF_TAG_RVALUE, false );
			dwarf_number ( w, DWARF_SIZE, 8 );
			dwarf_typed ( w, one.base );
			dwarf_close ( w );
			break;

		case fact_kind::CONSTANT:
		case fact_kind::VOLATILE:
			dwarf_open ( w, one.kind == fact_kind::CONSTANT ? DWARF_TAG_CONSTANT : DWARF_TAG_VOLATILE, false );
			dwarf_typed ( w, one.base );
			dwarf_close ( w );
			break;

		case fact_kind::ARRAY:

			dwarf_open ( w, DWARF_TAG_ARRAY, true );
			dwarf_typed ( w, one.base );
			dwarf_close ( w );
			dwarf_open ( w, DWARF_TAG_LENGTH, false );

			if ( one.length >= 0 )
				dwarf_number ( w, DWARF_COUNT, static_cast < uint64_t > ( one.length ) );

			dwarf_close ( w );
			dwarf_end ( w );

			break;

		case fact_kind::CALLABLE:
			dwarf_open ( w, DWARF_TAG_CALLABLE, true );
			dwarf_typed ( w, one.base );
			dwarf_close ( w );
			dwarf_members ( w, one );
			dwarf_end ( w );
			break;

		case fact_kind::RECORD:

			dwarf_open ( w, one.is_union ? DWARF_TAG_UNION : one.is_class ? DWARF_TAG_CLASS : DWARF_TAG_STRUCT, one.complete );
			dwarf_name ( w, DWARF_NAME, one.name );

			if ( one.complete )
				dwarf_number ( w, DWARF_SIZE, static_cast < uint64_t > ( one.size ) );
			else
				dwarf_flag ( w, DWARF_DECLARED );

			dwarf_close ( w );

			if ( one.complete ) {

				dwarf_members ( w, one );
				dwarf_declared ( w, index );
				dwarf_end ( w );

			}

			break;

		case fact_kind::CHOICE:
			dwarf_open ( w, DWARF_TAG_CHOICE, true );
			dwarf_name ( w, DWARF_NAME, one.name );
			dwarf_number ( w, DWARF_SIZE, static_cast < uint64_t > ( one.size ) );
			dwarf_typed ( w, one.base );

			if ( one.is_scoped )
				dwarf_flag ( w, DWARF_SCOPED );

			dwarf_close ( w );
			dwarf_members ( w, one );
			dwarf_end ( w );
			break;

		default:
			dwarf_open ( w, DWARF_TAG_BASE_TYPE, false );
			dwarf_name ( w, DWARF_NAME, one.name );
			dwarf_number ( w, DWARF_SIZE, static_cast < uint64_t > ( one.size ) );
			dwarf_number ( w, DWARF_ENCODING, one.kind == fact_kind::TRUTH ? DWARF_IS_TRUTH : one.kind == fact_kind::LETTER ? DWARF_IS_LETTER : one.kind == fact_kind::WIDE_LETTER ? DWARF_IS_WIDE_LETTER : one.kind == fact_kind::REAL ? DWARF_IS_REAL : one.kind == fact_kind::NUMBER ? DWARF_IS_NUMBER : DWARF_IS_NATURAL );
			dwarf_close ( w );
			break;

	}

}

void code::dwarf_variable ( dwarf_writing& w, const fact_variable& one ) {

	dwarf_open ( w, one.parameter ? DWARF_TAG_PARAMETER : DWARF_TAG_VARIABLE, false );
	dwarf_name ( w, DWARF_NAME, one.name );

	if ( one.implied )
		dwarf_flag ( w, DWARF_IMPLIED );
	else
		dwarf_place ( w, one.file, one.line );

	dwarf_typed ( w, one.type );

	if ( one.offset >= 0 ) {

		stock::list < uint8_t > steps;

		steps.push ( DWARF_FROM_STACK );
		dwarf_signed ( steps, one.offset );

		if ( one.indirect )
			steps.push ( DWARF_FOLLOW );

		dwarf_steps ( w, steps );

	}

	dwarf_close ( w );

}

void code::dwarf_block ( dwarf_writing& w, const fact_function& from, int32_t& at, int32_t end ) {

	while ( at < from.variables.count ( ) && from.variables [ at ].first < end ) {

		const fact_variable& first = from.variables [ at ];

		if ( first.end > end )
			return;

		dwarf_open ( w, DWARF_TAG_BLOCK, true );
		dwarf_span ( w, ( *w.placed ) [ from.symbol ], first.first, first.end );
		dwarf_close ( w );

		for ( int32_t begin = first.first, finish = first.end; at < from.variables.count ( ) && from.variables [ at ].first == begin && from.variables [ at ].end == finish; at++ )
			dwarf_variable ( w, from.variables [ at ] );

		dwarf_block ( w, from, at, first.end );
		dwarf_end ( w );

	}

}

void code::dwarf_name_of ( dwarf_writing& w, const stock::text& name, int32_t symbol, int32_t type, int32_t file, int32_t line ) {

	dwarf_name ( w, DWARF_NAME, name );
	dwarf_place ( w, file, line );
	dwarf_typed ( w, type );

	if ( !w.module->symbols [ symbol ].local )
		dwarf_flag ( w, DWARF_VISIBLE );

}

void code::dwarf_declared ( dwarf_writing& w, int32_t type ) {

	for ( int32_t at : w.inside [ type ].globals ) {

		const fact_global& one = w.facts->globals [ at ];

		w.global_at [ at ] = dwarf_reached ( w );
		dwarf_open ( w, DWARF_TAG_VARIABLE, false );
		dwarf_name_of ( w, one.name, one.symbol, one.type, one.file, one.line );
		dwarf_flag ( w, DWARF_DECLARED );
		dwarf_close ( w );

	}

	for ( int32_t at : w.inside [ type ].functions ) {

		const fact_function& one = w.facts->functions [ at ];

		w.function_at [ at ] = dwarf_reached ( w );
		dwarf_open ( w, DWARF_TAG_FUNCTION, true );
		dwarf_name_of ( w, one.name, one.symbol, w.facts->types [ one.callable ].base, one.file, one.line );
		dwarf_flag ( w, DWARF_DECLARED );
		dwarf_close ( w );

		if ( one.implied >= 0 ) {

			dwarf_open ( w, DWARF_TAG_PARAMETER, false );
			dwarf_typed ( w, one.implied );
			dwarf_flag ( w, DWARF_IMPLIED );
			dwarf_close ( w );

		}

		dwarf_members ( w, w.facts->types [ one.callable ] );
		dwarf_end ( w );

	}

}

void code::dwarf_function ( dwarf_writing& w, int32_t index ) {

	const fact_function& one = w.facts->functions [ index ];
	int32_t size = w.code->functions [ one.generated ].code.bytes.count ( );
	int32_t at = 0;

	dwarf_open ( w, DWARF_TAG_FUNCTION, true );

	if ( one.holder >= 0 ) {

		dwarf_part ( w, DWARF_DECLARED_AT, DWARF_FORM_IN_UNIT );
		coff_push32 ( w.values, static_cast < uint32_t > ( w.function_at [ index ] ) );

	} else {

		dwarf_name_of ( w, one.name, one.symbol, w.facts->types [ one.callable ].base, one.file, one.line );

	}

	dwarf_span ( w, ( *w.placed ) [ one.symbol ], 0, size );
	dwarf_close ( w );

	for ( ; at < one.variables.count ( ) && one.variables [ at ].first == 0 && one.variables [ at ].end == size; at++ )
		dwarf_variable ( w, one.variables [ at ] );

	dwarf_block ( w, one, at, size );
	dwarf_end ( w );

}

void code::dwarf_global ( dwarf_writing& w, int32_t index ) {

	const fact_global& one = w.facts->globals [ index ];

	dwarf_open ( w, DWARF_TAG_VARIABLE, false );

	if ( one.holder >= 0 ) {

		dwarf_part ( w, DWARF_DECLARED_AT, DWARF_FORM_IN_UNIT );
		coff_push32 ( w.values, static_cast < uint32_t > ( w.global_at [ index ] ) );

	} else {

		dwarf_name_of ( w, one.name, one.symbol, one.type, one.file, one.line );

	}

	if ( w.module->symbols [ one.symbol ].kind != ir_symbol_kind::THREAD ) {

		dwarf_part ( w, DWARF_LOCATION, DWARF_FORM_STEPS );
		dwarf_natural ( w.values, 9 );
		w.values.push ( DWARF_AT_ADDRESS );
		dwarf_moved ( w.moved, w.values.count ( ), ( *w.placed ) [ one.symbol ], COFF_AMD64_ADDR64 );
		coff_push64 ( w.values, 0 );

	}

	dwarf_close ( w );

}

void code::dwarf_space ( dwarf_writing& w, int32_t space ) {

	const dwarf_level& level = w.levels [ space + 1 ];

	for ( int32_t one : level.types )
		dwarf_type ( w, one );

	for ( int32_t one : level.globals )
		dwarf_global ( w, one );

	for ( int32_t one : level.functions )
		dwarf_function ( w, one );

	for ( int32_t one : level.spaces ) {

		dwarf_open ( w, DWARF_TAG_SPACE, true );
		dwarf_name ( w, DWARF_NAME, w.facts->spaces [ one ].name );
		dwarf_close ( w );
		dwarf_space ( w, one );
		dwarf_end ( w );

	}

}

void code::dwarf_unit ( dwarf_writing& w ) {

	const unit_facts& facts = *w.facts;
	coff_object& out = *w.out;
	int32_t shapes = objects_section_symbol ( out, w.shapes );
	int32_t lines = objects_section_symbol ( out, w.lines );
	int32_t ranges = objects_section_symbol ( out, w.ranges );
	coff_section& info = out.sections [ w.info - 1 ];
	coff_section& known = out.sections [ w.shapes - 1 ];

	w.type_at.fill ( facts.types.count ( ), 0 );
	w.function_at.fill ( facts.functions.count ( ), 0 );
	w.global_at.fill ( facts.globals.count ( ), 0 );
	w.inside.resize ( facts.types.count ( ) );
	w.levels.resize ( facts.spaces.count ( ) + 1 );

	for ( int32_t i = 0; i < facts.spaces.count ( ); i++ )
		w.levels [ facts.spaces [ i ].parent + 1 ].spaces.push ( i );

	for ( int32_t i = 0; i < facts.types.count ( ); i++ )
		w.levels [ facts.types [ i ].space + 1 ].types.push ( i );

	for ( int32_t i = 0; i < facts.functions.count ( ); i++ )
		( facts.functions [ i ].holder >= 0 ? w.inside [ facts.functions [ i ].holder ].functions : w.levels [ facts.functions [ i ].space + 1 ].functions ).push ( i );

	for ( int32_t i = 0; i < facts.globals.count ( ); i++ )
		( facts.globals [ i ].holder >= 0 ? w.inside [ facts.globals [ i ].holder ].globals : w.levels [ facts.globals [ i ].space + 1 ].globals ).push ( i );

	coff_push32 ( info.bytes, 0 );
	coff_push16 ( info.bytes, DWARF_VERSION );
	info.bytes.push ( DWARF_COMPILE_UNIT );
	info.bytes.push ( 8 );
	dwarf_moved ( info.relocations, info.bytes.count ( ), shapes, COFF_AMD64_SECREL );
	coff_push32 ( info.bytes, 0 );

	dwarf_open ( w, DWARF_TAG_UNIT, true );
	dwarf_name ( w, DWARF_MADE_BY, DWARF_PRODUCER );
	dwarf_number ( w, DWARF_LANGUAGE, DWARF_CPP_14 );
	dwarf_name ( w, DWARF_NAME, facts.files [ 0 ].path );
	dwarf_name ( w, DWARF_FOLDER, facts.folder );
	dwarf_within ( w, DWARF_LINES, lines );
	dwarf_part ( w, DWARF_START, DWARF_FORM_ADDRESS );
	coff_push64 ( w.values, 0 );
	dwarf_within ( w, DWARF_RANGES, ranges );
	coff_put32 ( w.values.data ( ) + w.values.count ( ) - 4, DWARF_RANGES_HEADER );
	dwarf_close ( w );
	dwarf_space ( w, -1 );

	for ( int32_t i = 0; i < facts.functions.count ( ); i++ )
		if ( facts.functions [ i ].holder >= 0 )
			dwarf_function ( w, i );

	for ( int32_t i = 0; i < facts.globals.count ( ); i++ )
		if ( facts.globals [ i ].holder >= 0 )
			dwarf_global ( w, i );

	dwarf_end ( w );
	dwarf_size ( info, 0 );

	for ( const dwarf_awaited& one : w.awaited )
		coff_put32 ( info.bytes.data ( ) + one.at, static_cast < uint32_t > ( w.type_at [ one.type ] ) );

	for ( int32_t i = 0; i < w.known.count ( ); i++ ) {

		dwarf_natural ( known.bytes, static_cast < uint64_t > ( i ) + 1 );
		known.bytes.add ( reinterpret_cast < const uint8_t* > ( w.known [ i ].get ( ) ), w.known [ i ].size ( ) );
		coff_push16 ( known.bytes, 0 );

	}

	known.bytes.push ( 0 );

}

void code::dwarf_line_steps ( dwarf_writing& w, const fact_function& one, coff_section& out ) {

	fact_line last { 0, 1, 1, 0 };

	out.bytes.push ( 0 );
	out.bytes.push ( 9 );
	out.bytes.push ( DWARF_LINE_ADDRESS );
	dwarf_address ( out, ( *w.placed ) [ one.symbol ] );

	for ( const fact_line& at : one.lines ) {

		int32_t further = at.line - last.line;
		int64_t step = at.offset - last.offset;

		if ( at.file != last.file ) {

			out.bytes.push ( DWARF_LINE_FILE );
			dwarf_natural ( out.bytes, static_cast < uint64_t > ( at.file ) );

		}

		if ( at.column != last.column ) {

			out.bytes.push ( DWARF_LINE_COLUMN );
			dwarf_natural ( out.bytes, static_cast < uint64_t > ( at.column ) );

		}

		if ( further < DWARF_LINE_LEAST || further >= DWARF_LINE_LEAST + DWARF_LINE_SPAN ) {

			out.bytes.push ( DWARF_LINE_MOVE );
			dwarf_signed ( out.bytes, further );
			further = 0;

		}

		int64_t short_step = step * DWARF_LINE_SPAN + further - DWARF_LINE_LEAST + DWARF_LINE_FIRST_SHORT;

		if ( short_step > 255 ) {

			out.bytes.push ( DWARF_LINE_ADVANCE );
			dwarf_natural ( out.bytes, static_cast < uint64_t > ( step ) );
			short_step = further - DWARF_LINE_LEAST + DWARF_LINE_FIRST_SHORT;

		}

		if ( &at == one.lines.begin ( ) + 1 )
			out.bytes.push ( DWARF_LINE_BODY );

		out.bytes.push ( static_cast < uint8_t > ( short_step ) );
		last = at;

	}

	out.bytes.push ( DWARF_LINE_ADVANCE );
	dwarf_natural ( out.bytes, static_cast < uint64_t > ( w.code->functions [ one.generated ].code.bytes.count ( ) - last.offset ) );
	out.bytes.push ( 0 );
	out.bytes.push ( 1 );
	out.bytes.push ( DWARF_LINE_END );

}

void code::dwarf_lines ( dwarf_writing& w ) {

	const uint8_t operands [ DWARF_LINE_FIRST_SHORT - 1 ] = { 0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1 };
	coff_section& out = w.out->sections [ w.lines - 1 ];

	coff_push32 ( out.bytes, 0 );
	coff_push16 ( out.bytes, DWARF_VERSION );
	out.bytes.push ( 8 );
	out.bytes.push ( 0 );

	int32_t header = out.bytes.count ( );

	coff_push32 ( out.bytes, 0 );
	out.bytes.push ( 1 );
	out.bytes.push ( 1 );
	out.bytes.push ( 1 );
	out.bytes.push ( static_cast < uint8_t > ( DWARF_LINE_LEAST ) );
	out.bytes.push ( DWARF_LINE_SPAN );
	out.bytes.push ( DWARF_LINE_FIRST_SHORT );
	out.bytes.add ( operands, DWARF_LINE_FIRST_SHORT - 1 );
	out.bytes.push ( 1 );
	out.bytes.push ( DWARF_LINE_PATH );
	out.bytes.push ( DWARF_FORM_TEXT );
	out.bytes.push ( 1 );
	dwarf_text ( out.bytes, w.facts->folder.get ( ) );
	out.bytes.push ( 2 );
	out.bytes.push ( DWARF_LINE_PATH );
	out.bytes.push ( DWARF_FORM_TEXT );
	out.bytes.push ( DWARF_LINE_FOLDER );
	out.bytes.push ( DWARF_FORM_NATURAL );
	dwarf_natural ( out.bytes, static_cast < uint64_t > ( w.facts->files.count ( ) ) );

	for ( const fact_file& one : w.facts->files ) {

		dwarf_text ( out.bytes, one.path.get ( ) );
		out.bytes.push ( 0 );

	}

	dwarf_size ( out, header );

	for ( const fact_function& one : w.facts->functions )
		dwarf_line_steps ( w, one, out );

	dwarf_size ( out, 0 );

}

void code::dwarf_ranges ( dwarf_writing& w ) {

	coff_section& out = w.out->sections [ w.ranges - 1 ];

	coff_push32 ( out.bytes, 0 );
	coff_push16 ( out.bytes, DWARF_VERSION );
	out.bytes.push ( 8 );
	out.bytes.push ( 0 );
	coff_push32 ( out.bytes, 0 );

	for ( const generated_function& one : w.code->functions ) {

		out.bytes.push ( DWARF_RANGE_OF );
		dwarf_address ( out, ( *w.placed ) [ one.symbol ] );
		dwarf_natural ( out.bytes, static_cast < uint64_t > ( one.code.bytes.count ( ) ) );

	}

	out.bytes.push ( DWARF_RANGE_END );
	dwarf_size ( out, 0 );

}

int32_t code::dwarf_register ( int32_t reg ) {

	const int32_t order [ 8 ] = { 0, 2, 1, 3, 7, 6, 4, 5 };
	int32_t number = encode_number ( reg );

	return number < 8 ? order [ number ] : number;

}

void code::dwarf_frame ( dwarf_writing& w, const generated_function& one ) {

	coff_section& out = w.out->sections [ w.frames - 1 ];
	int32_t start = out.bytes.count ( );
	int32_t reached = 0;

	coff_push32 ( out.bytes, 0 );
	dwarf_moved ( out.relocations, out.bytes.count ( ), w.frame_symbol, COFF_AMD64_SECREL );
	coff_push32 ( out.bytes, 0 );
	dwarf_address ( out, ( *w.placed ) [ one.symbol ] );
	coff_push64 ( out.bytes, static_cast < uint64_t > ( one.code.bytes.count ( ) ) );

	for ( const encoded_move& move : one.code.moves ) {

		int32_t step = move.offset - reached;

		if ( step >= 64 ) {

			out.bytes.push ( DWARF_FRAME_ADVANCE_FAR );
			coff_push32 ( out.bytes, static_cast < uint32_t > ( step ) );

		} else if ( step > 0 ) {

			out.bytes.push ( static_cast < uint8_t > ( DWARF_FRAME_ADVANCE | step ) );

		}

		reached = move.offset;

		if ( move.move == frame_move::LEAVING || move.move == frame_move::LEFT ) {

			out.bytes.push ( move.move == frame_move::LEAVING ? DWARF_FRAME_REMEMBER : DWARF_FRAME_RECALL );

			continue;

		}

		out.bytes.push ( DWARF_FRAME_DEPTH );
		dwarf_natural ( out.bytes, static_cast < uint64_t > ( move.depth ) );

		if ( move.move == frame_move::PUSHED ) {

			out.bytes.push ( static_cast < uint8_t > ( DWARF_FRAME_SAVED | dwarf_register ( move.reg ) ) );
			dwarf_natural ( out.bytes, static_cast < uint64_t > ( move.depth / 8 ) );

		}

		if ( move.move == frame_move::POPPED )
			out.bytes.push ( static_cast < uint8_t > ( DWARF_FRAME_RESTORED | dwarf_register ( move.reg ) ) );

	}

	coff_push_zeros ( out.bytes, ( start + 4 - out.bytes.count ( ) ) & 7 );
	dwarf_size ( out, start );

}

void code::dwarf_frames ( dwarf_writing& w ) {

	coff_section& out = w.out->sections [ w.frames - 1 ];

	w.frame_symbol = objects_section_symbol ( *w.out, w.frames );
	coff_push32 ( out.bytes, 0 );
	coff_push32 ( out.bytes, DWARF_FRAME_UNIT );
	out.bytes.push ( DWARF_FRAME_VERSION );
	out.bytes.push ( 0 );
	out.bytes.push ( 8 );
	out.bytes.push ( 0 );
	out.bytes.push ( 1 );
	dwarf_signed ( out.bytes, -8 );
	out.bytes.push ( DWARF_RETURN_REGISTER );
	out.bytes.push ( DWARF_FRAME_START );
	out.bytes.push ( DWARF_STACK_REGISTER );
	out.bytes.push ( 8 );
	out.bytes.push ( DWARF_FRAME_SAVED | DWARF_RETURN_REGISTER );
	out.bytes.push ( 1 );
	coff_push_zeros ( out.bytes, ( 4 - out.bytes.count ( ) ) & 7 );
	dwarf_size ( out, 0 );

	for ( const generated_function& one : w.code->functions )
		dwarf_frame ( w, one );

}

void code::dwarf_write ( const unit_facts& facts, const generated_unit& code, const ir_module& module, const stock::list < int32_t >& placed, coff_object& out ) {

	dwarf_writing w;

	w.facts = &facts;
	w.code = &code;
	w.module = &module;
	w.placed = &placed;
	w.out = &out;
	w.info = dwarf_section ( out, ".debug_info" );
	w.shapes = dwarf_section ( out, ".debug_abbrev" );
	w.lines = dwarf_section ( out, ".debug_line" );
	w.ranges = dwarf_section ( out, ".debug_rnglists" );
	w.frames = dwarf_section ( out, ".debug_frame" );
	dwarf_unit ( w );
	dwarf_lines ( w );
	dwarf_ranges ( w );
	dwarf_frames ( w );

	for ( coff_section& one : out.sections )
		if ( coff_is_note ( one ) )
			one.size = one.bytes.count ( );

}