#pragma once

#include "stock/containers/table/table.h"
#include "code/compile/link/coff/coff.h"

#define HASHES_NAMES_MARK 0xEFFEEFFEu
#define HASHES_SYMBOLS_VERSION ( 0xEFFE0000u + 19990810u )
#define HASHES_SYMBOL_BUCKETS 4096
#define HASHES_SYMBOL_ENTRY 12

namespace code {

	struct hashes_names {

		stock::list < uint8_t > letters;
		stock::list < uint32_t > starts;
		stock::table < stock::text, uint32_t > known;

	};

	struct hashes_symbol {

		uint32_t at = 0;
		const char* name = nullptr;

	};

	uint32_t hashes_text ( const char* letters, int32_t size );

	uint32_t hashes_record ( const uint8_t* bytes, int32_t size );

	uint32_t hashes_name ( hashes_names& names, const stock::text& name );

	void hashes_write_names ( const hashes_names& names, stock::list < uint8_t >& out );

	bool hashes_before ( const hashes_symbol& a, const hashes_symbol& b );

	void hashes_write_symbols ( const stock::list < hashes_symbol >& symbols, stock::list < uint8_t >& out );

}