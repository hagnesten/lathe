#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define DXF_ROUNDS 2000

namespace tests {

	stock::text dxf_file ( const char* unit, const char* blocks, const char* entities );

	void dxf_to_binary ( const stock::text& words, bool early, stock::list < uint8_t >& out );

	bool dxf_open ( const stock::text& file, models::model& out, stock::text& why );

	bool dxf_opens ( check& report, const stock::text& file, models::model& out );

	bool dxf_box ( const models::model& made, float x, float y, float z );

	float dxf_area ( const models::model& made );

	void dxf_reads_faces_layers_and_colors ( check& report );

	void dxf_reads_every_kind_of_mesh ( check& report );

	void dxf_places_blocks ( check& report );

	void dxf_raises_lines_with_a_thickness ( check& report );

	void dxf_reads_binary_files_the_same ( check& report );

	void dxf_refuses_broken_files ( check& report );

	void dxf_survives_damage ( check& report );

	void dxf_tests ( suite& into );

}