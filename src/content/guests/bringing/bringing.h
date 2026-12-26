#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/containers/table/table.h"
#include "content/guests/coating/coating.h"
#include "content/guests/turning/turning.h"
#include "content/importing/importing.h"
#include "content/parcels/parcels.h"

#define BRINGING_LIST "porting.txt"

namespace content {

	struct guest_step {

		int32_t file = CENSUS_NONE;
		stock::text to;
		stock::text why;
		stock::list < uint8_t > made;
		guest_mix mix;
		asset_kind kind = asset_kind::NONE;
		parcel_state state = parcel_state::FRESH;
		joined_outcome joined;

	};

	void bringing_project ( const stock::text& folder, const stock::text& into, const import_site& site, stock::list < import_result >& out, import_progress* seen );

	void bringing_plan ( guest_company& company, const stock::text& into, const stock::text& prefix, stock::list < guest_step >& out );

	void bringing_sides ( int32_t file, const stock::text& into, guest_tally& tally, stock::list < guest_step >& out );

	void bringing_coat ( guest_company& company, int32_t file, const stock::text& into, const stock::text& prefix, stock::table < stock::text, stock::text >& mixes, guest_tally& tally, stock::list < guest_step >& out );

	void bringing_list ( const guest_company& company, const guest_tally& tally, int32_t scenes, stock::list < uint8_t >& out );

	void bringing_settle ( const guest_company& company, const import_site& site, guest_step& one );

	void bringing_put ( const guest_company& company, const import_site& site, const guest_step& one, import_result& out );

	void bringing_remember ( const guest_company& company, const import_site& site, const guest_step& one );

	void bringing_keep ( const char* letters, int32_t size, stock::list < uint8_t >& out );

}