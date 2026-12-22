#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define IDS_LETTERS 32

namespace content {

	struct asset_id {

		uint64_t high = 0;
		uint64_t low = 0;

		bool operator == ( const asset_id& other ) const = default;

	};

	bool ids_make ( asset_id& out );

	bool ids_empty ( const asset_id& id );

	uint64_t hash_of ( const asset_id& id );

	stock::text ids_text ( const asset_id& id );

	bool ids_read ( const char* letters, int32_t size, asset_id& out );

	asset_id ids_part ( const asset_id& whole, const stock::text& name );

}