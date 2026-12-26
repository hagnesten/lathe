#include "code/compile/link/memory/memory.h"
#include "code/compile/link/arm64/arm_reaches/arm_reaches.h"
#include "os/memory/runnable/runnable.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

bool code::memory_load ( const ir_module& module, const generated_unit& code, const memory_external* externals, int32_t external_count, memory_image& out, stock::writer& why ) {

	int32_t symbols = module.symbols.count ( );
	stock::list < int64_t > offsets;
	stock::list < int64_t > thunks;
	stock::list < int64_t > outside;
	int64_t at = 0;

	offsets.fill ( symbols, -1 );
	thunks.fill ( symbols, -1 );
	outside.fill ( symbols, 0 );

	for ( int32_t s = 0; s < symbols; s++ ) {

		if ( module.symbols [ s ].kind != ir_symbol_kind::THREAD )
			continue;

		why.add ( "thread_local variables need a linked image; " ).add ( module.symbols [ s ].name ).add ( " is one" );

		return false;

	}

	for ( int32_t s = 0; s < symbols; s++ ) {

		const ir_symbol& one = module.symbols [ s ];

		if ( one.defined )
			continue;

		for ( int32_t e = 0; e < external_count; e++ )
			if ( one.name == externals [ e ].name )
				outside [ s ] = reinterpret_cast < int64_t > ( externals [ e ].address );

	}

	for ( const generated_function& one : code.functions ) {

		at = ( at + 15 ) / 16 * 16;
		offsets [ one.symbol ] = at;
		at += one.code.bytes.count ( );

	}

	for ( int32_t s = 0; s < symbols; s++ ) {

		const ir_symbol& one = module.symbols [ s ];

		if ( !one.defined && !one.firm && outside [ s ] == 0 && one.fallback >= 0 && one.fallback < symbols && offsets [ one.fallback ] >= 0 )
			offsets [ s ] = offsets [ one.fallback ];

	}

	for ( const generated_function& one : code.functions ) {

		for ( const assembled_relocation& moved : one.code.relocations ) {

			const ir_symbol& target = module.symbols [ moved.symbol ];

			if ( target.defined || offsets [ moved.symbol ] >= 0 || thunks [ moved.symbol ] >= 0 || target.kind != ir_symbol_kind::FUNCTION )
				continue;

			if ( outside [ moved.symbol ] == 0 ) {

				why.add ( "nothing provides " ).add ( target.name );

				return false;

			}

			at = ( at + 15 ) / 16 * 16;
			thunks [ moved.symbol ] = at;
			at += MEMORY_THUNK_SIZE;

		}

	}

	int64_t code_size = ( at + 4095 ) / 4096 * 4096;

	at = code_size;

	for ( int32_t s = 0; s < symbols; s++ ) {

		const ir_symbol& one = module.symbols [ s ];
		bool cookie = one.name == "__security_cookie";

		if ( one.kind == ir_symbol_kind::FUNCTION || ( !one.defined && !cookie ) )
			continue;

		int64_t align = one.align > 0 ? one.align : 1;

		at = ( at + align - 1 ) / align * align;
		offsets [ s ] = at;
		at += one.size > 0 ? one.size : 8;

	}

	for ( int32_t s = 0; s < symbols; s++ ) {

		const ir_symbol& one = module.symbols [ s ];

		if ( one.kind != ir_symbol_kind::FUNCTION && !one.defined && !one.firm && outside [ s ] == 0 && offsets [ s ] < 0 && one.fallback >= 0 && one.fallback < symbols && offsets [ one.fallback ] >= 0 )
			offsets [ s ] = offsets [ one.fallback ] + module.symbols [ one.fallback ].head;

	}

	int64_t size = ( at + 4095 ) / 4096 * 4096;
	uint8_t* base = static_cast < uint8_t* > ( os::runnable_take ( size ) );

	if ( !base ) {

		why.add ( "cannot get memory for the code" );

		return false;

	}

	out.base = base;
	out.size = size;
	out.code_size = code_size;
	out.addresses.fill ( symbols, 0 );

	for ( int32_t s = 0; s < symbols; s++ ) {

		int64_t head = module.symbols [ s ].defined && module.symbols [ s ].kind != ir_symbol_kind::FUNCTION ? module.symbols [ s ].head : 0;

		out.addresses [ s ] = offsets [ s ] >= 0 ? reinterpret_cast < int64_t > ( base + offsets [ s ] + head ) : thunks [ s ] >= 0 ? reinterpret_cast < int64_t > ( base + thunks [ s ] ) : outside [ s ];

	}

	for ( const generated_function& one : code.functions )
		stock::bytes_copy ( base + offsets [ one.symbol ], one.code.bytes.data ( ), one.code.bytes.count ( ) );

	for ( int32_t s = 0; s < symbols; s++ ) {

		if ( thunks [ s ] < 0 )
			continue;

		uint8_t* thunk = base + thunks [ s ];

		if ( module.processor == os::processor_kind::ARM64 ) {

			coff_put32 ( thunk, MEMORY_ARM_LOAD );
			coff_put32 ( thunk + 4, MEMORY_ARM_JUMP );
			stock::bytes_copy ( thunk + 8, &outside [ s ], 8 );

			continue;

		}

		const uint8_t jump [ 6 ] = { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00 };

		stock::bytes_copy ( thunk, jump, 6 );
		stock::bytes_copy ( thunk + 6, &outside [ s ], 8 );

	}

	for ( int32_t s = 0; s < symbols; s++ ) {

		const ir_symbol& one = module.symbols [ s ];

		if ( one.kind == ir_symbol_kind::FUNCTION || offsets [ s ] < 0 )
			continue;

		if ( one.name == "__security_cookie" && !one.defined ) {

			int64_t cookie = MEMORY_COOKIE_DEFAULT ^ reinterpret_cast < int64_t > ( base );

			stock::bytes_copy ( base + offsets [ s ], &cookie, 8 );

			continue;

		}

		if ( !one.bytes.empty ( ) )
			stock::bytes_copy ( base + offsets [ s ], one.bytes.data ( ), one.bytes.count ( ) );

		for ( const ir_relocation& moved : one.relocations ) {

			int64_t target = out.addresses [ moved.symbol ] + moved.addend;

			if ( out.addresses [ moved.symbol ] == 0 ) {

				why.add ( "nothing provides " ).add ( module.symbols [ moved.symbol ].name );
				memory_unload ( out );

				return false;

			}

			if ( moved.kind == IR_RELOCATION_IMAGE ) {

				int64_t relative = target - reinterpret_cast < int64_t > ( base );
				int32_t written = static_cast < int32_t > ( relative );

				if ( relative < 0 || relative > 2147483647ll ) {

					why.add ( "a reference to " ).add ( module.symbols [ moved.symbol ].name ).add ( " is outside the image" );
					memory_unload ( out );

					return false;

				}

				stock::bytes_copy ( base + offsets [ s ] + moved.offset, &written, 4 );

				continue;

			}

			stock::bytes_copy ( base + offsets [ s ] + moved.offset, &target, 8 );

		}

	}

	for ( const generated_function& one : code.functions ) {

		for ( const assembled_relocation& moved : one.code.relocations ) {

			uint8_t* place = base + offsets [ one.symbol ] + moved.offset;
			int32_t addend = 0;
			int64_t target = out.addresses [ moved.symbol ];

			if ( target == 0 ) {

				why.add ( "nothing provides " ).add ( module.symbols [ moved.symbol ].name );
				memory_unload ( out );

				return false;

			}

			if ( module.processor == os::processor_kind::ARM64 ) {

				link_state still;
				coff_relocation made;

				arm_reaches_from_code ( moved, made );

				if ( arm_reaches_apply ( still, made, place, reinterpret_cast < int64_t > ( place ), target, false ) == layout_reach::DONE )
					continue;

				why.add ( "a reference to " ).add ( module.symbols [ moved.symbol ].name ).add ( " is too far for its instruction" );
				memory_unload ( out );

				return false;

			}

			stock::bytes_copy ( &addend, place, 4 );

			int64_t distance = target + addend - ( reinterpret_cast < int64_t > ( place ) + 4 );

			if ( distance < -2147483648ll || distance > 2147483647ll ) {

				why.add ( "a reference to " ).add ( module.symbols [ moved.symbol ].name ).add ( " is too far for 32 bits" );
				memory_unload ( out );

				return false;

			}

			int32_t written = static_cast < int32_t > ( distance );

			stock::bytes_copy ( place, &written, 4 );

		}

	}

	if ( !os::runnable_seal ( base, code_size ) ) {

		why.add ( "cannot make the code runnable" );
		memory_unload ( out );

		return false;

	}

	return true;

}

void code::memory_unload ( memory_image& image ) {

	if ( image.base )
		os::runnable_give ( image.base, image.size );

	image.base = nullptr;
	image.size = 0;

}

void* code::memory_address ( const memory_image& image, const ir_module& module, const char* name ) {

	int32_t found = ir_symbol_find_shown ( module, name, stock::length ( name ) );

	return found >= 0 && found < image.addresses.count ( ) ? reinterpret_cast < void* > ( image.addresses [ found ] ) : nullptr;

}