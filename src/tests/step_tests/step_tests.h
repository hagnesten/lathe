#pragma once

#include "tests/suite/suite.h"
#include "models/forms/facing/facing.h"
#include "models/forms/space/space.h"
#include "models/forms/surfaces/surfaces.h"
#include "models/model/model.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define STEP_ROUNDS 1500
#define STEP_PLATES 400
#define STEP_TRAYS 120

namespace tests {

	struct step_maker {

		stock::writer out;
		int32_t last = 0;

	};

	struct step_drill {

		double x = 0.0;
		double y = 0.0;
		double wide = 0.0;
		bool halves = false;

	};

	int32_t step_line ( step_maker& into, const char* words );

	int32_t step_spot ( step_maker& into, const char* kind, double x, double y, double z );

	int32_t step_axes ( step_maker& into, const models::form_point& at, const models::form_point& up, const models::form_point& ahead );

	int32_t step_vertex ( step_maker& into, const models::form_point& at );

	int32_t step_straight ( step_maker& into, int32_t first, int32_t last, const models::form_point& a, const models::form_point& b );

	int32_t step_circle ( step_maker& into, int32_t vertex, const models::form_point& middle, const models::form_point& up, double wide );

	int32_t step_arc ( step_maker& into, int32_t first, int32_t last, const models::form_point& middle, const models::form_point& up, double wide );

	int32_t step_loop ( step_maker& into, const int32_t* edges, int32_t count );

	int32_t step_facing ( step_maker& into, const int32_t* loops, int32_t count, int32_t surface, bool same );

	int32_t step_solid_of ( step_maker& into, const int32_t* faces, int32_t count );

	int32_t step_plate ( step_maker& into, const stock::list < models::form_spot >& outline, double z, const step_drill* drills, int32_t count );

	int32_t step_wedge ( step_maker& into, double wide, double from, double sweep, int32_t start, bool pointed );

	int32_t step_box ( step_maker& into, double x, double y, double z, double hole );

	int32_t step_drum ( step_maker& into, double wide, double tall, bool pointed );

	stock::text step_file ( const step_maker& from, int32_t solid, const char* more );

	bool step_opens ( check& report, const stock::text& file, models::model& out );

	double step_volume ( const models::model& made );

	double step_area ( const models::model& made );

	bool step_closed ( const models::model& made );

	void step_reads_solids ( check& report );

	void step_reads_round_faces_of_every_kind ( check& report );

	int32_t step_edged_drum ( step_maker& into, bool cove );

	int32_t step_ball_part ( step_maker& into, double at, bool upper );

	void step_face_area ( const models::form_surface& surface, stock::list < models::form_ring >& rings, int32_t led, double& ahead, double& behind );

	void step_ring_add ( stock::list < models::form_ring >& rings, const models::form_surface& surface, const models::form_spot* spots, int32_t count );

	void step_builds_the_side_its_edges_run_around ( check& report );

	void step_cuts_holes_that_stand_in_a_row ( check& report );

	void step_joins_edges_past_steps_and_tips ( check& report );

	void step_drills_rows_of_holes ( check& report );

	void step_cuts_a_slice_out_of_a_cone ( check& report );

	void step_leaves_out_what_a_file_hides ( check& report );

	stock::text step_mark ( step_maker& into, int32_t solid );

	void step_lists_open_sheets_with_the_imports ( check& report );

	void step_reads_splines ( check& report );

	void step_places_assemblies ( check& report );

	void step_reads_tessellated_shapes ( check& report );

	void step_reads_records ( check& report );

	void step_refuses_broken_files ( check& report );

	void step_survives_damage ( check& report );

	void step_tests ( suite& into );

}