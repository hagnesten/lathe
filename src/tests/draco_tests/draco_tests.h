#pragma once

#include "tests/suite/suite.h"
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/draco/reading/reading.h"

#define DRACO_TESTS_FUZZ 4000

namespace tests {

	struct draco_ink {

		stock::list < uint8_t > bytes;

		void number ( uint64_t value );

		void word ( uint32_t value );

		void row ( const uint8_t* values, int32_t count );

		void state ( uint32_t value );

		void flags ( const uint8_t* values, int32_t count );

		void symbols ( const uint32_t* values, int32_t count );

		void tagged ( const uint32_t* values, int32_t count, int32_t parts );

		void whole ( const int32_t* values, int32_t count );

		void head ( bool woven, int32_t notes );

		void weave ( const uint8_t* steps, int32_t count, int32_t vertices, bool closed, const uint8_t* seams );

		void weave_by_valence ( );

	};

	void draco_sheet ( draco_ink& ink, int32_t order, int32_t way );

	bool draco_open ( const draco_ink& ink, int32_t faces, int32_t points, models::draco_mesh& made );

	void draco_file ( stock::list < uint8_t >& file );

	void draco_reads_flags_and_symbols ( check& report );

	void draco_reads_listed_triangles ( check& report );

	void draco_reads_woven_triangles ( check& report );

	void draco_cuts_points_at_seams ( check& report );

	void draco_guesses_values ( check& report );

	void draco_unfolds_directions ( check& report );

	void draco_reads_from_a_gltf ( check& report );

	void draco_survives_damage ( check& report );

	void draco_tests ( suite& into );

}