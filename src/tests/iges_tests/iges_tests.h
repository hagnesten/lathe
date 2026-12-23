#pragma once

#include "tests/suite/suite.h"
#include "models/forms/space/space.h"
#include "models/model/model.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define IGES_ROUNDS 1500

namespace tests {

	struct iges_maker {

		stock::writer entries;
		stock::writer parameters;
		int32_t count = 0;
		int32_t lines = 0;

	};

	int32_t iges_part ( iges_maker& into, int32_t type, const char* words, const char* status, int32_t color, int32_t move );

	int32_t iges_straight ( iges_maker& into, const models::form_point& a, const models::form_point& b );

	int32_t iges_square ( iges_maker& into );

	int32_t iges_box ( iges_maker& into, double x, double y, double z );

	stock::text iges_file ( const iges_maker& from, int32_t unit );

	bool iges_opens ( check& report, const stock::text& file, models::model& out );

	double iges_area ( const models::model& made );

	void iges_reads_solids ( check& report );

	void iges_reads_trimmed_surfaces ( check& report );

	void iges_reads_turned_and_drawn_surfaces ( check& report );

	void iges_places_groups ( check& report );

	void iges_refuses_other_files ( check& report );

	void iges_survives_damage ( check& report );

	void iges_tests ( suite& into );

}