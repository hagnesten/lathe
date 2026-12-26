#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "content/kinds/kinds.h"

#define CENSUS_ASSETS "Assets"
#define CENSUS_VERSION "ProjectSettings/ProjectVersion.txt"
#define CENSUS_MARK ".meta"
#define CENSUS_DEEPEST 32
#define CENSUS_FILES_MOST 1000000
#define CENSUS_MARK_MOST 67108864
#define CENSUS_NONE -1

namespace content {

	struct guest_id {

		uint64_t high = 0;
		uint64_t low = 0;

		bool operator == ( const guest_id& other ) const = default;

	};

	enum class guest_kind : uint8_t {

		OTHER,
		ASSET,
		SCENE,
		PREFAB,
		MATERIAL,
		SURFACE,
		SCRIPT,
		MACHINE,
		CLIP,
		MASK

	};

	struct guest_file {

		stock::text path;
		stock::text relative;
		guest_id id;
		guest_kind kind = guest_kind::OTHER;
		asset_kind asset = asset_kind::NONE;

	};

	struct guest_census {

		stock::text root;
		stock::text name;
		stock::text version;
		stock::list < guest_file > files;
		stock::table < guest_id, int32_t > known;

	};

	uint64_t hash_of ( const guest_id& id );

	bool census_is ( const stock::text& folder );

	bool census_take ( const stock::text& folder, guest_census& out, stock::text& why );

	void census_walk ( guest_census& out, const stock::text& folder, const stock::text& relative, int32_t depth );

	guest_kind census_kind ( const stock::text& name, asset_kind& asset );

	bool census_id ( const char* letters, int32_t size, guest_id& out );

	bool census_mark ( const stock::text& path, guest_id& out );

	const guest_file* census_find ( const guest_census& in, const guest_id& id );

}