#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/importing/importing.h"
#include "content/parcels/parcels.h"
#include "models/mtlx/documents/documents.h"
#include "models/mtlx/surfaces/surfaces.h"

#define SHEENS_NOTES "notes.txt"
#define SHEENS_NAME_MOST 64

namespace content {

	struct sheen_step {

		stock::text to;
		stock::text from;
		stock::text why;
		stock::list < uint8_t > made;
		asset_kind kind = asset_kind::NONE;
		parcel_state state = parcel_state::FRESH;
		joined_outcome joined;

	};

	struct sheen_picture {

		stock::text from;
		stock::text to;

	};

	bool sheens_is ( const stock::text& path );

	bool sheens_file ( void* given, const stock::text& path, stock::list < char >& out );

	void sheens_remember ( const import_site& site, const sheen_step& one );

	void sheens_bring ( const stock::text& path, const stock::text& into, const import_site& site, stock::list < import_result >& out, import_progress* seen );

	bool sheens_plan ( const stock::text& path, const stock::text& into, const import_site& site, const stock::list < import_result >& brought, stock::list < sheen_step >& out, stock::text& why );

	stock::text sheens_name ( const stock::text& wanted, const char* ending, stock::group < stock::text >& taken );

	void sheens_letters ( const stock::text& words, stock::list < uint8_t >& out );

	const stock::text* sheens_picture ( const stock::text& from, const stock::text& into, const import_site& site, const stock::list < import_result >& brought, stock::group < stock::text >& taken, stock::list < sheen_picture >& known, stock::list < sheen_step >& out, stock::writer& notes );

	void sheens_settle ( const import_site& site, sheen_step& one );

	void sheens_put ( const import_site& site, const sheen_step& one, import_result& out );

}