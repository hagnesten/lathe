#pragma once

#include "tests/suite/suite.h"
#include "tests/shell_tools/shell_tools.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "workshop/project/project.h"

namespace tests {

	struct fusing_bench : shell_bench {

		workshop::project opened;
		stock::text root;

	};

	bool fusing_start ( check& report, fusing_bench& bench );

	uint64_t fusing_mesh ( fusing_bench& bench, const char* place, const char* color );

	bool fusing_read ( const fusing_bench& bench, const char* path, models::model& out );

	bool fusing_near ( float a, float b );

	bool fusing_faces_outward ( const models::model& made );

	void fusing_puts_meshes_in_one_model ( check& report );

	void fusing_keeps_materials_apart_and_bodies ( check& report );

	void fusing_joins_models_and_mirrored_pieces ( check& report );

	void fusing_refuses_what_it_cannot_keep ( check& report );

	void fusing_models_are_picked_by_their_faces ( check& report );

	void fusing_tests ( suite& into );

}