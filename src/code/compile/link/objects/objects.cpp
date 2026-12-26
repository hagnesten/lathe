#include "code/compile/link/objects/objects.h"
#include "code/compile/link/arm64/arm_reaches/arm_reaches.h"
#include "code/compile/link/elf_object/elf_object.h"
#include "code/compile/link/reaches/reaches.h"
#include "stock/memory/bytes/bytes.h"

int32_t code::objects_section_symbol ( coff_object& out, int32_t section ) {

	int32_t made = coff_add_symbol ( out, out.sections [ section - 1 ].name, section, 0, COFF_STORAGE_STATIC );

	out.symbols [ made ].definition = true;

	return made;

}

bool code::objects_read ( const uint8_t* bytes, int64_t size, const char* path, coff_object& out, stock::writer& why ) {

	return elf_object_is ( bytes, size ) ? elf_object_read ( bytes, size, path, out, why ) : coff_read ( bytes, size, path, out, why );

}

void code::objects_write ( const coff_object& from, stock::list < uint8_t >& out ) {

	if ( from.system == os::system_kind::LINUX )
		elf_object_write ( from, out );
	else if ( from.machine == COFF_MACHINE_ARM64 )
		coff_write ( arm_reaches_settle ( from ), out );
	else
		coff_write ( from, out );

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

void code::objects_unwind_sections ( coff_object& out, int32_t function_section, int32_t function_symbol, int64_t code_size, const stock::list < uint8_t >& unwind, bool comdat, const stock::list < coff_relocation >& relocations ) {

	if ( unwind.empty ( ) )
		return;

	uint32_t linked = comdat ? COFF_LINK_COMDAT : 0u;
	int32_t xdata = coff_add_section ( out, ".xdata", COFF_INITIALIZED | COFF_READ | linked, 4 );

	out.sections [ xdata - 1 ].bytes = unwind;
	out.sections [ xdata - 1 ].size = unwind.count ( );
	out.sections [ xdata - 1 ].relocations = relocations;

	if ( comdat ) {

		out.sections [ xdata - 1 ].pick = COFF_PICK_ASSOCIATIVE;
		out.sections [ xdata - 1 ].associate = function_section;

	}

	int32_t xdata_symbol = objects_section_symbol ( out, xdata );
	int32_t pdata = coff_add_section ( out, ".pdata", COFF_INITIALIZED | COFF_READ | linked, 4 );
	coff_section& entry = out.sections [ pdata - 1 ];

	bool arm = out.machine == COFF_MACHINE_ARM64;

	entry.size = arm ? REACHES_ARM_ENTRY : REACHES_X64_ENTRY;
	entry.bytes.fill ( static_cast < int32_t > ( entry.size ), 0 );

	if ( !arm )
		coff_put32 ( entry.bytes.data ( ) + 4, static_cast < uint32_t > ( code_size ) );

	if ( comdat ) {

		entry.pick = COFF_PICK_ASSOCIATIVE;
		entry.associate = function_section;

	}

	uint16_t image = reaches_kinds_of ( out.machine ).image;
	coff_relocation begin;
	coff_relocation end;
	coff_relocation info;

	begin.offset = 0;
	begin.symbol = function_symbol;
	begin.kind = image;
	end.offset = 4;
	end.symbol = function_symbol;
	end.kind = image;
	info.offset = arm ? 4 : 8;
	info.symbol = xdata_symbol;
	info.kind = image;
	entry.relocations.push ( begin );

	if ( !arm )
		entry.relocations.push ( end );

	entry.relocations.push ( info );
	objects_section_symbol ( out, pdata );

}

void code::objects_from_unit ( const ir_module& module, const generated_unit& code, const char* source, coff_object& out, stock::list < int32_t >& mine ) {

	stock::list < int32_t > code_of;
	stock::list < int32_t > section_of;
	stock::writer directives;
	const reaches_kinds& kinds = reaches_kinds_of ( reaches_machine_of ( module.processor ) );

	out = coff_object ( );
	out.path = stock::text ( source ? source : "" );
	out.system = module.system;
	out.machine = reaches_machine_of ( module.processor );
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

	auto weaken = [ & ] ( int32_t s, int32_t under ) {

		const ir_symbol& one = module.symbols [ s ];

		mine [ s ] = coff_add_symbol ( out, one.name, COFF_UNDEFINED, 0, COFF_STORAGE_WEAK_EXTERNAL );
		out.symbols [ mine [ s ] ].type = one.kind == ir_symbol_kind::FUNCTION ? COFF_TYPE_FUNCTION : 0;
		out.symbols [ mine [ s ] ].fallback = under;
		out.symbols [ mine [ s ] ].search = COFF_WEAK_LIBRARY;

	};

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ ) {

		const ir_symbol& one = module.symbols [ s ];
		bool function = one.kind == ir_symbol_kind::FUNCTION;
		bool defined = function ? code_of [ s ] >= 0 : one.defined;

		if ( !defined )
			continue;

		bool follows = one.follows >= 0 && module.symbols [ one.follows ].shared;
		bool comdat = follows || ( one.shared && !one.local );
		bool zeroed = one.kind == ir_symbol_kind::ZEROED && one.section.empty ( );
		const char* name = !one.section.empty ( ) ? one.section.get ( ) : function ? ".text$mn" : one.kind == ir_symbol_kind::READ_ONLY ? ".rdata" : one.kind == ir_symbol_kind::ZEROED ? ".bss" : one.kind == ir_symbol_kind::THREAD ? ".tls$" : ".data";
		uint32_t flags = function ? COFF_CODE | COFF_EXECUTE | COFF_READ : one.kind == ir_symbol_kind::READ_ONLY ? COFF_INITIALIZED | COFF_READ : zeroed ? COFF_UNINITIALIZED | COFF_READ | COFF_WRITE : COFF_INITIALIZED | COFF_READ | COFF_WRITE;
		int32_t align = function ? stock::max ( 16, one.align ) : one.align > 0 ? one.align : 1;
		int32_t section = coff_add_section ( out, name, flags | ( comdat ? COFF_LINK_COMDAT : 0u ), align );
		coff_section& made = out.sections [ section - 1 ];

		made.pick = follows ? COFF_PICK_ASSOCIATIVE : comdat ? COFF_PICK_ANY : 0;
		made.associate = follows ? section_of [ one.follows ] : 0;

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
		mine [ s ] = coff_add_symbol ( out, one.name, section, function ? 0 : static_cast < uint32_t > ( one.head ), one.local || one.weak ? COFF_STORAGE_STATIC : COFF_STORAGE_EXTERNAL );
		out.symbols [ mine [ s ] ].type = function ? COFF_TYPE_FUNCTION : 0;
		section_of [ s ] = section;

		if ( one.weak )
			weaken ( s, mine [ s ] );

		if ( !one.second_name.empty ( ) )
			out.symbols [ coff_add_symbol ( out, one.second_name, section, 0, COFF_STORAGE_EXTERNAL ) ].type = COFF_TYPE_FUNCTION;

	}

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ ) {

		const ir_symbol& one = module.symbols [ s ];

		if ( mine [ s ] >= 0 || one.alias < 0 || section_of [ one.alias ] < 0 )
			continue;

		const ir_symbol& target = module.symbols [ one.alias ];

		mine [ s ] = coff_add_symbol ( out, one.name, section_of [ one.alias ], target.kind == ir_symbol_kind::FUNCTION ? 0 : static_cast < uint32_t > ( target.head ), one.local || one.weak ? COFF_STORAGE_STATIC : COFF_STORAGE_EXTERNAL );
		out.symbols [ mine [ s ] ].type = target.kind == ir_symbol_kind::FUNCTION ? COFF_TYPE_FUNCTION : 0;

		if ( one.weak )
			weaken ( s, mine [ s ] );

	}

	auto replaceable = [ & ] ( int32_t s ) {

		const ir_symbol& one = module.symbols [ s ];

		return !one.firm && one.fallback >= 0 && mine [ one.fallback ] >= 0;

	};

	auto symbol_of = [ & ] ( int32_t s ) {

		if ( mine [ s ] < 0 ) {

			const ir_symbol& one = module.symbols [ s ];
			bool weak = replaceable ( s );

			if ( one.weak ) {

				weaken ( s, coff_add_symbol ( out, "nothing", COFF_ABSOLUTE, 0, COFF_STORAGE_STATIC ) );

				return mine [ s ];

			}

			bool thread = one.kind == ir_symbol_kind::THREAD && module.system == os::system_kind::LINUX;

			mine [ s ] = coff_add_symbol ( out, one.name, COFF_UNDEFINED, 0, weak ? COFF_STORAGE_WEAK_EXTERNAL : COFF_STORAGE_EXTERNAL );
			out.symbols [ mine [ s ] ].type = one.kind == ir_symbol_kind::FUNCTION ? COFF_TYPE_FUNCTION : thread ? COFF_TYPE_THREAD : 0;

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

				int32_t symbol = symbol_of ( moved.symbol );

				out.sections [ section_of [ s ] - 1 ].relocations.push ( reaches_from_code ( out.machine, moved, symbol ) );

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
			made.kind = image ? kinds.image : kinds.address;
			owner.relocations.push ( made );

		}

	}

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ )
		if ( module.symbols [ s ].weak && section_of [ s ] > 0 )
			mine [ s ] = out.symbols [ mine [ s ] ].fallback;

	for ( int32_t s = 0; s < module.symbols.count ( ); s++ ) {

		if ( module.system != os::system_kind::WINDOWS || section_of [ s ] < 0 || module.symbols [ s ].kind != ir_symbol_kind::FUNCTION )
			continue;

		const generated_function& generated = code.functions [ code_of [ s ] ];
		bool comdat = module.symbols [ s ].shared && !module.symbols [ s ].local;
		stock::list < coff_relocation > relocations;

		for ( const assembled_relocation& moved : generated.code.unwind_relocations ) {

			coff_relocation& made = relocations.emplace ( );

			made.offset = static_cast < uint32_t > ( moved.offset );
			made.symbol = symbol_of ( moved.symbol );
			made.kind = kinds.image;

		}

		objects_unwind_sections ( out, section_of [ s ], mine [ s ], generated.code.bytes.count ( ), generated.code.unwind, comdat, relocations );

	}

}