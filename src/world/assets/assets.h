#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

namespace world {

	struct asset_place {

		int32_t type = TYPES_NONE;
		int32_t offset = 0;

	};

	typedef bool ( *asset_lookup ) ( const void* given, const stock::text& value, stock::text& id, stock::text& now );

	void assets_places ( const type_registry& types, stock::list < asset_place >& out );

	void assets_offsets ( const type_registry& types, const type_record& record, int32_t type, int32_t base, stock::list < asset_place >& out );

	stock::text assets_value ( const world& in, entity one, const asset_place& place );

	int32_t assets_follow ( world& in, asset_lookup look, const void* given );

}