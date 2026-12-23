#pragma once

#include "tests/suite/suite.h"
#include "models/forms/space/space.h"
#include "models/model/model.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define STEP_ROUNDS 1500

namespace tests {

	struct step_maker {

		stock::writer out;
		int32_t last = 0;

	};

	int32_t step_line ( step_maker& into, const char* words );

	int32_t step_spot ( step_maker& into, const char* kind, double x, double y, double z );

	int32_t step_axes ( step_maker& into, const models::form_point& at, const models::form_point& up, const models::form_point& ahead );

	int32_t step_vertex ( step_maker& into, const models::form_point& at );

	int32_t step_straight ( step_maker& into, int32_t first, int32_t last, const models::form_point& a, const models::form_point& b );

	int32_t step_circle ( step_maker& into, int32_t vertex, const models::form_point& middle, const models::form_point& up, double wide );

	int32_t step_loop ( step_maker& into, const int32_t* edges, int32_t count );

	int32_t step_facing ( step_maker& into, const int32_t* loops, int32_t count, int32_t surface, bool same );

	int32_t step_solid_of ( step_maker& into, const int32_t* faces, int32_t count );

	int32_t step_box ( step_maker& into, double x, double y, double z, double hole );

	int32_t step_drum ( step_maker& into, double wide, double tall, bool pointed );

	stock::text step_file ( const step_maker& from, int32_t solid, const char* more );

	bool step_opens ( check& report, const stock::text& file, models::model& out );

	double step_volume ( const models::model& made );

	bool step_closed ( const models::model& made );

	void step_reads_solids ( check& report );

	void step_reads_round_faces_of_every_kind ( check& report );

	void step_reads_splines ( check& report );

	void step_places_assemblies ( check& report );

	void step_reads_tessellated_shapes ( check& report );

	void step_reads_records ( check& report );

	void step_refuses_broken_files ( check& report );

	void step_survives_damage ( check& report );

	void step_tests ( suite& into );

}