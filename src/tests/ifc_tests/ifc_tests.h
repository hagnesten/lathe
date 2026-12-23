#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "stock/strings/text/text.h"

#define IFC_ROUNDS 1500

namespace tests {

	stock::text ifc_file ( const char* unit, const char* lines );

	stock::text ifc_part ( const char* solid, const char* items );

	bool ifc_opens ( check& report, const stock::text& file, models::model& out );

	double ifc_volume_of ( check& report, const char* solid, const char* items );

	void ifc_reads_a_house ( check& report );

	void ifc_reads_solids_of_every_kind ( check& report );

	void ifc_cuts_solids ( check& report );

	void ifc_reads_triangles_and_copies ( check& report );

	void ifc_colors_single_triangles ( check& report );

	void ifc_refuses_files_with_nothing_to_show ( check& report );

	void ifc_survives_damage ( check& report );

	void ifc_tests ( suite& into );

}