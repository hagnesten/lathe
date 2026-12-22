#include "code/compile/link/objects/objects.h"
#include "stock/memory/bytes/bytes.h"

int32_t code::objects_section_symbol ( coff_object& out, int32_t section ) {

	int32_t made = coff_add_symbol ( out, out.sections [ section - 1 ].name, section, 0, COFF_STORAGE_STATIC );

	out.symbols [ made ].definition = true;

	return made;

}

void code::objects_export_directive ( const stock::text& name, bool data, stock::writer& out ) {

	bool quote = name.find ( " " ) >= 0 || name.find ( "," ) >= 0;

	out.add ( " /EXPORT:" );

	if ( quote )
		out.letter ( '"' );

	out.add ( name );

	if ( quote )
		out.letter ( '"' );

	if ( data )
		out.add ( ",DATA" );

}

void code::objects_unwind_sections ( coff_object& out, int32_t function_section, int32_t function_symbol, int64_t code_size, const stock::list < uint8_t >& unwind, bool comdat, int32_t handler_at, int32_t handler_symbol ) {

	if ( unwind.empty ( ) )
		return;

	uint32_t linked = comdat ? COFF_LINK_COMDAT : 0u;
	int32_t xdata = coff_add_section ( out, ".xdata", COFF_INITIALIZED | COFF_READ | linked, 4 );

	out.sections [ xdata - 1 ].bytes = unwind;
	out.sections [ xdata - 1 ].size = unwind.count ( );

	if ( handler_at >= 0 && handler_symbol >= 0 && handler_at + 4 <= unwind.count ( ) ) {

		coff_relocation handler;

		handler.offset = static_cast < uint32_t > ( handler_at );
		handler.symbol = handler_symbol;
		handler.kind = COFF_AMD64_ADDR32NB;
		out.sections [ xdata - 1 ].relocations.push ( handler );

	}

	if ( comdat ) {

		out.sections [ xdata - 1 ].pick = COFF_PICK_ASSOCIATIVE;
		out.sections [ xdata - 1 ].associate = function_section;

	}

	int32_t xdata_symbol = objects_section_symbol ( out, xdata );
	int32_t pdata = coff_add_section ( out, ".pdata", COFF_INITIALIZED | COFF_READ | linked, 4 );
	coff_section& entry = out.sections [ pdata - 1 ];

	entry.bytes.fill ( 12, 0 );
	entry.size = 12;
	coff_put32 ( entry.bytes.data ( ) + 4, static_cast < uint32_t > ( code_size ) );

	if ( comdat ) {

		entry.pick = COFF_PICK_ASSOCIATIVE;
		entry.associate = function_section;

	}

	coff_relocation begin;
	coff_relocation end;
	coff_relocation info;

	begin.offset = 0;
	begin.symbol = function_symbol;
	begin.kind = COFF_AMD64_ADDR32NB;
	end.offset = 4;
	end.symbol = function_symbol;
	end.kind = COFF_AMD64_ADDR32NB;
	info.offset = 8;
	info.symbol = xdata_symbol;
	info.kind = COFF_AMD64_ADDR32NB;
	entry.relocations.push ( begin );
	entry.relocations.push ( end );
	entry.relocations.push ( info );
	objects_section_symbol ( out, pdata );

}

