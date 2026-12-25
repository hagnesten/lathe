#pragma once

#include "tests/suite/suite.h"
#include "tests/alembic_tests/alembic_tests.h"
#include "models/forms/facing/facing.h"
#include "models/model/model.h"
#include "stock/strings/text/text.h"

#define PATCHWORK_ROUNDS 1500

namespace tests {

	stock::text patchwork_arc ( const char* more );

	stock::text patchwork_sheet ( const char* loops, const char* orders, const char* counts, const char* knots, const char* spots );

	double patchwork_area ( const models::model& shape );

	double patchwork_mesh_area ( const models::form_mesh& mesh );

	void patchwork_file ( abc_out& to, int32_t frames, bool trimmed );

	void patchwork_follows_its_formula ( check& report );

	void patchwork_finds_small_bumps ( check& report );

	void patchwork_cuts_loops_inside_loops ( check& report );

	void patchwork_wears_colors_and_places ( check& report );

	void patchwork_comes_from_alembic_and_moves ( check& report );

	void patchwork_says_why_not ( check& report );

	void patchwork_survives_damage ( check& report );

	stock::text patchwork_waves ( );

	void usd_keeps_every_clip ( check& report );

	void usd_exports_every_clip ( check& report );

	void patchwork_tests ( suite& into );

}