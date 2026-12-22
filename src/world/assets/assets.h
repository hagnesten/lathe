#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define ASSETS_PART '#'
#define ASSETS_UNKNOWN "unknown:"
#define ASSETS_KEY_LETTERS 16

namespace world {

	struct asset_place {

		int32_t type = TYPES_NONE;
		int32_t offset = 0;
		bool handle = false;

	};

	typedef bool ( *asset_lookup ) ( const void* given, const stock::text& value, stock::text& id, stock::text& now );

	void assets_places ( const type_registry& types, stock::list < asset_place >& out );

	void assets_offsets ( const type_registry& types, const type_record& record, int32_t type, int32_t base, stock::list < asset_place >& out );

	stock::text assets_value ( const world& in, entity one, const asset_place& place );

	uint64_t assets_key ( const stock::text& path, const stock::text& id );

	uint64_t assets_find ( const world& in, const stock::text& path );

	const char* assets_path ( const world& in, uint64_t key );

	void assets_learn ( world& into, const stock::text& path, const stock::text& id );

	void assets_share ( const world& from, world& into );

	stock::text assets_write ( const world& in, uint64_t key );

	uint64_t assets_read ( world& into, const stock::text& written );

	int32_t assets_follow ( world& in, asset_lookup look, const void* given );

}