void code::objects_from_unit ( const ir_module& module, const generated_unit& code, const char* source, coff_object& out ) {

	stock::list < int32_t > mine;
	stock::list < int32_t > code_of;
	stock::list < int32_t > section_of;
	stock::writer directives;

	out = coff_object ( );
	out.path = stock::text ( source ? source : "" );
	out.machine = COFF_MACHINE_AMD64;
	mine.fill ( module.symbols.count ( ), -1 );
	code_of.fill ( module.symbols.count ( ), -1 );
	section_of.fill ( module.symbols.count ( ), -1 );

	for ( int32_t f = 0; f < code.functions.count ( ); f++ )
		if ( code.functions [ f ].symbol >= 0 )
			code_of [ code.functions [ f ].symbol ] = f;

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ ) {

		const ir_symbol& one = module.symbols [ s ];
		bool defined = one.kind == ir_symbol_kind::FUNCTION ? code_of [ s ] >= 0 : one.defined;

		if ( defined && one.exported && !one.local )
			objects_export_directive ( one.name, one.kind != ir_symbol_kind::FUNCTION, directives );

	}

	directives.add ( module.directives );

	if ( !directives.empty ( ) ) {

		int32_t section = coff_add_section ( out, ".drectve", COFF_LINK_INFO | COFF_LINK_REMOVE, 1 );
		coff_section& made = out.sections [ section - 1 ];

		made.bytes.add ( reinterpret_cast < const uint8_t* > ( directives.get ( ) ), directives.size ( ) );
		made.size = directives.size ( );

	}

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ ) {

		const ir_symbol& one = module.symbols [ s ];
		bool function = one.kind == ir_symbol_kind::FUNCTION;
		bool defined = function ? code_of [ s ] >= 0 : one.defined;

		if ( !defined )
			continue;

		bool comdat = one.shared && !one.local;
		bool zeroed = one.kind == ir_symbol_kind::ZEROED && one.section.empty ( );
		const char* name = !one.section.empty ( ) ? one.section.get ( ) : function ? ".text$mn" : one.kind == ir_symbol_kind::READ_ONLY ? ".rdata" : one.kind == ir_symbol_kind::ZEROED ? ".bss" : one.kind == ir_symbol_kind::THREAD ? ".tls$" : ".data";
		uint32_t flags = function ? COFF_CODE | COFF_EXECUTE | COFF_READ : one.kind == ir_symbol_kind::READ_ONLY ? COFF_INITIALIZED | COFF_READ : zeroed ? COFF_UNINITIALIZED | COFF_READ | COFF_WRITE : COFF_INITIALIZED | COFF_READ | COFF_WRITE;
		int32_t align = function ? 16 : one.align > 0 ? one.align : 1;
		int32_t section = coff_add_section ( out, name, flags | ( comdat ? COFF_LINK_COMDAT : 0u ), align );
		coff_section& made = out.sections [ section - 1 ];

		made.pick = comdat ? COFF_PICK_ANY : 0;

		if ( function ) {

			made.bytes = code.functions [ code_of [ s ] ].code.bytes;
			made.size = made.bytes.count ( );

		} else if ( zeroed ) {

			made.size = one.size > 0 ? one.size : 1;

		} else {

			made.size = one.size > one.bytes.count ( ) ? one.size : one.bytes.count ( );
			made.bytes = one.bytes;
			made.bytes.resize ( static_cast < int32_t > ( made.size ) );

			for ( int64_t i = one.bytes.count ( ); i < made.size; i++ )
				made.bytes [ static_cast < int32_t > ( i ) ] = 0;

		}

		objects_section_symbol ( out, section );
		mine [ s ] = coff_add_symbol ( out, one.name, section, function ? 0 : static_cast < uint32_t > ( one.head ), one.local ? COFF_STORAGE_STATIC : COFF_STORAGE_EXTERNAL );
		out.symbols [ mine [ s ] ].type = function ? COFF_TYPE_FUNCTION : 0;
		section_of [ s ] = section;

	}

	auto replaceable = [ & ] ( int32_t s ) {

		const ir_symbol& one = module.symbols [ s ];

		return !one.firm && one.fallback >= 0 && mine [ one.fallback ] >= 0;

	};

	auto symbol_of = [ & ] ( int32_t s ) {

		if ( mine [ s ] < 0 ) {

			const ir_symbol& one = module.symbols [ s ];
			bool weak = replaceable ( s );

			mine [ s ] = coff_add_symbol ( out, one.name, COFF_UNDEFINED, 0, weak ? COFF_STORAGE_WEAK_EXTERNAL : COFF_STORAGE_EXTERNAL );
			out.symbols [ mine [ s ] ].type = one.kind == ir_symbol_kind::FUNCTION ? COFF_TYPE_FUNCTION : 0;

			if ( weak ) {

				out.symbols [ mine [ s ] ].fallback = mine [ one.fallback ];
				out.symbols [ mine [ s ] ].search = COFF_WEAK_LIBRARY;

			}

		}

		return mine [ s ];

	};

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ ) {

		if ( replaceable ( s ) )
			symbol_of ( s );

		if ( section_of [ s ] < 0 )
			continue;

		const ir_symbol& one = module.symbols [ s ];

		if ( one.kind == ir_symbol_kind::FUNCTION ) {

			const generated_function& generated = code.functions [ code_of [ s ] ];

			for ( const assembled_relocation& moved : generated.code.relocations ) {

				coff_relocation made;

				made.offset = static_cast < uint32_t > ( moved.offset );
				made.symbol = symbol_of ( moved.symbol );
				made.kind = moved.kind == ENCODE_SECTION_RELATIVE ? COFF_AMD64_SECREL : COFF_AMD64_REL32;
				out.sections [ section_of [ s ] - 1 ].relocations.push ( made );

			}

			continue;

		}

		for ( const ir_relocation& moved : one.relocations ) {

			coff_section& owner = out.sections [ section_of [ s ] - 1 ];
			coff_relocation made;
			bool image = moved.kind == IR_RELOCATION_IMAGE;

			if ( moved.offset < 0 || moved.offset + ( image ? 4 : 8 ) > owner.bytes.count ( ) )
				continue;

			if ( image )
				coff_put32 ( owner.bytes.data ( ) + moved.offset, static_cast < uint32_t > ( moved.addend ) );
			else
				coff_put64 ( owner.bytes.data ( ) + moved.offset, static_cast < uint64_t > ( moved.addend ) );

			made.offset = static_cast < uint32_t > ( moved.offset );
			made.symbol = symbol_of ( moved.symbol );
			made.kind = image ? COFF_AMD64_ADDR32NB : COFF_AMD64_ADDR64;
			owner.relocations.push ( made );

		}

	}

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ ) {

		if ( section_of [ s ] < 0 || module.symbols [ s ].kind != ir_symbol_kind::FUNCTION )
			continue;

		const generated_function& generated = code.functions [ code_of [ s ] ];
		bool comdat = module.symbols [ s ].shared && !module.symbols [ s ].local;
		int32_t handler = generated.code.handler >= 0 && generated.code.handler_at >= 0 ? symbol_of ( generated.code.handler ) : -1;

		objects_unwind_sections ( out, section_of [ s ], mine [ s ], generated.code.bytes.count ( ), generated.code.unwind, comdat, generated.code.handler_at, handler );

	}

}

