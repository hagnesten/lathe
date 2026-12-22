#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_X509 1u
#define WIN32_STORE_IN_MEMORY 2ull
#define WIN32_STORE_ALWAYS 4u
#define WIN32_USAGE_ANY_OF 1u
#define WIN32_CHAIN_FETCH_NOTHING 0x2000u

namespace os {

	struct win32_certificate {

		uint32_t encoding;
		const uint8_t* bytes;
		uint32_t size;
		void* facts;
		void* store;

	};

	struct win32_chain_piece {

		uint32_t struct_size;
		const win32_certificate* certificate;

	};

	struct win32_chain_line {

		uint32_t struct_size;
		uint32_t errors;
		uint32_t facts;
		uint32_t count;
		win32_chain_piece** pieces;

	};

	struct win32_chain {

		uint32_t struct_size;
		uint32_t errors;
		uint32_t facts;
		uint32_t count;
		win32_chain_line** lines;

	};

	struct win32_use_names {

		uint32_t count;
		const char** names;

	};

	struct win32_use_match {

		uint32_t how;
		win32_use_names uses;

	};

	struct win32_chain_wish {

		uint32_t struct_size;
		win32_use_match match;

	};

	typedef void* ( __stdcall *win32_store_open ) ( uint64_t kind, uint32_t encoding, uint64_t provider, uint32_t flags, const void* given );

	typedef int32_t ( __stdcall *win32_store_add ) ( void* store, uint32_t encoding, const uint8_t* bytes, uint32_t size, uint32_t how, const win32_certificate** out );

	typedef int32_t ( __stdcall *win32_store_close ) ( void* store, uint32_t flags );

	typedef int32_t ( __stdcall *win32_certificate_free ) ( const win32_certificate* of );

	typedef int32_t ( __stdcall *win32_chain_get ) ( void* engine, const win32_certificate* of, const void* time, void* store, const win32_chain_wish* wish, uint32_t flags, void* reserved, const win32_chain** out );

	typedef void ( __stdcall *win32_chain_free ) ( const win32_chain* of );

}

#endif