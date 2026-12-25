#pragma once
#include "tests/suite/suite.h"
#include "models/alembic/reading/reading.h"

#define ALEMBIC_TESTS_DAMAGED 3000

namespace tests {

	struct abc_value {

		const char* name = "";
		const char* notes = "";
		uint64_t group = 0;
		int32_t kind = 0;
		int32_t pod = 0;
		int32_t extent = 1;
		int32_t samples = 0;
		int32_t first = 0;
		int32_t last = 0;

	};

	struct abc_child {

		const char* name = "";
		const char* schema = "";
		uint64_t group = 0;

	};

	struct abc_out {

		stock::list < uint8_t > bytes;

	};

	void abc_natural ( stock::list < uint8_t >& to, uint64_t value, int32_t width );

	void abc_letters ( stock::list < uint8_t >& to, const char* letters, int32_t width );

	uint64_t abc_data ( abc_out& to, const void* from, int32_t size, bool keyed );

	uint64_t abc_group ( abc_out& to, const uint64_t* parts, int32_t count );

	uint64_t abc_values ( abc_out& to, const abc_value* values, int32_t count );

	uint64_t abc_object ( abc_out& to, uint64_t values, const abc_child* children, int32_t count );

	uint64_t abc_array ( abc_out& to, const void* from, int32_t size, int32_t samples );

	void abc_flag ( abc_out& to, int32_t frames, bool changing );

	void abc_finish ( abc_out& to, uint64_t top, int32_t frames );

	void alembic_moves_as_it_was_baked ( check& report );

	void alembic_keeps_faces_places_and_looks ( check& report );

	void alembic_thins_long_takes ( check& report );

	void alembic_says_why_not ( check& report );

	void alembic_survives_damage ( check& report );

	void alembic_tests ( suite& into );

}