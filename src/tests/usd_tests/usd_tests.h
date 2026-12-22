#pragma once
#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define USD_ROUNDS 2000

namespace tests {

	stock::text usd_bench ( const char* up, const char* unit );

	stock::text usd_arm ( );

	bool usd_open ( const stock::text& file, bool crate, const stock::text& folder, models::model& out, stock::text& why );

	bool usd_opens ( check& report, const stock::text& file, bool crate, models::model& out );

	bool usd_packed ( const stock::text& file, stock::list < uint8_t >& out, stock::text& why );

	int32_t usd_corner ( const models::model& made, float x, float y, float z );

	bool usd_same ( const models::model& a, const models::model& b );

	void usd_save ( const stock::text& folder, const char* name, const char* letters );

	void usd_reads_nodes_looks_and_parts ( check& report );

	void usd_turns_axes_and_units ( check& report );

	void usd_places_by_every_step ( check& report );

	void usd_bends_a_skin_and_shapes_with_its_motion ( check& report );

	void usd_builds_solids_and_copies ( check& report );

	void usd_brings_cameras_and_lights ( check& report );

	void usd_builds_on_other_files ( check& report );

	void usd_reads_packages ( check& report );

	void usd_binary_holds_the_same ( check& report );

	void usd_refuses_broken_files ( check& report );

	void usd_survives_damage ( check& report );

	void lz4_packs_and_opens ( check& report );

	void usd_tests ( suite& into );

}