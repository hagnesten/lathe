#pragma once

#include "tests/suite/suite.h"
#include "content/sheens/sheens.h"
#include "models/mtlx/surfaces/surfaces.h"
#include "stock/strings/writer/writer.h"

namespace tests {

	struct mtlx_sum {

		const char* said = nullptr;
		const char* type = nullptr;
		const char* node = nullptr;
		float wanted [ 3 ] = { };

	};

	bool mtlx_given ( void* given, const stock::text& path, stock::list < char >& out );

	bool mtlx_look_of ( const char* body, models::mtlx_look& out, stock::text& why );

	stock::text mtlx_painted ( const char* type, const char* body );

	void mtlx_plain_surfaces_need_no_graph ( check& report );

	void mtlx_nodes_work_out_what_the_standard_says ( check& report );

	void mtlx_every_node_compiles ( check& report );

	void mtlx_pictures_sit_where_they_did ( check& report );

	void mtlx_graphs_of_their_own_are_followed ( check& report );

	void mtlx_other_surfaces_are_read ( check& report );

	void mtlx_says_what_it_leaves_out ( check& report );

	void mtlx_survives_damage ( check& report );

	void mtlx_comes_in_with_its_pictures ( check& report );

	void mtlx_tests ( suite& into );

}