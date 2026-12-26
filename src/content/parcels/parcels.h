#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "content/database/database.h"
#include "content/importing/importing.h"
#include "content/kinds/kinds.h"
#include "content/links/links.h"
#include "content/packs/reading/reading.h"
#include "content/packs/writing/writing.h"
#include "content/sidecars/sidecars.h"

#define PARCELS_ENDING ".parcel"
#define PARCELS_REPLACED ".lathe/replaced"
#define PARCELS_PATH_MOST 200
#define PARCELS_NAMES_MOST 1000

namespace content {

	enum class parcel_state : uint8_t {

		FRESH,
		SAME,
		DIFFERENT,
		CODE,
		NEWER,
		OWN,
		JOINED

	};

	struct joined_outcome {

		stock::list < uint8_t > bytes;
		int32_t kept = 0;
		bool joined = false;

	};

	struct parcel_item {

		stock::text path;
		stock::text file;
		asset_kind kind = asset_kind::NONE;

	};

	struct parcel_step {

		int32_t entry = 0;
		stock::text to;
		asset_kind kind = asset_kind::NONE;
		parcel_state state = parcel_state::FRESH;
		sidecar side;
		joined_outcome joined;

	};

	bool parcels_is ( const stock::text& path );

	bool parcels_gather ( const asset_links& links, const stock::list < stock::text >& picked, stock::list < parcel_item >& out, stock::text& why );

	bool parcels_add ( const asset_links& links, const stock::text& file, stock::group < stock::text >& there, stock::list < parcel_item >& out );

	void parcels_beside ( const asset_links& links, const link_file& model, stock::list < int32_t >& out );

	bool parcels_write ( const stock::text& root, const stock::list < parcel_item >& items, const stock::text& to, billet_report& report, stock::text& why );

	stock::text parcels_side ( const stock::text& root, const parcel_item& item );

	stock::text parcels_name ( const stock::text& folder, const stock::text& picked );

	bool parcels_fits ( const stock::text& path );

	bool parcels_runs ( const stock::text& path );

	bool parcels_plan ( const billet& from, const import_site& site, stock::list < parcel_step >& out, stock::text& why );

	void parcels_settle ( const billet& from, const import_site& site, parcel_step& one );

	void parcels_bring ( const stock::text& path, const import_site& site, stock::list < import_result >& out, import_progress* seen );

	void parcels_put ( const billet& from, const import_site& site, const parcel_step& one, import_result& out );

	void parcels_sided ( const import_site& site, const stock::text& path, const sidecar& now, sidecar& side );

	void parcels_judge ( const import_site& site, import_result& one, parcel_state state, const joined_outcome& joined );

	void parcels_remember ( const billet& from, const import_site& site, const parcel_step& one );

	bool parcels_set_aside ( const stock::text& root, const stock::text& path );

}