void code::objects_start ( coff_object& out ) {

	const uint8_t bytes [ 22 ] = { 0x48, 0x83, 0xEC, 0x28, 0x31, 0xC9, 0x31, 0xD2, 0xE8, 0x00, 0x00, 0x00, 0x00, 0x89, 0xC1, 0xFF, 0x15, 0x00, 0x00, 0x00, 0x00, 0xCC };
	const uint8_t unwind [ 8 ] = { 0x01, 0x04, 0x01, 0x00, 0x04, 0x42, 0x00, 0x00 };

	out = coff_object ( );
	out.path = stock::text ( "<start>" );

	int32_t section = coff_add_section ( out, ".text$mn", COFF_CODE | COFF_EXECUTE | COFF_READ, 16 );

	out.sections [ section - 1 ].bytes.add ( bytes, 22 );
	out.sections [ section - 1 ].size = 22;
	objects_section_symbol ( out, section );

	int32_t start = coff_add_symbol ( out, stock::text ( OBJECTS_START_SYMBOL ), section, 0, COFF_STORAGE_EXTERNAL );
	int32_t called = coff_add_symbol ( out, stock::text ( OBJECTS_MAIN_SYMBOL ), COFF_UNDEFINED, 0, COFF_STORAGE_EXTERNAL );
	int32_t exit = coff_add_symbol ( out, stock::text ( "__imp_" OBJECTS_EXIT_NAME ), COFF_UNDEFINED, 0, COFF_STORAGE_EXTERNAL );
	coff_relocation call;
	coff_relocation leave;
	stock::list < uint8_t > info;

	out.symbols [ start ].type = COFF_TYPE_FUNCTION;
	out.symbols [ called ].type = COFF_TYPE_FUNCTION;
	call.offset = 9;
	call.symbol = called;
	call.kind = COFF_AMD64_REL32;
	leave.offset = 17;
	leave.symbol = exit;
	leave.kind = COFF_AMD64_REL32;
	out.sections [ section - 1 ].relocations.push ( call );
	out.sections [ section - 1 ].relocations.push ( leave );
	info.add ( unwind, 8 );
	objects_unwind_sections ( out, section, start, 22, info, false );

}